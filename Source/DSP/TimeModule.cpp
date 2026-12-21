#include "TimeModule.h"
#include "../Parameters/ParameterIDs.h"
#include "../Parameters/ParameterLayout.h"

namespace chroma
{
void TimeModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::timeOn);
    mixParam.attach (s, ids::timeMix);
    time.attach (s, ids::timeTime);
    feedback.attach (s, ids::timeFeedback);
    tone.attach (s, ids::timeTone);
    modulation.attach (s, ids::timeModulation);
    width.attach (s, ids::timeWidth);
    diffusion.attach (s, ids::timeDiffusion);
    pitch.attach (s, ids::timePitch);
    saturation.attach (s, ids::timeSaturation);
    sync.attach (s, ids::timeSync);
    timeParamPtr = s.getParameter (ids::timeTime);
}

void TimeModule::prepareModule (double sampleRateIn, int)
{
    static constexpr float apMs[2][2] = { { 6.1f, 9.7f }, { 6.9f, 10.9f } };
    for (int c = 0; c < 2; ++c)
    {
        lines[(size_t) c].prepare ((int) (sampleRateIn * 2.6));
        shifters[(size_t) c].prepare ((float) sampleRateIn);
        for (int k = 0; k < 2; ++k)
            diffusers[(size_t) c][(size_t) k].prepare ((int) (apMs[c][k] * 0.001 * sampleRateIn));
    }
    timeSmooth.setTimeMs (120.0f, (float) sampleRateIn);
    timeSmooth.reset (time.plain() * 0.001f * (float) sampleRateIn);
    resetModule();
}

void TimeModule::resetModule()
{
    for (int c = 0; c < 2; ++c)
    {
        lines[(size_t) c].reset(); toneFilter[(size_t) c].reset(); shifters[(size_t) c].reset(); dc[(size_t) c].reset();
        for (auto& ap : diffusers[(size_t) c]) ap.reset();
    }
    fbState = {};
    lfoPhase = 0.0f;
}

void TimeModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    float delayMs = time.get (mod);
    if (sync.on() && timeParamPtr != nullptr)
    {
        const auto& div = syncDivisions()[(size_t) syncDivisionIndexFromNormalised (timeParamPtr->convertTo0to1 (delayMs))];
        delayMs = (float) (60000.0 / juce::jmax (20.0, tempo) * div.beats);
    }
    const float targetS = juce::jlimit (2.0f, (float) lines[0].maxDelay() - 64.0f, delayMs * 0.001f * sr());

    const float fb    = feedback.get (mod);
    const float tilt  = tone.get (mod);
    const float modA  = modulation.get (mod) * 0.0035f * sr();
    const float w     = width.get (mod) * 0.5f;
    const float diff  = diffusion.get (mod);
    const float ratio = dsp::semitonesToRatio (pitch.get (mod));
    const bool  shift = std::abs (ratio - 1.0f) > 1.0e-3f;
    const float sat   = saturation.get (mod);
    const float drive = 1.0f + sat * 4.0f;
    const float lfoInc = (0.3f + modulation.get (mod) * 1.2f) / sr();

    const float cutoff = tilt < 0.0f ? 18000.0f * std::pow (0.04f, -tilt) : 20.0f * std::pow (60.0f, tilt);
    for (auto& f : toneFilter) f.set (cutoff, 0.6f, sr());

    float* ch[2] = { L, R };

    for (int i = 0; i < n; ++i)
    {
        const float d = timeSmooth.process (targetS);
        lfoPhase += lfoInc;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;
        const float lfoL = std::sin (dsp::twoPi * lfoPhase);
        const float lfoR = std::cos (dsp::twoPi * lfoPhase);

        float wet[2];
        wet[0] = lines[0].read (d + modA * (1.0f + lfoL));
        wet[1] = lines[1].read (d + modA * (1.0f + lfoR));

        float fbSig[2];
        for (int c = 0; c < 2; ++c)
        {
            float x = wet[c];
            const auto o = toneFilter[(size_t) c].process (x);
            x = tilt < 0.0f ? o.lp : (tilt > 0.0f ? o.hp : x);
            if (diff > 0.001f)
            {
                float y = x;
                for (auto& ap : diffusers[(size_t) c]) y = ap.process (y, 0.55f * diff + 0.1f);
                x = dsp::lerp (x, y, diff);
            }
            if (shift) x = shifters[(size_t) c].process (x, ratio);
            x = dsp::softClip (x * drive) / drive * (1.0f + sat * 0.5f);
            fbSig[c] = dc[(size_t) c].process (x);
        }

        lines[0].push (ch[0][i] + fb * ((1.0f - w) * fbSig[0] + w * fbSig[1]));
        lines[1].push (ch[1][i] + fb * ((1.0f - w) * fbSig[1] + w * fbSig[0]));

        ch[0][i] = wet[0];
        ch[1][i] = wet[1];
    }
}
}
