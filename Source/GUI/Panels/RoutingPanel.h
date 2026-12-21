#pragma once
#include "../UiContext.h"
#include "../Components/IlluminatedButton.h"
#include "../Components/Knob.h"

namespace chroma
{
    // Patch-bay style routing editor.
    //  • mode buttons: Serial / Parallel / Split / Feedback
    //  • drag a module chip onto another chip  → swap their positions
    //  • drag from a chip's OUT jack onto a chip → patch that module right after it
    //  • double-click a chip                    → engine on/off
    class RoutingPanel : public juce::Component
    {
    public:
        explicit RoutingPanel (UiContext& ctx);
        ~RoutingPanel() override;

        void refresh();
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        class PatchCanvas;

        UiContext& ctx;
        std::unique_ptr<PatchCanvas> canvas;
        juce::OwnedArray<IlluminatedButton> modeButtons;
        std::unique_ptr<juce::ParameterAttachment> modeAttachment;
        Knob splitKnob, feedbackKnob;
        int mode = 0;
    };
}
