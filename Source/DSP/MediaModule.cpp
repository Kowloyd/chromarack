#include "MediaModule.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
void MediaModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::mediaOn);
    mixParam.attach (s, ids::mediaMix);
    wow.attach (s, ids::mediaWow);
    flutter.attach (s, ids::mediaFlutter);
    drift.attach (s, ids::mediaDrift);
    saturation.attach (s, ids::mediaSaturation);
    headBump.attach (s, ids::mediaHeadBump);
    noise.attach (s, ids::mediaNoise);
    dropout.attach (s, ids::mediaDropout);
    bandwidth.attach (s, ids::mediaBandwidth);
    mechanical.attach (s, ids::mediaMechanical);
}

void MediaModule::prepareModule (double sampleRateIn, int)
{
    const auto srf = (float) sampleRateIn;
    for (int c = 0; c < 2; ++c)
    {
        lines[(size_t) c].prepare ((int) (sampleRateIn * 0.1));
        highpass[(size_t) c].set (28.0f, 0.7f, srf);
        hissTone[(size_t) c].setCutoff (7000.0f, srf);
    }
    driftWalk.setRate (0.15f, srf);
    flutterWalk.setRate (12.0f, srf);
    motorWalk.setRate (2.5f, srf);
    resetModule();
}

void MediaModule::resetModule()
{
    for (int c = 0; c < 2; ++c)
    {
        lines[(size_t) c].reset(); lowpass[(size_t) c].reset(); highpass[(size_t) c].reset();
        bump[(size_t) c].reset(); hissTone[(size_t) c].reset();
    }
    wowPhase = flutterPhase = humPhase = 0.0f;
    dipRemaining = 0; dipGain = 1.0f;
}

void MediaModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    const float wowAmt   = wow.get (mod);
    const float flutAmt  = flutter.get (mod);
    const float driftAmt = drift.get (mod);
    const float sat      = saturation.get (mod);
    const float mech     = mechanical.get (mod);
    const float hiss     = noise.get (mod) * 0.03f;
    const float dropProb = dropout.get (mod) * 0.0003f;
    const float drive    = 1.0f + sat * 7.0f;
    const float makeup   = 1.0f / std::pow (drive, 0.55f);
    const float msToS    = 0.001f * sr();

    for (int c = 0; c < 2; ++c)
    {
        lowpass[(size_t) c].set (bandwidth.get (mod), 0.6f, sr());
        bump[(size_t) c].setPeak (95.0f, 0.9f, headBump.get (mod) * 7.0f, sr());
    }

    const float wowInc  = (0.55f + 0.2f * mech) / sr();
    const float flutInc = 7.3f / sr();
    const float dipSmooth = dsp::coefFromMs (8.0f, sr());
    float* ch[2] = { L, R };

    for (int i = 0; i < n; ++i)
    {
        wowPhase += wowInc * (1.0f + mech * 0.4f * motorWalk.next (rng));
        if (wowPhase >= 1.0f) wowPhase -= 1.0f;
        flutterPhase += flutInc;
        if (flutterPhase >= 1.0f) flutterPhase -= 1.0f;
        humPhase += 50.0f / sr();
        if (humPhase >= 1.0f) humPhase -= 1.0f;

        const float wowMs  = wowAmt * 6.0f * (0.5f + 0.5f * std::sin (dsp::twoPi * wowPhase));
        const float flutMs = flutAmt * 0.45f * (std::sin (dsp::twoPi * flutterPhase) * 0.6f + flutterWalk.next (rng) * 0.4f);
        const float driftMs = driftAmt * 4.0f * (0.5f + 0.5f * driftWalk.next (rng));
        const float mechMs = mech * 0.25f * std::sin (dsp::twoPi * humPhase * 0.5f);
        const float delayS = (14.0f + wowMs + flutMs + driftMs + mechMs) * msToS;

        if (dipRemaining > 0) --dipRemaining;
        else if (rng.uni() < dropProb) { dipRemaining = (int) ((0.03f + rng.uni() * 0.25f) * sr()); dipDepth = 0.3f + rng.uni() * 0.65f; }
        dipGain += dipSmooth * ((dipRemaining > 0 ? 1.0f - dipDepth : 1.0f) - dipGain);

        for (int c = 0; c < 2; ++c)
        {
            auto& line = lines[(size_t) c];
            line.push (ch[c][i]);
            float x = line.read (delayS + (c == 1 ? 0.07f * msToS * wowAmt : 0.0f));

            x = std::tanh (x * drive) * makeup;
            x = bump[(size_t) c].process (x);
            x = lowpass[(size_t) c].process (x).lp;
            x = highpass[(size_t) c].process (x).hp;
            x += hissTone[(size_t) c].process (rng.bi()) * hiss;
            x += mech * 0.0015f * std::sin (dsp::twoPi * humPhase);          // transport hum
            ch[c][i] = x * dipGain;
        }
    }
}
}
