#include "ChromaLookAndFeel.h"
#include "Theme.h"

namespace chroma
{
using namespace juce;

ChromaLookAndFeel::ChromaLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId,            Colour (0xff17181a));
    setColour (PopupMenu::textColourId,                  theme::cream.withAlpha (0.85f));
    setColour (PopupMenu::highlightedBackgroundColourId, theme::cream.withAlpha (0.12f));
    setColour (PopupMenu::highlightedTextColourId,       theme::creamGlow);
    setColour (PopupMenu::headerTextColourId,            theme::cream.withAlpha (0.45f));

    setColour (TooltipWindow::backgroundColourId, Colour (0xff17181a));
    setColour (TooltipWindow::textColourId,       theme::cream);
    setColour (TooltipWindow::outlineColourId,    theme::cream.withAlpha (0.15f));

    setColour (BubbleComponent::backgroundColourId, Colour (0xff17181a));
    setColour (BubbleComponent::outlineColourId,    theme::cream.withAlpha (0.2f));
    setColour (Slider::textBoxTextColourId,         theme::cream);

    setColour (TextEditor::backgroundColourId,      theme::recess);
    setColour (TextEditor::textColourId,            theme::cream);
    setColour (TextEditor::highlightColourId,       theme::cream.withAlpha (0.2f));
    setColour (TextEditor::outlineColourId,         Colours::black);
    setColour (TextEditor::focusedOutlineColourId,  theme::cream.withAlpha (0.35f));
    setColour (CaretComponent::caretColourId,       theme::creamGlow);

    setColour (ListBox::backgroundColourId,         Colours::transparentBlack);
    setColour (TextButton::buttonColourId,          Colour (0xff222427));
    setColour (TextButton::buttonOnColourId,        theme::cream);
    setColour (TextButton::textColourOffId,         theme::cream.withAlpha (0.85f));
    setColour (TextButton::textColourOnId,          theme::ink);

    setColour (AlertWindow::backgroundColourId,     Colour (0xff16171a));
    setColour (AlertWindow::textColourId,           theme::cream);
    setColour (AlertWindow::outlineColourId,        theme::cream.withAlpha (0.15f));
    setColour (ComboBox::backgroundColourId,        theme::recess);
    setColour (ComboBox::textColourId,              theme::cream);
    setColour (ComboBox::outlineColourId,           Colours::black);
    setColour (ComboBox::arrowColourId,             theme::cream.withAlpha (0.6f));
    setColour (ScrollBar::thumbColourId,            theme::cream.withAlpha (0.25f));
}

// -----------------------------------------------------------------------------
//  Knobs
// -----------------------------------------------------------------------------
static Point<float> polar (Point<float> c, float r, float angle)
{
    return { c.x + std::sin (angle) * r, c.y - std::cos (angle) * r };
}

void ChromaLookAndFeel::drawKnob (Graphics& g, Rectangle<float> bounds, float proportion,
                                  float startAngle, float endAngle, KnobStyle style,
                                  Colour tickColour, float modOffset, bool highlighted)
{
    const float size = jmin (bounds.getWidth(), bounds.getHeight());
    const auto  c    = bounds.getCentre();
    const float r    = size * 0.5f - 6.0f;
    if (r < 4.0f) return;
    const float angle = startAngle + proportion * (endAngle - startAngle);

    // ---- engraved scale ------------------------------------------------------
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const bool major = (i == 0 || i == 5 || i == 10);
        g.setColour (tickColour.withMultipliedAlpha (major ? 0.75f : 0.4f));
        g.drawLine ({ polar (c, r + 2.5f, a), polar (c, r + (major ? 5.5f : 4.2f), a) }, major ? 1.1f : 0.8f);
    }

    // ---- live modulation arc -----------------------------------------------
    if (std::abs (modOffset) > 0.002f)
    {
        const float to = jlimit (0.0f, 1.0f, proportion + modOffset);
        Path arc;
        arc.addCentredArc (c.x, c.y, r + 3.6f, r + 3.6f, 0.0f, angle, startAngle + to * (endAngle - startAngle), true);
        g.setColour (theme::creamGlow.withAlpha (0.9f));
        g.strokePath (arc, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // ---- soft contact shadow ------------------------------------------------
    for (int i = 0; i < 4; ++i)
    {
        const float rr = r + 0.8f + (float) i * 1.1f;
        g.setColour (Colours::black.withAlpha (0.16f - (float) i * 0.03f));
        g.fillEllipse (c.x - rr, c.y - rr + 1.6f + (float) i * 0.5f, rr * 2.0f, rr * 2.0f);
    }

    const float capR = r * (style == KnobStyle::Black ? 0.78f : 0.84f);
    Colour pointerColour;

    switch (style)
    {
        case KnobStyle::Black:
        {
            ColourGradient skirt (Colour (0xff2e3033), c.x, c.y - r, Colour (0xff08090a), c.x, c.y + r, false);
            g.setGradientFill (skirt);
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

            // machined knurl that turns with the knob
            const int teeth = jmax (24, (int) (r * 2.4f));
            for (int k = 0; k < teeth; ++k)
            {
                const float a = angle + (float) k / (float) teeth * MathConstants<float>::twoPi;
                const float lit = 0.5f + 0.5f * std::cos (a + 0.8f);          // light from upper-left
                g.setColour (Colours::white.withAlpha (0.03f + 0.07f * lit));
                g.drawLine ({ polar (c, capR + 0.8f, a), polar (c, r - 0.6f, a) }, 0.8f);
            }

            ColourGradient cap (Colour (0xff3b3d41), c.x - capR * 0.5f, c.y - capR * 0.7f,
                                Colour (0xff111214), c.x + capR * 0.4f, c.y + capR, true);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);
            g.setColour (Colours::white.withAlpha (0.09f));
            g.drawEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, 0.8f);
            pointerColour = theme::cream;
            break;
        }

        case KnobStyle::Cream:
        {
            ColourGradient skirt (Colour (0xffe6ddca), c.x, c.y - r, Colour (0xff9c937f), c.x, c.y + r, false);
            g.setGradientFill (skirt);
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

            ColourGradient cap (Colour (0xfff8f2e5), c.x - capR * 0.6f, c.y - capR * 0.6f,
                                Colour (0xffd3c9b4), c.x + capR * 0.6f, c.y + capR * 0.7f, false);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);

            // fine satin texture
            Random rng (1234);
            for (int k = 0; k < (int) (capR * 3.0f); ++k)
            {
                const auto p = polar (c, rng.nextFloat() * capR * 0.95f, rng.nextFloat() * MathConstants<float>::twoPi);
                g.setColour (Colours::black.withAlpha (0.035f));
                g.fillEllipse (p.x, p.y, 0.8f, 0.8f);
            }

            Path rim;
            rim.addCentredArc (c.x, c.y, capR - 0.6f, capR - 0.6f, 0.0f, -2.2f, 0.6f, true);
            g.setColour (Colours::white.withAlpha (0.55f));
            g.strokePath (rim, PathStrokeType (0.9f));
            g.setColour (theme::creamGlow.withAlpha (highlighted ? 0.10f : 0.05f));
            g.drawEllipse (c.x - r - 1.0f, c.y - r - 1.0f, r * 2.0f + 2.0f, r * 2.0f + 2.0f, 1.5f);
            pointerColour = theme::ink;
            break;
        }

        case KnobStyle::Metal:
        {
            ColourGradient skirt (Colour (0xff6f7276), c.x, c.y - r, Colour (0xff25272a), c.x, c.y + r, false);
            g.setGradientFill (skirt);
            g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

            ColourGradient cap (Colour (0xffd9dbdd), c.x, c.y - capR, Colour (0xff8a8e92), c.x, c.y + capR, false);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f);

            // spun-aluminium rings
            for (float rr = 1.0f; rr < capR; rr += 0.9f)
            {
                g.setColour (((int) (rr * 1.7f) % 2 == 0 ? Colours::white : Colours::black).withAlpha (0.04f));
                g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 0.5f);
            }
            // anisotropic highlight wedges
            for (const float a : { -0.75f, 2.39f })
            {
                Path wedge;
                wedge.addPieSegment (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, a - 0.32f, a + 0.32f, 0.0f);
                g.setColour (Colours::white.withAlpha (0.22f));
                g.fillPath (wedge);
            }
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawEllipse (c.x - capR, c.y - capR, capR * 2.0f, capR * 2.0f, 0.7f);
            pointerColour = Colour (0xff1b1c1e);
            break;
        }
    }

    // ---- pointer ---------------------------------------------------------------
    const float pw = jmax (1.4f, r * 0.075f);
    g.setColour (pointerColour);
    g.drawLine ({ polar (c, capR * 0.28f, angle), polar (c, capR * 0.92f, angle) }, pw);
}

void ChromaLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, Slider& s)
{
    const auto& props = s.getProperties();
    const auto style  = (KnobStyle) (int) props.getWithDefault ("knobStyle", 0);
    const auto tick   = Colour::fromString (props.getWithDefault ("tickColour", theme::cream.toString()).toString());
    const auto mod    = (float) (double) props.getWithDefault ("modOffset", 0.0);
    drawKnob (g, Rectangle<int> (x, y, w, h).toFloat(), pos, startAngle, endAngle, style, tick, mod,
              s.isMouseOverOrDragging());
}

// -----------------------------------------------------------------------------
//  Linear sliders: "bipolar" amount bars and the scene "fader"
// -----------------------------------------------------------------------------
void ChromaLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                                          Slider::SliderStyle style, Slider& s)
{
    const auto kind = s.getProperties().getWithDefault ("chromaStyle", "").toString();
    const auto r = Rectangle<int> (x, y, w, h).toFloat();

    if (kind == "bipolar")
    {
        auto track = r.withSizeKeepingCentre (r.getWidth(), 8.0f);
        theme::drawRecess (g, track, 2.0f);
        const float mid = track.getCentreX();
        const float v = jlimit (track.getX(), track.getRight(), pos);
        auto fill = Rectangle<float>::leftTopRightBottom (jmin (mid, v), track.getY() + 2.0f, jmax (mid, v), track.getBottom() - 2.0f);
        g.setColour ((v >= mid ? theme::cream : theme::seaPine).withAlpha (0.85f));
        g.fillRect (fill);
        g.setColour (theme::cream.withAlpha (0.25f));
        g.fillRect (mid - 0.5f, track.getY() + 1.0f, 1.0f, track.getHeight() - 2.0f);
        g.setColour (theme::creamGlow);
        g.fillRect (v - 1.0f, track.getY() - 1.0f, 2.0f, track.getHeight() + 2.0f);
        return;
    }

    if (kind == "fader")
    {
        auto track = r.withSizeKeepingCentre (r.getWidth() - 12.0f, 4.0f);
        theme::drawRecess (g, track, 2.0f);
        // engraved scale
        for (int i = 0; i <= 10; ++i)
        {
            const float tx = track.getX() + track.getWidth() * (float) i / 10.0f;
            g.setColour (theme::cream.withAlpha (i % 5 == 0 ? 0.45f : 0.2f));
            g.fillRect (tx - 0.5f, track.getBottom() + 4.0f, 1.0f, i % 5 == 0 ? 5.0f : 3.0f);
        }
        auto cap = Rectangle<float> (0, 0, 14.0f, jmin (24.0f, r.getHeight() - 2.0f)).withCentre ({ pos, r.getCentreY() });
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (cap.translated (0.0f, 1.5f), 2.5f);
        ColourGradient grad (Colour (0xfff4eddf), cap.getX(), cap.getY(), Colour (0xffc9bfaa), cap.getX(), cap.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (cap, 2.5f);
        g.setColour (theme::ink.withAlpha (0.8f));
        g.fillRect (cap.getCentreX() - 0.6f, cap.getY() + 3.0f, 1.2f, cap.getHeight() - 6.0f);
        return;
    }

    LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, minPos, maxPos, style, s);
}

// -----------------------------------------------------------------------------
//  Tooltips / menus / text
// -----------------------------------------------------------------------------
Rectangle<int> ChromaLookAndFeel::getTooltipBounds (const String& text, Point<int> screenPos, Rectangle<int> parentArea)
{
    const auto f = theme::font (11.0f);
    const int w = (int) GlyphArrangement::getStringWidth (f, text) + 18;
    const int h = 24;
    return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 16,
                           screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 8) : screenPos.y + 18,
                           w, h).constrainedWithin (parentArea);
}

void ChromaLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
{
    const auto r = Rectangle<int> (width, height).toFloat();
    g.setColour (findColour (TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (findColour (TooltipWindow::outlineColourId));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (findColour (TooltipWindow::textColourId));
    g.setFont (theme::font (11.0f));
    g.drawText (text, r.reduced (8.0f, 0.0f), Justification::centredLeft, true);
}

Font ChromaLookAndFeel::getPopupMenuFont()              { return theme::font (12.0f); }
Font ChromaLookAndFeel::getTextButtonFont (TextButton&, int) { return theme::font (11.0f, true, 0.08f); }
Font ChromaLookAndFeel::getAlertWindowTitleFont()       { return theme::font (15.0f, true, 0.1f); }
Font ChromaLookAndFeel::getAlertWindowMessageFont()     { return theme::font (12.0f); }

void ChromaLookAndFeel::drawPopupMenuBackground (Graphics& g, int width, int height)
{
    g.fillAll (findColour (PopupMenu::backgroundColourId));
    g.setColour (theme::cream.withAlpha (0.12f));
    g.drawRect (0, 0, width, height, 1);
}

void ChromaLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour& colour, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto c = b.getToggleState() ? theme::cream : colour;
    if (highlighted) c = c.brighter (0.08f);
    if (down)        c = c.darker (0.15f);
    g.setColour (c);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
}

void ChromaLookAndFeel::fillTextEditorBackground (Graphics& g, int width, int height, TextEditor&)
{
    theme::drawRecess (g, Rectangle<int> (width, height).toFloat(), 3.0f);
}

void ChromaLookAndFeel::drawTextEditorOutline (Graphics& g, int width, int height, TextEditor& te)
{
    if (te.hasKeyboardFocus (true))
    {
        g.setColour (findColour (TextEditor::focusedOutlineColourId));
        g.drawRoundedRectangle (Rectangle<int> (width, height).toFloat().reduced (0.5f), 3.0f, 1.0f);
    }
}

void ChromaLookAndFeel::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int width, int height, bool isVertical,
                                       int thumbStart, int thumbSize, bool isMouseOver, bool)
{
    auto thumb = isVertical ? Rectangle<int> (x, thumbStart, width, thumbSize) : Rectangle<int> (thumbStart, y, thumbSize, height);
    g.setColour (theme::cream.withAlpha (isMouseOver ? 0.35f : 0.18f));
    g.fillRoundedRectangle (thumb.toFloat().reduced (2.0f), 2.0f);
}
}
