#include "LoopModule.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
void LoopModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::loopOn);
    mixParam.attach (s, ids::loopMix);
    record.attach (s, ids::loopRecord);
    overdub.attach (s, ids::loopOverdub);
    play.attach (s, ids::loopPlay);
    length.attach (s, ids::loopLength);
    feedback.attach (s, ids::loopFeedback);
    reverse.attach (s, ids::loopReverse);
    pitch.attach (s, ids::loopPitch);
    stability.attach (s, ids::loopStability);
    modulation.attach (s, ids::loopModulation);
}

void LoopModule::prepareModule (double sampleRateIn, int)
{
    maxLength = (int) (sampleRateIn * 32.0);
    bufL.assign ((size_t) maxLength + 4, 0.0f);
    bufR.assign ((size_t) maxLength + 4, 0.0f);
    wobble.setRate (1.3f, (float) sampleRateIn);
    playGain.reset (sampleRateIn, 0.015);
    resetModule();
}

void LoopModule::resetModule()
{
    std::fill (bufL.begin(), bufL.end(), 0.0f);
    std::fill (bufR.begin(), bufR.end(), 0.0f);
    recordedLength = recPos = 0; readPos = 0.0; recording = false;
    lastRecord = record.on();
    uiState.store ((int) State::Empty);
}

void LoopModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    const bool recNow = record.on();
    if (recNow && ! lastRecord)            // rising edge — start a fresh take
    {
        recording = true; recPos = 0; recordedLength = 0; readPos = 0.0;
    }
    else if (! recNow && lastRecord && recording)   // falling edge — close the loop
    {
        recording = false;
        recordedLength = recPos;
        readPos = 0.0;
    }
    lastRecord = recNow;

    const bool  playing  = play.on() && recordedLength > 64 && ! recording;
    const bool  dubbing  = playing && overdub.on();
    const float fb       = feedback.get (mod);
    const float stab     = stability.get (mod);
    const float modDepth = modulation.get (mod);
    const float baseRate = dsp::semitonesToRatio (pitch.get (mod)) * (reverse.on() ? -1.0f : 1.0f);
    const int   loopLen  = std::max (64, (int) ((float) recordedLength * length.get (mod)));
    const float modInc   = 0.45f / sr();
    const float passDecay = fb < 0.999f ? std::pow (fb, std::min (1.0f, std::abs (baseRate))) : 1.0f;
    playGain.setTargetValue (playing ? 1.0f : 0.0f);

    for (int i = 0; i < n; ++i)
    {
        const float inL = L[i], inR = R[i];
        float outL = 0.0f, outR = 0.0f;

        if (recording)
        {
            if (recPos < maxLength)
            {
                bufL[(size_t) recPos] = inL;
                bufR[(size_t) recPos] = inR;
                ++recPos;
            }
            else { recording = false; recordedLength = recPos; }
        }
        else if (recordedLength > 64)
        {
            modPhase += modInc;
            if (modPhase >= 1.0f) modPhase -= 1.0f;
            const float drift = (1.0f - stab) * 0.035f * wobble.next (rng)
                              + modDepth * 0.02f * std::sin (dsp::twoPi * modPhase);
            const double rate = (double) (baseRate * (1.0f + drift));

            const double fl = std::floor (readPos);
            const int idx  = juce::jlimit (0, loopLen - 1, (int) fl);
            const int nxt  = (idx + 1) % loopLen;
            const float f  = (float) (readPos - fl);
            const float g  = playGain.getNextValue();

            // short crossfade around the loop seam
            const float seam = std::min (1.0f, std::min ((float) idx, (float) (loopLen - idx)) / (0.004f * sr()));
            outL = dsp::lerp (bufL[(size_t) idx], bufL[(size_t) nxt], f) * g * (0.15f + 0.85f * seam);
            outR = dsp::lerp (bufR[(size_t) idx], bufR[(size_t) nxt], f) * g * (0.15f + 0.85f * seam);

            if (playing)
            {
                // per-pass decay + optional overdub at the current head
                bufL[(size_t) idx] = bufL[(size_t) idx] * passDecay + (dubbing ? inL : 0.0f);
                bufR[(size_t) idx] = bufR[(size_t) idx] * passDecay + (dubbing ? inR : 0.0f);

                readPos += rate;
                while (readPos >= (double) loopLen) readPos -= (double) loopLen;
                while (readPos < 0.0) readPos += (double) loopLen;
            }
        }

        L[i] = outL;
        R[i] = outR;
    }

    State st = State::Empty;
    if (recording)                st = State::Recording;
    else if (recordedLength > 64) st = dubbing ? State::Overdubbing : (playing ? State::Playing : State::Stopped);
    uiState.store ((int) st, std::memory_order_relaxed);
    uiPosition.store (recording ? (float) recPos / (float) maxLength
                                : (recordedLength > 64 ? (float) (readPos / (double) loopLen) : 0.0f), std::memory_order_relaxed);
    uiLength.store ((float) (recording ? recPos : loopLen) / sr(), std::memory_order_relaxed);
}
}
