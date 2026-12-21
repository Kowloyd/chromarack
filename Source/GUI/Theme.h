#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// =============================================================================
//  CHROMA RACK visual system — colours, type, small drawing helpers.
// =============================================================================
namespace chroma::theme
{
    // chassis
    inline const juce::Colour chassis      { 0xff101113 };
    inline const juce::Colour chassisLight { 0xff1b1d20 };
    inline const juce::Colour rail         { 0xff26282c };
    inline const juce::Colour recess       { 0xff0a0b0c };
    inline const juce::Colour hairline     { 0x14ffffff };

    // signature warm cream
    inline const juce::Colour cream        { 0xffece4d2 };
    inline const juce::Colour creamDim     { 0xffbfb6a3 };
    inline const juce::Colour creamGlow    { 0xffffe6b3 };
    inline const juce::Colour ink          { 0xff151617 };
    inline const juce::Colour seaPine      { 0xff6f9e92 };   // secondary accent (lighter than the panel)
    inline const juce::Colour recRed       { 0xffc9654f };   // muted record indicator
    inline const juce::Colour meterGreen   { 0xff8fae8a };

    // module panels (01–06)
    inline juce::Colour moduleColour (int index)
    {
        static const juce::Colour c[6] = { juce::Colour (0xff34383b), juce::Colour (0xffb7aa98), juce::Colour (0xff244c50),
                                           juce::Colour (0xff365d55), juce::Colour (0xff26364e), juce::Colour (0xff41464a) };
        return c[juce::jlimit (0, 5, index)];
    }

    inline bool isLight (juce::Colour c)              { return c.getPerceivedBrightness() > 0.55f; }
    inline juce::Colour textOn (juce::Colour panel)   { return isLight (panel) ? ink.withAlpha (0.86f) : cream.withAlpha (0.88f); }
    inline juce::Colour subtleOn (juce::Colour panel) { return isLight (panel) ? ink.withAlpha (0.5f) : cream.withAlpha (0.45f); }

    // patch-cable colour derived from a module's panel
    inline juce::Colour cableColour (int index)
    {
        static const juce::Colour c[6] = { juce::Colour (0xff8d949a), juce::Colour (0xffd9cbb4), juce::Colour (0xff4f9aa1),
                                           juce::Colour (0xff6fae9c), juce::Colour (0xff6a87b5), juce::Colour (0xffa9b0b5) };
        return c[juce::jlimit (0, 5, index)];
    }

    // ---- typography ----------------------------------------------------------
    // Small text is enlarged slightly when the editor is zoomed below 100 % so
    // engraved labels stay legible at 50 %. The editor sets this at the start of
    // every paint pass (children are painted straight after their parent).
    inline float& textBoost() { static float boost = 1.0f; return boost; }

    inline juce::Font font (float height, bool bold = false, float kerning = 0.0f)
    {
        if (height <= 12.0f) height *= textBoost();
        auto options = juce::FontOptions (height).withStyle (bold ? "Bold" : "Regular").withKerningFactor (kerning);
       #if JUCE_MAC
        options = options.withName ("Helvetica Neue");
       #elif JUCE_WINDOWS
        options = options.withName ("Segoe UI");
       #endif
        return juce::Font (options);
    }
    inline juce::Font labelFont()   { return font (9.0f, true, 0.12f); }
    inline juce::Font valueFont()   { return font (10.0f, false, 0.02f); }

    // Engraved text: a 1 px highlight (dark panels) or shadow (light panels) under the glyphs.
    inline void drawEngraved (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r,
                              juce::Justification j, juce::Colour colour, bool lightPanel)
    {
        g.setColour (lightPanel ? juce::Colours::white.withAlpha (0.35f) : juce::Colours::black.withAlpha (0.55f));
        g.drawText (text, r.translated (0.0f, lightPanel ? 0.7f : 0.8f), j, false);
        g.setColour (colour);
        g.drawText (text, r, j, false);
    }

    // Recessed window (displays, preset window, motion display).
    inline void drawRecess (juce::Graphics& g, juce::Rectangle<float> r, float corner = 4.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawRoundedRectangle (r.translated (0.0f, 0.8f), corner, 1.0f);
        g.setColour (recess);
        g.fillRoundedRectangle (r, corner);
        juce::ColourGradient shade (juce::Colours::black.withAlpha (0.55f), r.getX(), r.getY(),
                                    juce::Colours::transparentBlack, r.getX(), r.getY() + 10.0f, false);
        g.setGradientFill (shade);
        g.fillRoundedRectangle (r, corner);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r, corner, 1.0f);
    }

    // Mounting screw (Eurorack M3 with Phillips head).
    inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (c.x - r - 0.5f, c.y - r + 0.8f, r * 2.0f + 1.0f, r * 2.0f + 1.0f);
        juce::ColourGradient body (juce::Colour (0xffb9bcc0), c.x - r, c.y - r, juce::Colour (0xff4b4e52), c.x + r, c.y + r, false);
        g.setGradientFill (body);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        const float s = r * 0.55f;
        g.drawLine (c.x - s, c.y - s * 0.2f, c.x + s, c.y + s * 0.2f, 1.1f);
        g.drawLine (c.x - s * 0.2f, c.y + s, c.x + s * 0.2f, c.y - s, 1.1f);
        g.setColour (juce::Colours::white.withAlpha (0.25f));
        g.drawEllipse (c.x - r + 0.5f, c.y - r + 0.5f, r * 2.0f - 1.0f, r * 2.0f - 1.0f, 0.6f);
    }

    // Fine brushed-metal grain (deterministic).
    inline void drawBrushed (juce::Graphics& g, juce::Rectangle<float> r, float intensity, int seed)
    {
        juce::Random rng (seed);
        for (float y = r.getY(); y < r.getBottom(); y += 1.0f)
        {
            const float a = rng.nextFloat() * intensity;
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (a));
            g.fillRect (r.getX(), y, r.getWidth(), 0.6f);
        }
    }
}
