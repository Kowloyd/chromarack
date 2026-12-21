#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "ModuleDefinitions.h"

namespace chroma
{
    // One LookAndFeel for the whole rack. Knob styles are selected per slider
    // through component properties so plain juce::Slider/attachments can be used.
    class ChromaLookAndFeel final : public juce::LookAndFeel_V4
    {
    public:
        ChromaLookAndFeel();

        // Shared knob renderer (also used for static previews).
        static void drawKnob (juce::Graphics& g, juce::Rectangle<float> bounds, float proportion,
                              float startAngle, float endAngle, KnobStyle style,
                              juce::Colour tickColour, float modOffset, bool highlighted);

        void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                               float startAngle, float endAngle, juce::Slider&) override;

        void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                               juce::Slider::SliderStyle, juce::Slider&) override;

        void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
        juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;

        juce::Font getPopupMenuFont() override;
        void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;

        void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
        juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
        juce::Font getAlertWindowTitleFont() override;
        juce::Font getAlertWindowMessageFont() override;

        void fillTextEditorBackground (juce::Graphics&, int width, int height, juce::TextEditor&) override;
        void drawTextEditorOutline (juce::Graphics&, int width, int height, juce::TextEditor&) override;
        void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int width, int height, bool isVertical,
                            int thumbStart, int thumbSize, bool isMouseOver, bool isMouseDown) override;
    };
}
