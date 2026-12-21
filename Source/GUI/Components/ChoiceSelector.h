#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace chroma
{
    // Small recessed read-out for choice parameters (or free option lists).
    // Click opens a menu, mouse wheel steps through the options.
    class ChoiceSelector : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ChoiceSelector() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

        void attach (juce::RangedAudioParameter& parameter);
        void setOptions (const juce::StringArray& options, int selected);   // unbound mode
        void setSelectedIndex (int index, bool notify);
        int  getSelectedIndex() const noexcept { return selected; }
        void setFontHeight (float h) { fontHeight = h; repaint(); }
        void setJustification (juce::Justification j) { justification = j; repaint(); }

        std::function<void (int)> onChange;

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    private:
        void choose (int index);

        juce::StringArray options;
        int selected = 0;
        float fontHeight = 10.5f;
        juce::Justification justification { juce::Justification::centred };
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> attachment;
    };
}
