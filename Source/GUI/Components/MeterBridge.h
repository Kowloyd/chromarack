#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>

namespace chroma
{
    // Restrained segmented stereo meter bridge (IN L/R, OUT L/R) with peak hold.
    class MeterBridge : public juce::Component
    {
    public:
        MeterBridge();
        void setLevels (const std::array<float, 4>& peaks);   // linear peaks since last update
        void paint (juce::Graphics&) override;

    private:
        static constexpr int segments = 30;
        static float toNorm (float gain);

        std::array<float, 4> display {}, hold {};
        std::array<int, 4> holdTimer {};
    };
}
