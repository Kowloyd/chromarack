#pragma once
#include "EffectModule.h"
#include <array>

namespace chroma
{
    // MODULE 01 — CHROMA GRAIN : stereo granular cloud with freeze and feedback.
    class GrainModule final : public EffectModule
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s) override;

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;

    private:
        struct Grain
        {
            bool active = false;
            double pos = 0.0;
            float inc = 1.0f, length = 1.0f, age = 0.0f, gainL = 1.0f, gainR = 1.0f;
        };

        void spawn (float positionNorm, float lengthSamples, float ratio, float spread);
        inline float readBuffer (const std::vector<float>& b, double pos) const noexcept;

        std::array<Grain, 48> grains;
        std::vector<float> bufL, bufR;
        int mask = 0, writePos = 0;
        float samplesToNext = 0.0f, fbL = 0.0f, fbR = 0.0f;
        dsp::Rng rng { 0x6A09E667u };
        dsp::DcBlocker dcL, dcR;

        ModParam position, size, density, texture, pitch, spread, feedback, freeze;
    };
}
