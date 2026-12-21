#pragma once
#include "EffectModule.h"
#include <array>

namespace chroma
{
    // MODULE 04 — CHROMA MEDIA : worn tape / cassette transport.
    class MediaModule final : public EffectModule
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s) override;

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;

    private:
        std::array<dsp::DelayLine, 2> lines;
        std::array<dsp::Svf, 2> lowpass, highpass;
        std::array<dsp::Biquad, 2> bump;
        std::array<dsp::OnePole, 2> hissTone;
        dsp::SmoothRandom driftWalk, flutterWalk, motorWalk;
        dsp::Rng rng { 0x3C6EF372u };
        float wowPhase = 0.0f, flutterPhase = 0.0f, humPhase = 0.0f;
        int dipRemaining = 0;
        float dipGain = 1.0f, dipDepth = 0.0f;

        ModParam wow, flutter, drift, saturation, headBump, noise, dropout, bandwidth, mechanical;
    };
}
