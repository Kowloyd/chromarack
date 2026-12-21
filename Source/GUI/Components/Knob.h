#pragma once
#include "../UiContext.h"
#include "../ModuleDefinitions.h"

namespace chroma
{
    // Rotary control bound to one parameter.
    //  • drag / wheel, Shift-drag for fine adjustment, double-click = default
    //  • value replaces the engraved label while hovered or dragged
    //  • right-click: MIDI Learn / Clear MIDI / Reset
    //  • thin arc shows live modulation from the matrix
    class Knob : public juce::Component
    {
    public:
        Knob (UiContext& ctx, const juce::String& paramId, const juce::String& label, KnobStyle style);
        ~Knob() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;

        void setLabelColour (juce::Colour c);
        void setValueFormatter (std::function<juce::String (float)> fn) { formatter = std::move (fn); }
        void setLabelHeight (float h) { labelHeight = h; resized(); }

        // Called by the editor timer: modulation ring + MIDI learn blink.
        void refresh();

        const juce::String& getParamId() const noexcept { return paramId; }
        juce::RangedAudioParameter& getParameter() const noexcept { return parameter; }

    private:
        class Dial : public juce::Slider
        {
        public:
            std::function<void()> onPopup;
            void mouseDown (const juce::MouseEvent& e) override
            {
                if (e.mods.isPopupMenu()) { popupClick = true; if (onPopup) onPopup(); return; }
                popupClick = false;
                juce::Slider::mouseDown (e);
            }
            void mouseDrag (const juce::MouseEvent& e) override { if (! popupClick) juce::Slider::mouseDrag (e); }
            void mouseUp (const juce::MouseEvent& e) override   { if (! popupClick) juce::Slider::mouseUp (e); }
        private:
            bool popupClick = false;
        };

        void showMenu();
        juce::String valueText() const;
        bool isLearning() const;

        UiContext& ctx;
        juce::String paramId, label;
        juce::RangedAudioParameter& parameter;
        Dial dial;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::Colour labelColour { 0xffece4d2 };
        std::function<juce::String (float)> formatter;
        ModTarget modTarget = ModTarget::None;
        float labelHeight = 14.0f, lastMod = 0.0f;
        bool hovering = false, dragging = false, lastLearning = false;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Knob)
    };
}
