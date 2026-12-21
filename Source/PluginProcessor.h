#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Modulation/ModulationEngine.h"
#include "DSP/GrainModule.h"
#include "DSP/CaptureModule.h"
#include "DSP/LossModule.h"
#include "DSP/MediaModule.h"
#include "DSP/LoopModule.h"
#include "DSP/TimeModule.h"
#include "DSP/RoutingEngine.h"
#include "State/MidiLearn.h"
#include "State/SceneManager.h"
#include "State/PresetManager.h"

class ChromaRackAudioProcessor final : public juce::AudioProcessor,
                                       private juce::Timer
{
public:
    using Curve = chroma::ModulationEngine::Curve;

    ChromaRackAudioProcessor();
    ~ChromaRackAudioProcessor() override;

    // ---- juce::AudioProcessor ---------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                 { return true; }
    const juce::String getName() const override     { return JucePlugin_Name; }
    bool acceptsMidi() const override               { return true; }
    bool producesMidi() const override              { return false; }
    bool isMidiEffect() const override              { return false; }
    double getTailLengthSeconds() const override    { return 10.0; }
    int getNumPrograms() override                   { return 1; }
    int getCurrentProgram() override                { return 0; }
    void setCurrentProgram (int) override           {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- API used by the GUI and the state managers (message thread) -------
    juce::AudioProcessorValueTreeState& getState() noexcept         { return state; }
    const chroma::ModulationEngine& getModulation() const noexcept  { return modulation; }
    const chroma::EffectModule& getModule (int index) const noexcept;
    const chroma::LoopModule& getLoop() const noexcept              { return loop; }
    const chroma::CaptureModule& getCapture() const noexcept        { return capture; }
    std::array<int, chroma::ids::numModules> getRoutingOrder() const { return routing.currentOrder(); }
    chroma::MidiLearn& getMidiLearn() noexcept                      { return midiLearn; }
    chroma::SceneManager& getScenes() noexcept                      { return scenes; }
    chroma::PresetManager& getPresets() noexcept                    { return presets; }

    // Meter peaks since the last call (0 inL, 1 inR, 2 outL, 3 outR).
    float takeMeterPeak (int channel) noexcept { return meters[(size_t) channel].exchange (0.0f); }

    const Curve& getCurve (int channel) const noexcept { return curves[(size_t) channel]; }
    void setCurve (int channel, const Curve& c);

    juce::ValueTree createStateTree (bool includeSessionData) const;
    void restoreStateTree (const juce::ValueTree& tree, bool includeSessionData);
    void resetToDefaults();

    // UI session state (persisted with the project, not with presets)
    std::atomic<float> uiScale { 1.0f };
    std::atomic<bool>  uiExpanded { false };
    std::atomic<int>   uiSelectedModule { 0 };

private:
    void timerCallback() override;
    static void storePeak (std::atomic<float>& m, float v) noexcept { if (v > m.load (std::memory_order_relaxed)) m.store (v, std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState state;

    chroma::GrainModule   grain;
    chroma::CaptureModule capture;
    chroma::LossModule    loss;
    chroma::MediaModule   media;
    chroma::LoopModule    loop;
    chroma::TimeModule    time;
    chroma::ModulationEngine modulation;
    chroma::RoutingEngine routing;

    chroma::MidiLearn     midiLearn;
    chroma::SceneManager  scenes;
    chroma::PresetManager presets;

    std::array<Curve, chroma::ids::numMotionChannels> curves {};

    chroma::ModParam inGainP, outGainP, mixP, widthP, limiterP, bypassP;
    juce::SmoothedValue<float> inGain, outGain, mixSmooth, widthSmooth, bypassSmooth;
    juce::dsp::Limiter<float> limiter;
    juce::AudioBuffer<float> original, dry;
    std::array<std::atomic<float>, 4> meters {};
    double currentSampleRate = 48000.0;

    static constexpr int controlChunk = 64;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaRackAudioProcessor)
};
