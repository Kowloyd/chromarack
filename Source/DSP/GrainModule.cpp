#include "GrainModule.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
void GrainModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::grainOn);
    mixParam.attach (s, ids::grainWet);
    position.attach (s, ids::grainPosition);
    size.attach (s, ids::grainSize);
    density.attach (s, ids::grainDensity);
    texture.attach (s, ids::grainTexture);
    pitch.attach (s, ids::grainPitch);
    spread.attach (s, ids::grainSpread);
    feedback.attach (s, ids::grainFeedback);
    freeze.attach (s, ids::grainFreeze);
}

void GrainModule::prepareModule (double sampleRateIn, int)
{
    int size4s = 1;
    while (size4s < (int) (sampleRateIn * 4.0)) size4s <<= 1;
    bufL.assign ((size_t) size4s, 0.0f);
    bufR.assign ((size_t) size4s, 0.0f);
    mask = size4s - 1;
    resetModule();
}

void GrainModule::resetModule()
{
    std::fill (bufL.begin(), bufL.end(), 0.0f);
    std::fill (bufR.begin(), bufR.end(), 0.0f);
    for (auto& g : grains) g.active = false;
    writePos = 0; samplesToNext = 0.0f; fbL = fbR = 0.0f;
    dcL.reset(); dcR.reset();
}

float GrainModule::readBuffer (const std::vector<float>& b, double pos) const noexcept
{
    const double fl = std::floor (pos);
    const int i = (int) fl;
    const float f = (float) (pos - fl);
    return dsp::lerp (b[(size_t) (i & mask)], b[(size_t) ((i + 1) & mask)], f);
}

void GrainModule::spawn (float positionNorm, float lengthSamples, float ratio, float spr)
{
    for (auto& g : grains)
    {
        if (g.active) continue;

        const float maxPos = 2.0f * sr();
        float delay = positionNorm * maxPos
                    + spr * rng.uni() * 0.25f * sr()
                    + lengthSamples * std::max (0.0f, ratio - 1.0f) + 8.0f;
        delay = std::min (delay, (float) mask - lengthSamples * 2.0f - 16.0f);

        g.active = true;
        g.pos    = (double) writePos - (double) delay;
        if (g.pos < 0.0) g.pos += (double) (mask + 1);
        g.inc    = ratio;
        g.length = lengthSamples;
        g.age    = 0.0f;

        const float pan = juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * spr * rng.bi());
        g.gainL = std::cos (pan * dsp::pi * 0.5f) * 1.4142f;
        g.gainR = std::sin (pan * dsp::pi * 0.5f) * 1.4142f;
        return;
    }
}

void GrainModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    const float pos   = position.get (mod);
    const float sizeMs = size.get (mod);
    const float dens  = std::max (0.5f, density.get (mod));
    const float tex   = texture.get (mod);
    const float ratio = dsp::semitonesToRatio (pitch.get (mod));
    const float spr   = spread.get (mod);
    const float fb    = feedback.get (mod);
    const bool frozen = freeze.on();

    const float lenS    = std::max (64.0f, sizeMs * 0.001f * sr());
    const float overlap = dens * sizeMs * 0.001f;
    const float norm    = 1.0f / std::sqrt (std::max (1.0f, overlap));
    const float edge    = std::max (0.075f, 0.5f * (1.0f - 0.85f * tex));
    const double wrap   = (double) (mask + 1);

    for (int i = 0; i < n; ++i)
    {
        if (! frozen)
        {
            bufL[(size_t) writePos] = dsp::softClip (L[i] + fbL * fb);
            bufR[(size_t) writePos] = dsp::softClip (R[i] + fbR * fb);
        }
        writePos = (writePos + 1) & mask;

        samplesToNext -= 1.0f;
        if (samplesToNext <= 0.0f)
        {
            spawn (pos, lenS, ratio, spr);
            samplesToNext = std::max (1.0f, sr() / dens * (1.0f + spr * 0.6f * rng.bi()));
        }

        float outL = 0.0f, outR = 0.0f;
        for (auto& g : grains)
        {
            if (! g.active) continue;
            const float x = g.age / g.length;
            float w = 1.0f;
            if (x < edge)             w = 0.5f - 0.5f * std::cos (dsp::pi * x / edge);
            else if (x > 1.0f - edge) w = 0.5f - 0.5f * std::cos (dsp::pi * (1.0f - x) / edge);

            outL += readBuffer (bufL, g.pos) * w * g.gainL;
            outR += readBuffer (bufR, g.pos) * w * g.gainR;

            g.pos += g.inc;
            if (g.pos >= wrap) g.pos -= wrap;
            g.age += 1.0f;
            if (g.age >= g.length) g.active = false;
        }

        outL = dcL.process (outL * norm);
        outR = dcR.process (outR * norm);
        fbL = outL; fbR = outR;
        L[i] = outL;
        R[i] = outR;
    }
}
}
