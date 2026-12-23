#include "IlluminatedButton.h"
#include "../Theme.h"

namespace chroma
{
IlluminatedButton::IlluminatedButton (const juce::String& t, bool inside) : text (t), textInside (inside)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

IlluminatedButton::~IlluminatedButton() = default;

void IlluminatedButton::attach (juce::RangedAudioParameter& p, Mode m)
{
    mode = m;
    attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v) { setLit (v > 0.5f); });
    attachment->sendInitialUpdate();
    setTooltip (p.getName (64) + (m == Mode::TapOrHold ? "  -  tap: latch  /  hold: momentary" : ""));
}

void IlluminatedButton::setParam (bool on)
{
    if (attachment != nullptr) attachment->setValueAsCompleteGesture (on ? 1.0f : 0.0f);
    else setLit (on);
}

void IlluminatedButton::mouseDown (const juce::MouseEvent& e)
{
    pressed = true;
    pressTime = juce::Time::getMillisecondCounter();

    // after the hold threshold the cap switches to its brighter "momentary" look
    juce::Timer::callAfterDelay (370, [safe = juce::Component::SafePointer<IlluminatedButton> (this)]
    {
        if (safe != nullptr && safe->pressed) safe->repaint();
    });
    stateBeforePress = lit;

    if (attachment != nullptr)
    {
        if (mode == Mode::Momentary) setParam (true);
        else                         setParam (! lit);        // latch immediately for tight timing
    }
    else if (onClick) onClick (e);
    repaint();
}

void IlluminatedButton::mouseUp (const juce::MouseEvent&)
{
    pressed = false;
    if (attachment != nullptr)
    {
        const bool held = juce::Time::getMillisecondCounter() - pressTime > 350;
        if (mode == Mode::Momentary)                setParam (false);
        else if (mode == Mode::TapOrHold && held)   setParam (stateBeforePress);
    }
    momentary = false;
    repaint();
}

void IlluminatedButton::paint (juce::Graphics& g)
{
    using namespace juce;
    auto b = getLocalBounds().toFloat();
    Rectangle<float> labelArea;
    if (! textInside)
    {
        labelArea = b.removeFromBottom (13.0f);
        b.removeFromBottom (3.0f);
    }

    auto housing = b.reduced (3.0f);
    if (! textInside && housing.getWidth() > 46.0f)            // panel buttons keep a fixed cap size
        housing = housing.withSizeKeepingCentre (46.0f, housing.getHeight());
    const float corner = jmin (4.0f, housing.getHeight() * 0.3f);
    const bool held = pressed && attachment != nullptr
                      && (mode == Mode::Momentary || juce::Time::getMillisecondCounter() - pressTime > 350);

    // light spill onto the panel
    if (lit)
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (accent.withAlpha ((held ? 0.07f : 0.045f) * (float) (4 - i)));
            g.fillRoundedRectangle (housing.expanded ((float) i * 1.8f), corner + (float) i * 1.8f);
        }

    // recessed housing
    g.setColour (Colours::white.withAlpha (0.06f));
    g.fillRoundedRectangle (housing.translated (0.0f, 0.8f), corner);
    g.setColour (Colour (0xff09090a));
    g.fillRoundedRectangle (housing, corner);

    // cap
    auto cap = housing.reduced (2.0f).translated (0.0f, pressed ? 0.6f : 0.0f);
    const Colour top    = lit ? Colour (0xfffff6e2) : Colour (0xffd6cdb9);
    const Colour bottom = lit ? Colour (0xfff0deb7) : Colour (0xffb3aa96);
    ColourGradient grad (pressed ? top.darker (0.06f) : top, cap.getX(), cap.getY(),
                         pressed ? bottom.darker (0.06f) : bottom, cap.getX(), cap.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (cap, corner - 1.0f);

    if (lit)
    {
        ColourGradient bloom (Colours::white.withAlpha (held ? 0.75f : 0.5f), cap.getCentreX(), cap.getCentreY(),
                              Colours::transparentWhite, cap.getCentreX(), cap.getY() - cap.getHeight() * 0.2f, true);
        g.setGradientFill (bloom);
        g.fillRoundedRectangle (cap, corner - 1.0f);
        g.setColour (accent.withAlpha (0.6f));
        g.drawRoundedRectangle (cap.reduced (0.4f), corner - 1.0f, 0.8f);
    }
    else
    {
        g.setColour (Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (cap.reduced (0.4f), corner - 1.0f, 0.8f);
    }

    g.setColour (Colours::white.withAlpha (lit ? 0.6f : 0.35f));
    g.drawHorizontalLine ((int) cap.getY() + 1, cap.getX() + corner, cap.getRight() - corner);

    if (textInside && text.isNotEmpty())
    {
        g.setFont (theme::font (jmin (10.0f, cap.getHeight() * 0.55f), true, 0.1f));
        g.setColour (theme::ink.withAlpha (lit ? 0.85f : 0.6f));
        g.drawText (text, cap, Justification::centred, false);
    }

    if (mark.isNotEmpty())
    {
        g.setFont (theme::font (8.0f, true, 0.1f));
        g.setColour (theme::creamGlow.withAlpha (0.8f));
        g.drawText (mark, Rectangle<float> (b.getX(), b.getY() - 1.0f, b.getWidth(), 9.0f), Justification::centredTop, false);
    }

    if (! textInside && text.isNotEmpty())
    {
        const bool lightPanel = findColour (Label::textColourId).getPerceivedBrightness() < 0.5f;
        g.setFont (theme::labelFont());
        theme::drawEngraved (g, text, labelArea, Justification::centred,
                             lightPanel ? theme::ink.withAlpha (0.8f) : theme::cream.withAlpha (0.85f), lightPanel);
    }
}
}
