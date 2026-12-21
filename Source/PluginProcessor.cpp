#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace chroma;

namespace
{
    juce::String curveToString (const ChromaRackAudioProcessor::Curve& c)
    {
        juce::StringArray s;
        for (auto v : c) s.add (juce::String (v, 4));
        return s.joinIntoString (" ");
    }

    bool curveFromString (const juce::String& str, ChromaRackAudioProcessor::Curve& c)
    {
        const auto tokens = juce::StringArray::fromTokens (str, " ", "");
        if (tokens.size() != (int) c.size()) return false;
        for (size_t i = 0; i < c.size(); ++i)
            c[i] = juce::jlimit (0.0f, 1.0f, tokens[(int) i].getFloatValue());
        return true;
    }
}

ChromaRackAudioProcessor::ChromaRackAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "CHROMA_RACK", createParameterLayout()),
      midiLearn (*this),
      scenes (state),
      presets (*this)
{
    for (int c = 0; c < ids::numMotionChannels; ++c)
        curves[(size_t) c] = ModulationEngine::defaultCurve (c);

    grain.attach (state); capture.attach (state); loss.attach (state);
    media.attach (state); loop.attach (state);    time.attach (state);
    modulation.attach (state);
    routing.attach (state, { &grain, &capture, &loss, &media, &loop, &time });

    inGainP.attach (state, ids::inGain);
    outGainP.attach (state, ids::outGain);
    mixP.attach (state, ids::masterMix);
    widthP.attach (state, ids::masterWidth);
    limiterP.attach (state, ids::limiter);
    bypassP.attach (state, ids::bypass);

    startTimerHz (60);
}

ChromaRackAudioProcessor::~ChromaRackAudioProcessor() { stopTimer(); }

const EffectModule& ChromaRackAudioProcessor::getModule (int index) const noexcept
{
    switch (index)
    {
        case Grain:   return grain;
        case Capture: return capture;
        case Loss:    return loss;
        case Media:   return media;
        case Loop:    return loop;
        default:      return time;
    }
}

bool ChromaRackAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in  = layouts.getMainInputChannelSet();
    return out == juce::AudioChannelSet::stereo()
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void ChromaRackAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int maxBlock = juce::jmax (samplesPerBlock, controlChunk);

    for (EffectModule* m : std::initializer_list<EffectModule*> { &grain, &capture, &loss, &media, &loop, &time })
        m->prepare (sampleRate, controlChunk);

    modulation.prepare (sampleRate);
    routing.prepare (sampleRate, controlChunk);

    for (auto* s : { &inGain, &outGain, &mixSmooth, &widthSmooth, &bypassSmooth })
        s->reset (sampleRate, 0.03);
    inGain.setCurrentAndTargetValue (dsp::dbToGain (inGainP.plain()));
    outGain.setCurrentAndTargetValue (dsp::dbToGain (outGainP.plain()));
    mixSmooth.setCurrentAndTargetValue (mixP.plain());
    widthSmooth.setCurrentAndTargetValue (widthP.plain());
    bypassSmooth.setCurrentAndTargetValue (bypassP.on() ? 1.0f : 0.0f);

    limiter.prepare ({ sampleRate, (juce::uint32) maxBlock, 2 });
    limiter.setThreshold (-0.3f);
    limiter.setRelease (80.0f);

    original.setSize (2, maxBlock);
    dry.setSize (2, maxBlock);
}

void ChromaRackAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels();
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0) return;
    if (numIn == 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);
    else if (numIn == 0) buffer.clear();

    midiLearn.handleMidi (midi);

    HostTiming timing;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) timing.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition()) { timing.ppq = *ppq; timing.ppqValid = true; }
            timing.playing = pos->getIsPlaying();
        }
    time.setTempo (timing.bpm);

    if (original.getNumSamples() < n)                 // host exceeded the announced block size
    {
        original.setSize (2, n, false, false, true);
        dry.setSize (2, n, false, false, true);
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    original.copyFrom (0, 0, L, n);
    original.copyFrom (1, 0, R, n);

    // ---- input stage ---------------------------------------------------------
    inGain.setTargetValue (dsp::dbToGain (inGainP.plain()));
    float inPeakL = 0.0f, inPeakR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float g = inGain.getNextValue();
        L[i] *= g; R[i] *= g;
        inPeakL = std::max (inPeakL, std::abs (L[i]));
        inPeakR = std::max (inPeakR, std::abs (R[i]));
    }
    storePeak (meters[0], inPeakL);
    storePeak (meters[1], inPeakR);
    dry.copyFrom (0, 0, L, n);
    dry.copyFrom (1, 0, R, n);

    // ---- rack: control-rate modulation every 64 samples ---------------------
    for (int start = 0; start < n; start += controlChunk)
    {
        const int len = std::min (controlChunk, n - start);
        float peak = 0.0f;
        for (int i = start; i < start + len; ++i)
            peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));

        HostTiming chunkTiming = timing;
        chunkTiming.ppq = timing.ppq + (double) start / currentSampleRate * timing.bpm / 60.0;

        modulation.process (peak, len, chunkTiming);
        routing.process (L + start, R + start, len, modulation);
    }

    // ---- master stage ------------------------------------------------------
    mixSmooth.setTargetValue (mixP.get (modulation));
    widthSmooth.setTargetValue (widthP.get (modulation));
    outGain.setTargetValue (dsp::dbToGain (outGainP.plain()));
    const float* dL = dry.getReadPointer (0);
    const float* dR = dry.getReadPointer (1);
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixSmooth.getNextValue();
        float l = dL[i] + (L[i] - dL[i]) * mix;
        float r = dR[i] + (R[i] - dR[i]) * mix;
        const float mid = 0.5f * (l + r);
        const float side = 0.5f * (l - r) * widthSmooth.getNextValue();
        const float g = outGain.getNextValue();
        L[i] = (mid + side) * g;
        R[i] = (mid - side) * g;
    }

    if (limiterP.on())
    {
        juce::dsp::AudioBlock<float> block (buffer.getArrayOfWritePointers(), 2, (size_t) n);
        limiter.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    bypassSmooth.setTargetValue (bypassP.on() ? 1.0f : 0.0f);
    const float* oL = original.getReadPointer (0);
    const float* oR = original.getReadPointer (1);
    float outPeakL = 0.0f, outPeakR = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float b = bypassSmooth.getNextValue();
        L[i] += (oL[i] - L[i]) * b;
        R[i] += (oR[i] - R[i]) * b;
        outPeakL = std::max (outPeakL, std::abs (L[i]));
        outPeakR = std::max (outPeakR, std::abs (R[i]));
    }
    storePeak (meters[2], outPeakL);
    storePeak (meters[3], outPeakR);
}

void ChromaRackAudioProcessor::timerCallback()
{
    midiLearn.applyPending();
    scenes.tick (1.0 / 60.0);
}

void ChromaRackAudioProcessor::setCurve (int channel, const Curve& c)
{
    if (! juce::isPositiveAndBelow (channel, ids::numMotionChannels)) return;
    curves[(size_t) channel] = c;
    modulation.setCurve (channel, c);
}

juce::ValueTree ChromaRackAudioProcessor::createStateTree (bool includeSession) const
{
    auto tree = const_cast<juce::AudioProcessorValueTreeState&> (state).copyState();
    if (auto old = tree.getChildWithName ("EXTRAS"); old.isValid())
        tree.removeChild (old, nullptr);

    juce::ValueTree extras ("EXTRAS");
    for (int c = 0; c < ids::numMotionChannels; ++c)
        extras.setProperty ("curve" + juce::String (c), curveToString (curves[(size_t) c]), nullptr);
    extras.appendChild (const_cast<SceneManager&> (scenes).toValueTree(), nullptr);

    if (includeSession)
    {
        extras.setProperty ("midiMap", midiLearn.toString(), nullptr);
        extras.setProperty ("uiScale", uiScale.load(), nullptr);
        extras.setProperty ("uiExpanded", uiExpanded.load(), nullptr);
        extras.setProperty ("uiSelected", uiSelectedModule.load(), nullptr);
        extras.setProperty ("presetName", presets.getCurrentName(), nullptr);
        extras.setProperty ("presetCategory", presets.getCurrentCategory(), nullptr);
    }
    tree.appendChild (extras, nullptr);
    return tree;
}

void ChromaRackAudioProcessor::restoreStateTree (const juce::ValueTree& tree, bool includeSession)
{
    auto copy = tree.createCopy();
    auto extras = copy.getChildWithName ("EXTRAS");
    if (extras.isValid()) copy.removeChild (extras, nullptr);
    state.replaceState (copy);

    for (int c = 0; c < ids::numMotionChannels; ++c)
    {
        Curve curve = ModulationEngine::defaultCurve (c);
        if (extras.isValid()) curveFromString (extras.getProperty ("curve" + juce::String (c)).toString(), curve);
        setCurve (c, curve);
    }

    if (extras.isValid()) scenes.fromValueTree (extras.getChildWithName ("SCENES"));
    else                  scenes.clearAll();

    if (includeSession && extras.isValid())
    {
        midiLearn.fromString (extras.getProperty ("midiMap").toString());
        uiScale.store ((float) extras.getProperty ("uiScale", 1.0f));
        uiExpanded.store ((bool) extras.getProperty ("uiExpanded", false));
        uiSelectedModule.store ((int) extras.getProperty ("uiSelected", 0));
        presets.setCurrentLabel (extras.getProperty ("presetName", "Init").toString(),
                                 extras.getProperty ("presetCategory", "Init").toString());
    }
}

void ChromaRackAudioProcessor::resetToDefaults()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    // every engine starts switched off in a factory preset
    for (auto* id : { ids::grainOn, ids::captureOn, ids::lossOn, ids::mediaOn, ids::loopOn, ids::timeOn })
        if (auto* p = state.getParameter (id)) p->setValueNotifyingHost (0.0f);

    for (int c = 0; c < ids::numMotionChannels; ++c)
        setCurve (c, ModulationEngine::defaultCurve (c));
    scenes.clearAll();
}

void ChromaRackAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = createStateTree (true).createXml())
        copyXmlToBinary (*xml, dest);
}

void ChromaRackAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            restoreStateTree (juce::ValueTree::fromXml (*xml), true);
}

juce::AudioProcessorEditor* ChromaRackAudioProcessor::createEditor()
{
    return new ChromaRackAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChromaRackAudioProcessor();
}
