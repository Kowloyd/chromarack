#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace chroma
{
    // Warm cream backlit push button — the CHROMA RACK signature control.
    //
    // Bound to a parameter it behaves like a hardware footswitch:
    //   tap  → latch (toggle)
    //   hold → momentary (state reverts on release after ~350 ms)
    // Unbound, it is a lit/unlit selector driven by onClick + setLit().
    class IlluminatedButton : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        enum class Mode { TapOrHold, Latching, Momentary };

        explicit IlluminatedButton (const juce::String& text = {}, bool textInside = true);
        ~IlluminatedButton() override;

        void attach (juce::RangedAudioParameter& parameter, Mode mode = Mode::TapOrHold);
        void setLit (bool shouldBeLit)          { if (lit != shouldBeLit) { lit = shouldBeLit; repaint(); } }
        bool isLit() const noexcept             { return lit; }
        void setText (const juce::String& t)    { text = t; repaint(); }
        void setAccent (juce::Colour c)         { accent = c; repaint(); }
        void setSecondaryMark (const juce::String& s) { if (mark != s) { mark = s; repaint(); } }

        std::function<void (const juce::MouseEvent&)> onClick;

        void paint (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;

    private:
        void setParam (bool on);

        std::unique_ptr<juce::ParameterAttachment> attachment;
        Mode mode = Mode::TapOrHold;
        juce::String text, mark;
        bool textInside = true, lit = false, pressed = false, momentary = false, stateBeforePress = false;
        juce::uint32 pressTime = 0;
        juce::Colour accent { 0xffffe6b3 };
    };
}
