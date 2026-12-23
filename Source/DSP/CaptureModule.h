#pragma once
#include "EffectModule.h"
#include <array>

namespace chroma
{
    // MODULE 02 — CHROMA CAPTURE : transient-triggered capture & sustain.
    // The detector listens to the input; each onset records a short fragment
    // which is then looped with a swell, sustained while the gate is open
    // (or forever with HOLD) and released with DECAY. CAPTURE grabs a fragment
    // manually, independent of the detector, and sustains it while held.
    class CaptureModule final : public EffectModule
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s) override;
        int getStateForUi() const noexcept { return uiState.load (std::memory_order_relaxed); }

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;

    private:
        enum class State { Idle, Recording, Playing, Releasing };

        std::array<std::vector<float>, 2> capL, capR;     // double buffered fragments
        int recBuf = 0, playBuf = 1, recPos = 0, recLen = 0, playLen = 0;
        double playPos = 0.0;
        float amp = 0.0f, oldAmp = 0.0f;
        bool armed = true, hasCapture = false, lastTrigger = false, manualPending = false;
        State state = State::Idle;
        dsp::EnvelopeFollower detector;
        std::atomic<int> uiState { 0 };

        ModParam sensitivity, threshold, attack, release, length, hold, trigger, swell, decay, pitch;
    };
}
