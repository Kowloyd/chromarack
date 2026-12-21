#pragma once
#include "../UiContext.h"
#include "../Components/Knob.h"
#include "../Components/ToggleSwitch.h"
#include "../Components/IlluminatedButton.h"
#include "../Components/MeterBridge.h"

namespace chroma
{
    // Bottom strip: master controls, the eight scenes with A/B morph, metering.
    class MasterPanel : public juce::Component
    {
    public:
        explicit MasterPanel (UiContext& ctx);
        ~MasterPanel() override;

        void refresh();
        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        enum class SceneAction { Recall, Store, AssignA, AssignB };
        void sceneClicked (int index);
        void setAction (SceneAction a);
        void updateSceneButtons();

        UiContext& ctx;
        Knob input, output, mix, width, glide;
        ToggleSwitch limiter;
        IlluminatedButton bypass { "BYPASS", false };
        juce::OwnedArray<IlluminatedButton> scenes;
        IlluminatedButton store { "STORE" }, assignA { "A" }, assignB { "B" };
        juce::Slider morph;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> morphAttachment;
        MeterBridge meters;
        SceneAction action = SceneAction::Recall;
        juce::Rectangle<int> masterArea, sceneArea;
    };
}
