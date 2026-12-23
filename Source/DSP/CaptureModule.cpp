#include "CaptureModule.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
void CaptureModule::attach (juce::AudioProcessorValueTreeState& s)
{
    onParam.attach (s, ids::captureOn);
    mixParam.attach (s, ids::captureMix);
    sensitivity.attach (s, ids::captureSensitivity);
    threshold.attach (s, ids::captureThreshold);
    attack.attach (s, ids::captureAttack);
    release.attach (s, ids::captureRelease);
    length.attach (s, ids::captureLength);
    hold.attach (s, ids::captureHold);
    trigger.attach (s, ids::captureTrigger);
    swell.attach (s, ids::captureSwell);
    decay.attach (s, ids::captureDecay);
    pitch.attach (s, ids::capturePitch);
}

void CaptureModule::prepareModule (double sampleRateIn, int)
{
    const auto len = (size_t) (sampleRateIn * 2.1) + 8;
    for (int b = 0; b < 2; ++b) { capL[(size_t) b].assign (len, 0.0f); capR[(size_t) b].assign (len, 0.0f); }
    resetModule();
}

void CaptureModule::resetModule()
{
    state = State::Idle; amp = oldAmp = 0.0f; armed = true; hasCapture = false;
    recPos = recLen = playLen = 0; playPos = 0.0;
    lastTrigger = manualPending = false;
    detector.reset();
}

void CaptureModule::processModule (float* L, float* R, int n, const ModulationEngine& mod)
{
    const float sensGain = dsp::dbToGain (sensitivity.get (mod) * 24.0f);
    const float thrDb    = threshold.get (mod);
    detector.set (attack.get (mod), release.get (mod), sr());
    const int   lenS     = juce::jlimit (64, (int) capL[0].size() - 4, (int) (length.get (mod) * 0.001f * sr()));
    const bool  holding  = hold.on();
    const bool  trig     = trigger.on();
    if (trig && ! lastTrigger) manualPending = true;      // rising edge of the CAPTURE button
    lastTrigger = trig;
    const bool  sustain  = holding || trig;
    const float swellInc = 1.0f / std::max (1.0f, swell.get (mod) * 0.001f * sr());
    const float decayK   = std::exp (std::log (0.001f) / std::max (1.0f, decay.get (mod) * 0.001f * sr()));
    const float duckK    = std::exp (std::log (0.001f) / (0.03f * sr()));
    const double ratio   = (double) dsp::semitonesToRatio (pitch.get (mod));
    const float fadeS    = 0.008f * sr();

    if (holding && state == State::Idle && hasCapture) { state = State::Playing; }

    for (int i = 0; i < n; ++i)
    {
        const float inL = L[i], inR = R[i];
        const float env = detector.process (std::max (std::abs (inL), std::abs (inR)) * sensGain);
        const float envDb = dsp::gainToDb (env);
        const bool gate = envDb > thrDb;
        if (envDb < thrDb - 6.0f) armed = true;

        if (((gate && armed && ! holding) || manualPending) && state != State::Recording)
        {
            manualPending = false;
            state = State::Recording;
            recPos = 0; recLen = lenS; armed = false;
            oldAmp = amp;                                      // old fragment ducks out
        }

        if (state == State::Recording)
        {
            capL[(size_t) recBuf][(size_t) recPos] = inL;
            capR[(size_t) recBuf][(size_t) recPos] = inR;
            if (++recPos >= recLen)
            {
                std::swap (recBuf, playBuf);
                playLen = recLen; playPos = 0.0; amp = 0.0f; oldAmp = 0.0f;
                hasCapture = true;
                state = State::Playing;
            }
        }

        float a = 0.0f;
        switch (state)
        {
            case State::Recording: oldAmp *= duckK; a = oldAmp; break;
            case State::Playing:
                amp = std::min (1.0f, amp + swellInc);
                if (! sustain && envDb < thrDb - 6.0f) state = State::Releasing;
                a = amp; break;
            case State::Releasing:
                amp *= decayK;
                if (amp < 1.0e-4f) { amp = 0.0f; state = State::Idle; }
                if (sustain) state = State::Playing;
                a = amp; break;
            case State::Idle: default: a = 0.0f; break;
        }

        float outL = 0.0f, outR = 0.0f;
        if (a > 0.0f && playLen > 0)
        {
            const double fl = std::floor (playPos);
            const int   idx = (int) fl;
            const float f   = (float) (playPos - fl);
            const int   nxt = (idx + 1) % playLen;
            const auto& bl = capL[(size_t) playBuf];
            const auto& br = capR[(size_t) playBuf];
            const float fade = std::min (1.0f, std::min ((float) playPos, (float) playLen - (float) playPos) / fadeS);
            outL = dsp::lerp (bl[(size_t) idx], bl[(size_t) nxt], f) * a * fade;
            outR = dsp::lerp (br[(size_t) idx], br[(size_t) nxt], f) * a * fade;

            playPos += ratio;
            while (playPos >= (double) playLen) playPos -= (double) playLen;
        }

        L[i] = outL;
        R[i] = outR;
    }

    uiState.store ((int) state, std::memory_order_relaxed);
}
}
