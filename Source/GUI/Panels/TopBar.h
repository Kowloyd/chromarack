#pragma once
#include "../UiContext.h"
#include "../Components/IlluminatedButton.h"
#include "../Components/ChoiceSelector.h"

namespace chroma
{
    // Branding, preset window and global view settings.
    class TopBar : public juce::Component, private juce::ChangeListener
    {
    public:
        explicit TopBar (UiContext& ctx);
        ~TopBar() override;

        std::function<void()> onBrowse;
        std::function<void (bool expanded)> onViewMode;
        std::function<void (float scale)> onZoom;

        void setExpanded (bool e);
        void setZoom (float scale);

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        void changeListenerCallback (juce::ChangeBroadcaster*) override;
        juce::Rectangle<float> presetWindow() const;

        UiContext& ctx;
        IlluminatedButton prev { "<" }, next { ">" }, save { "SAVE" }, browse { "BROWSE" };
        IlluminatedButton compact { "COMPACT" }, expanded { "EXPANDED" };
        ChoiceSelector zoom;
        static constexpr float zoomSteps[] = { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f };
    };
}
