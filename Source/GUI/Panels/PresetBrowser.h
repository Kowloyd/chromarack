#pragma once
#include "../UiContext.h"
#include "../Components/IlluminatedButton.h"

namespace chroma
{
    // Hardware-style preset librarian shown as an overlay over the rack.
    class PresetBrowser : public juce::Component,
                          private juce::ListBoxModel,
                          private juce::ChangeListener
    {
    public:
        explicit PresetBrowser (UiContext& ctx);
        ~PresetBrowser() override;

        std::function<void()> onClose;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseUp (const juce::MouseEvent&) override;
        bool keyPressed (const juce::KeyPress&) override;
        void visibilityChanged() override;

    private:
        // ListBoxModel
        int getNumRows() override;
        void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
        void listBoxItemClicked (int row, const juce::MouseEvent&) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
        void changeListenerCallback (juce::ChangeBroadcaster*) override;

        void updateFilter();
        int selectedPreset() const;
        void askForName (const juce::String& title, const juce::String& initial, bool withCategory,
                         std::function<void (juce::String, juce::String)> done);
        juce::Rectangle<int> panelBounds() const;

        UiContext& ctx;
        juce::TextEditor search;
        juce::ListBox list;
        juce::OwnedArray<IlluminatedButton> categoryButtons;
        juce::OwnedArray<IlluminatedButton> actionButtons;
        juce::StringArray categoryNames;
        juce::String category { "All" };
        std::vector<int> filtered;
        std::unique_ptr<juce::FileChooser> chooser;
    };
}
