#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace chroma
{
    // Small indicator LED in a dark bezel. Level 0..1 sets brightness.
    class Led : public juce::Component
    {
    public:
        explicit Led (juce::Colour c = juce::Colour (0xffffe6b3)) : colour (c) { setInterceptsMouseClicks (false, false); }

        void setLedColour (juce::Colour c) { colour = c; repaint(); }
        void setLevel (float l)
        {
            l = juce::jlimit (0.0f, 1.0f, l);
            if (std::abs (l - level) > 0.02f) { level = l; repaint(); }
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            const float d = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
            const auto core = b.withSizeKeepingCentre (d, d);

            if (level > 0.05f)
            {
                g.setColour (colour.withAlpha (0.22f * level));
                g.fillEllipse (core.expanded (d * 0.5f));
            }
            g.setColour (juce::Colour (0xff070708));
            g.fillEllipse (core.expanded (1.4f));
            const auto lit = colour.withMultipliedBrightness (0.25f + 0.75f * level).withMultipliedSaturation (0.6f + 0.4f * level);
            juce::ColourGradient dome (lit.brighter (0.4f * level), core.getCentreX() - d * 0.2f, core.getY(),
                                       lit.darker (0.6f), core.getCentreX(), core.getBottom(), false);
            g.setGradientFill (dome);
            g.fillEllipse (core);
            g.setColour (juce::Colours::white.withAlpha (0.25f + 0.35f * level));
            g.fillEllipse (core.getX() + d * 0.25f, core.getY() + d * 0.15f, d * 0.3f, d * 0.22f);
        }

    private:
        juce::Colour colour;
        float level = 0.0f;
    };
}
