#include "LossModule.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
void LossModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::lossOn);
    mixParam.attach (s, ids::lossMix);
    bits.attach (s, ids::lossBits);
    rate.attach (s, ids::lossRate);
    jitter.attach (s, ids::lossJitter);
    dropout.attach (s, ids::lossDropout);
    error.attach (s, ids::lossError);
    cutoff.attach (s, ids::lossFilter);
    diffusion.attach (s, ids::lossDiffusion);
    noise.attach (s, ids::lossNoise);
}

void LossModule::prepareModule (double sampleRateIn, int)
{
    static constexpr float lengthsMs[2][4] = { { 4.7f, 7.3f, 11.1f, 17.9f }, { 5.3f, 8.1f, 12.7f, 19.3f } };
    for (int c = 0; c < 2; ++c)
    {
        for (int k = 0; k < 4; ++k)
            diffusers[(size_t) c][(size_t) k].prepare ((int) (lengthsMs[c][k] * 0.001 * sampleRateIn));
        noiseTone[(size_t) c].setCutoff (6000.0f, (float) sampleRateIn);
    }
    resetModule();
}

void LossModule::resetModule()
{
    phaseAcc = 0.0f; held = {}; dropRemaining = 0; dropGain = 1.0f;
    for (int c = 0; c < 2; ++c)
    {
        filter[(size_t) c].reset();
        noiseTone[(size_t) c].reset();
        for (auto& ap : diffusers[(size_t) c]) ap.reset();
    }
}

void LossModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    const float levels   = std::exp2 (bits.get (mod) - 1.0f);
    const float step     = std::min (1.0f, rate.get (mod) / sr());
    const float jit      = jitter.get (mod);
    const float dropProb = dropout.get (mod) * 0.0004f;
    const float errProb  = error.get (mod) * error.get (mod) * 0.05f;
    const float diff     = diffusion.get (mod);
    const float noiseAmt = noise.get (mod) * 0.04f;
    const float dropSmooth = dsp::coefFromMs (3.0f, sr());
    for (auto& f : filter) f.set (cutoff.get (mod), 0.8f, sr());

    float* ch[2] = { L, R };

    for (int i = 0; i < n; ++i)
    {
        // sample-rate reduction with clock jitter
        phaseAcc += step * (1.0f + jit * 0.8f * rng.bi());
        const bool tick = phaseAcc >= 1.0f;
        if (tick) phaseAcc -= std::floor (phaseAcc);

        // packet dropouts
        if (dropRemaining > 0) --dropRemaining;
        else if (rng.uni() < dropProb) dropRemaining = (int) ((0.02f + rng.uni() * 0.18f) * sr());
        dropGain += dropSmooth * ((dropRemaining > 0 ? 0.0f : 1.0f) - dropGain);

        for (int c = 0; c < 2; ++c)
        {
            float x = ch[c][i];

            if (tick)
            {
                float q = std::round (x * levels) / levels;           // bit depth
                if (errProb > 0.0f && rng.uni() < errProb)             // bit errors
                {
                    auto word = (int) (q * 32767.0f);
                    word ^= 1 << (int) (rng.uni() * 15.0f);
                    q = juce::jlimit (-1.0f, 1.0f, (float) word / 32767.0f);
                }
                held[(size_t) c] = q;
            }
            x = held[(size_t) c];

            x = filter[(size_t) c].process (x).lp;

            if (diff > 0.001f)
            {
                float d = x;
                for (auto& ap : diffusers[(size_t) c]) d = ap.process (d, 0.62f);
                x = dsp::lerp (x, d, diff);
            }

            x += noiseTone[(size_t) c].process (rng.bi()) * noiseAmt;
            ch[c][i] = x * dropGain;
        }
    }
}
}
