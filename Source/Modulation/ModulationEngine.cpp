#include "ModulationEngine.h"
#include "../Parameters/ParameterIDs.h"
#include "../Parameters/ParameterLayout.h"

namespace chroma
{
void ModulationEngine::attach (juce::AudioProcessorValueTreeState& s)
{
    for (int c = 0; c < numChannels; ++c)
    {
        auto& ch = channels[(size_t) c];
        ch.rate      = s.getRawParameterValue (ids::motion (c, ids::mRate));
        ch.depth     = s.getRawParameterValue (ids::motion (c, ids::mDepth));
        ch.phase     = s.getRawParameterValue (ids::motion (c, ids::mPhase));
        ch.offset    = s.getRawParameterValue (ids::motion (c, ids::mOffset));
        ch.direction = s.getRawParameterValue (ids::motion (c, ids::mDirection));
        ch.shape     = s.getRawParameterValue (ids::motion (c, ids::mShape));
        ch.curve     = s.getRawParameterValue (ids::motion (c, ids::mCurve));
        ch.smooth    = s.getRawParameterValue (ids::motion (c, ids::mSmooth));
        ch.sync      = s.getRawParameterValue (ids::motion (c, ids::mSync));
        ch.rateParam = s.getParameter (ids::motion (c, ids::mRate));
        activeCurves[(size_t) c] = pendingCurves[(size_t) c] = defaultCurve (c);
    }
    for (int i = 0; i < (int) slots.size(); ++i)
    {
        slots[(size_t) i].src = s.getRawParameterValue (ids::modSource (i));
        slots[(size_t) i].dst = s.getRawParameterValue (ids::modDest (i));
        slots[(size_t) i].amt = s.getRawParameterValue (ids::modAmount (i));
        slots[(size_t) i].on  = s.getRawParameterValue (ids::modEnabled (i));
    }
}

void ModulationEngine::prepare (double sr) { sampleRate = sr; reset(); }

void ModulationEngine::reset()
{
    for (auto& ch : channels) { ch.ph = 0.0; ch.smoothed = 0.0f; }
    offsets.fill (0.0f);
    sources.fill (0.0f);
    envValue = randomValue = randomTarget = randomTimer = 0.0f;
}

void ModulationEngine::setCurve (int channel, const Curve& curve)
{
    if (! juce::isPositiveAndBelow (channel, numChannels)) return;
    const juce::SpinLock::ScopedLockType lock (curveLock);
    pendingCurves[(size_t) channel] = curve;
    pendingDirty[(size_t) channel] = true;
}

ModulationEngine::Curve ModulationEngine::defaultCurve (int channel)
{
    Curve c {};
    for (int i = 0; i < curveSize; ++i)
    {
        const float x = (float) i / (float) (curveSize - 1);
        switch (channel % 4)
        {
            case 0:  c[(size_t) i] = 0.5f - 0.5f * std::cos (dsp::twoPi * x); break;          // breath
            case 1:  c[(size_t) i] = std::pow (1.0f - x, 2.2f); break;                        // pluck
            case 2:  c[(size_t) i] = x < 0.5f ? std::pow (x * 2.0f, 0.5f) : 1.0f - (x - 0.5f) * 2.0f; break;
            default: c[(size_t) i] = 0.5f + 0.35f * std::sin (dsp::twoPi * x * 2.0f) * (1.0f - x); break;
        }
    }
    return c;
}

float ModulationEngine::warpPhase (float p, float curve) noexcept
{
    // curve > 0 : acceleration (slow start), curve < 0 : deceleration (fast start)
    if (std::abs (curve) < 1.0e-3f) return p;
    return curve > 0.0f ? std::pow (p, 1.0f + 3.0f * curve)
                        : 1.0f - std::pow (1.0f - p, 1.0f - 3.0f * curve);
}

float ModulationEngine::evaluateShape (int shape, float p, const Curve& t, float rnd) noexcept
{
    p = juce::jlimit (0.0f, 0.99999f, p);
    switch (shape)
    {
        case ShapeCurve:
        {
            const float x  = p * (float) (curveSize - 1);
            const int   i  = (int) x;
            const float f  = x - (float) i;
            return dsp::lerp (t[(size_t) i], t[(size_t) juce::jmin (i + 1, curveSize - 1)], f);
        }
        case ShapeSine:     return 0.5f - 0.5f * std::cos (dsp::twoPi * p);
        case ShapeTriangle: return p < 0.5f ? p * 2.0f : 2.0f - p * 2.0f;
        case ShapeRamp:     return p;
        case ShapeSquare:   return p < 0.5f ? 1.0f : 0.0f;
        case ShapeRandom:   return rnd;
        case ShapeSteps:    return t[(size_t) (juce::jmin (15, (int) (p * 16.0f)) * 4)];
        case ShapeEnvelope: return p < 0.08f ? p / 0.08f                                   // fast attack
                                             : std::pow (1.0f - (p - 0.08f) / 0.92f, 2.2f); // shaped decay
        default:            return 0.5f;
    }
}

void ModulationEngine::process (float inputPeak, int numSamples, const HostTiming& timing)
{
    {   // pick up curves drawn in the GUI without ever blocking the audio thread
        const juce::SpinLock::ScopedTryLockType lock (curveLock);
        if (lock.isLocked())
            for (int c = 0; c < numChannels; ++c)
                if (pendingDirty[(size_t) c]) { activeCurves[(size_t) c] = pendingCurves[(size_t) c]; pendingDirty[(size_t) c] = false; }
    }

    const float dt = (float) numSamples / (float) sampleRate;

    // Transient detector shared by all ENVELOPE channels (one-shot retrigger).
    bool onset = false;
    if (onsetArmed && inputPeak > 0.03f && inputPeak > onsetReference * 1.8f) { onset = true; onsetArmed = false; }
    onsetReference = std::max (inputPeak, onsetReference * std::exp (-dt / 0.12f));
    if (inputPeak < onsetReference * 0.6f) onsetArmed = true;

    for (int c = 0; c < numChannels; ++c)
    {
        auto& ch = channels[(size_t) c];
        const bool synced = ch.sync->load() > 0.5f;
        const float phaseOffset = ch.phase->load();
        double prev = ch.ph;
        float p = 0.0f;

        if ((int) ch.shape->load() == ShapeEnvelope)
        {
            // one-shot: restarts on each input transient, length = 1 / RATE, then holds at the end
            if (onset) { ch.ph = 0.0; ch.envelopeDone = false; }
            else if (! ch.envelopeDone)
            {
                ch.ph += (double) ch.rate->load() * dt;
                if (ch.ph >= 1.0) { ch.ph = 0.9999; ch.envelopeDone = true; }
            }
            p = (float) ch.ph;
        }
        else
        {
            if (synced)
            {
                const auto& div = syncDivisions()[(size_t) syncDivisionIndexFromNormalised (ch.rateParam->getValue())];
                if (timing.playing && timing.ppqValid)
                {
                    const double cycles = timing.ppq / div.beats;
                    ch.ph = cycles - std::floor (cycles);
                }
                else
                {
                    ch.ph += (timing.bpm / 60.0) / div.beats * dt;
                }
            }
            else
            {
                ch.ph += (double) ch.rate->load() * dt;
            }

            ch.ph -= std::floor (ch.ph);
            if (ch.ph < prev) ch.randomValue = rng.uni();   // new random step per cycle

            p = (float) ch.ph + phaseOffset;
            p -= std::floor (p);

            switch ((int) ch.direction->load())
            {
                case Reverse:  p = 1.0f - p; break;
                case PingPong: p = p < 0.5f ? p * 2.0f : 2.0f - p * 2.0f; break;
                default: break;
            }
        }

        const float warped = warpPhase (p, ch.curve->load());
        const float uni    = evaluateShape ((int) ch.shape->load(), warped, activeCurves[(size_t) c], ch.randomValue);
        const float bi     = juce::jlimit (-1.0f, 1.0f, (uni * 2.0f - 1.0f) * ch.depth->load() + ch.offset->load());

        const float smooth = ch.smooth->load();
        const float tau    = smooth * smooth * 0.5f;                 // up to 500 ms
        const float a      = tau < 1.0e-4f ? 1.0f : 1.0f - std::exp (-dt / tau);
        ch.smoothed += a * (bi - ch.smoothed);

        sources[(size_t) ModSource::Motion1 + (size_t) c] = ch.smoothed;
        uiValue[(size_t) c].store (ch.smoothed, std::memory_order_relaxed);
        uiPhase[(size_t) c].store (p, std::memory_order_relaxed);
    }

    // Envelope follower (unipolar 0..1)
    {
        const float target = juce::jlimit (0.0f, 1.0f, inputPeak * 3.0f);
        const float coef   = 1.0f - std::exp (-dt / (target > envValue ? 0.005f : 0.18f));
        envValue += coef * (target - envValue);
        sources[(size_t) ModSource::Envelope] = envValue;
    }

    // Smooth random (bipolar)
    {
        randomTimer -= dt;
        if (randomTimer <= 0.0f) { randomTarget = rng.bi(); randomTimer = 0.25f + rng.uni() * 0.5f; }
        randomValue += (1.0f - std::exp (-dt / 0.12f)) * (randomTarget - randomValue);
        sources[(size_t) ModSource::Random] = randomValue;
    }

    offsets.fill (0.0f);
    for (auto& s : slots)
    {
        const int src = (int) s.src->load();
        const int dst = (int) s.dst->load();
        if (src <= 0 || dst <= 0 || src >= numModSources || dst >= numModTargets) continue;
        if (s.on->load() < 0.5f) continue;                                // slot switched off
        offsets[(size_t) dst] += sources[(size_t) src] * s.amt->load();
    }
    for (int t = 0; t < numModTargets; ++t)
    {
        offsets[(size_t) t] = juce::jlimit (-1.0f, 1.0f, offsets[(size_t) t]);
        uiOffset[(size_t) t].store (offsets[(size_t) t], std::memory_order_relaxed);
    }
    for (int s = 0; s < numModSources; ++s)
        uiSource[(size_t) s].store (sources[(size_t) s], std::memory_order_relaxed);
}
}
