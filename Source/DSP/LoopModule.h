#pragma once
#include "EffectModule.h"

namespace chroma
{
    // MODULE 05 — CHROMA LOOP : varispeed looper with overdub, reverse and
    // per-pass decay. The loop survives disabling the module.
    class LoopModule final : public EffectModule
    {
    public:
        enum class State : int { Empty = 0, Recording, Playing, Overdubbing, Stopped };

        void attach (juce::AudioProcessorValueTreeState& s) override;

        // GUI telemetry
        State getState() const noexcept           { return (State) uiState.load (std::memory_order_relaxed); }
        float getPositionNorm() const noexcept    { return uiPosition.load (std::memory_order_relaxed); }
        float getLengthSeconds() const noexcept   { return uiLength.load (std::memory_order_relaxed); }

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;
        bool resetsWhenDisabled() const override { return false; }

    private:
        std::vector<float> bufL, bufR;
        int recordedLength = 0, recPos = 0, maxLength = 0;
        double readPos = 0.0;
        bool recording = false, lastRecord = false;
        float modPhase = 0.0f;
        dsp::SmoothRandom wobble;
        dsp::Rng rng { 0xA54FF53Au };
        juce::SmoothedValue<float> playGain;

        std::atomic<int> uiState { 0 };
        std::atomic<float> uiPosition { 0.0f }, uiLength { 0.0f };

        ModParam record, overdub, play, length, feedback, reverse, pitch, stability, modulation;
    };
}
