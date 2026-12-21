#pragma once
#include "../UiContext.h"
#include "../Components/ChoiceSelector.h"
#include "../Components/Led.h"

namespace chroma
{
    // Eight assignment slots: SOURCE → DESTINATION with a bipolar depth bar.
    class ModMatrixPanel : public juce::Component
    {
    public:
        explicit ModMatrixPanel (UiContext& ctx);
        ~ModMatrixPanel() override;

        void refresh();
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        struct Row
        {
            ChoiceSelector source, dest;
            juce::Slider amount;
            Led activity;
            std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> amountAttachment;
        };

        UiContext& ctx;
        juce::OwnedArray<Row> rows;
    };
}
