#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace chroma
{
    // Brushed-steel bat-handle toggle on a hex nut. A real juce::Button so it
    // works with ButtonAttachment, keyboard focus and accessibility.
    class ToggleSwitch : public juce::Button
    {
    public:
        explicit ToggleSwitch (const juce::String& name = {});
        void attach (juce::AudioProcessorValueTreeState& state, const juce::String& paramId);
        void setHorizontal (bool h) { horizontal = h; repaint(); }

    protected:
        void paintButton (juce::Graphics&, bool highlighted, bool down) override;

    private:
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
        bool horizontal = false;
    };
}
