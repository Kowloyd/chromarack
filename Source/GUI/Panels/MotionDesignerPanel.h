#pragma once
#include "../UiContext.h"
#include "../Components/IlluminatedButton.h"
#include "../Components/Knob.h"
#include "../Components/ChoiceSelector.h"
#include "../Components/ToggleSwitch.h"

namespace chroma
{
    // Eight-channel modulation designer with an interactive curve display.
    //   draw            : freehand curve (switches the channel to CURVE)
    //   in STEPS shape  : draw 16 step levels
    //   shift-drag      : move the whole curve up / down
    //   alt-drag        : smoothing brush
    //   right-click     : shape presets
    class MotionDesignerPanel : public juce::Component
    {
    public:
        explicit MotionDesignerPanel (UiContext& ctx);
        ~MotionDesignerPanel() override;

        void refresh();
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        class Display;

        void selectChannel (int ch);
        void rebuildControls();

        UiContext& ctx;
        int channel = 0;
        std::unique_ptr<Display> display;
        juce::OwnedArray<IlluminatedButton> channelButtons;
        juce::OwnedArray<Knob> knobs;
        ChoiceSelector shape, direction;
        ToggleSwitch sync;
    };
}
