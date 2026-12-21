#pragma once
#include "EffectModule.h"
#include <array>

namespace chroma
{
    // MODULE 06 — CHROMA TIME : precision stereo delay with tone, diffusion,
    // pitch-shifted repeats, saturation and ping-pong width.
    class TimeModule final : public EffectModule
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s) override;
        void setTempo (double bpm) noexcept { tempo = bpm; }

    protected:
        void prepareModule (double sr, int maxBlock) override;
        void resetModule() override;
        void processModule (float* L, float* R, int n, const ModulationEngine& mod) override;

    private:
        std::array<dsp::DelayLine, 2> lines;
        std::array<dsp::Svf, 2> toneFilter;
        std::array<std::array<dsp::Allpass, 2>, 2> diffusers;
        std::array<dsp::PitchShifter, 2> shifters;
        std::array<dsp::DcBlocker, 2> dc;
        std::array<float, 2> fbState {};
        dsp::OnePole timeSmooth;
        float lfoPhase = 0.0f;
        double tempo = 120.0;

        juce::RangedAudioParameter* timeParamPtr = nullptr;
        ModParam time, feedback, tone, modulation, width, diffusion, pitch, saturation, sync;
    };
}
