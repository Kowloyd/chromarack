#pragma once
#include "EffectModule.h"
#include <array>

namespace chroma
{
    // MODULE 03 — CHROMA LOSS : digital degradation (codec / converter failure).
    class LossModule final : public EffectModule
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s) override;

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;

    private:
        float phaseAcc = 0.0f;
        std::array<float, 2> held {};
        int dropRemaining = 0;
        float dropGain = 1.0f;
        std::array<dsp::Svf, 2> filter;
        std::array<std::array<dsp::Allpass, 4>, 2> diffusers;
        std::array<dsp::OnePole, 2> noiseTone;
        dsp::Rng rng { 0xBB67AE85u };

        ModParam bits, rate, jitter, dropout, error, cutoff, diffusion, noise;
    };
}
