#include "ToggleSwitch.h"
#include "../Theme.h"

namespace chroma
{
ToggleSwitch::ToggleSwitch (const juce::String& name) : juce::Button (name)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ToggleSwitch::attach (juce::AudioProcessorValueTreeState& state, const juce::String& paramId)
{
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, paramId, *this);
    if (auto* p = state.getParameter (paramId))
        setTooltip (p->getName (64));
}

void ToggleSwitch::paintButton (juce::Graphics& g, bool highlighted, bool down)
{
    using namespace juce;
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float unit = jmin (horizontal ? b.getHeight() : b.getWidth(), horizontal ? b.getWidth() * 0.6f : b.getHeight() * 0.6f);
    const float nutR = unit * 0.36f;

    // hex nut
    Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = MathConstants<float>::pi / 6.0f + (float) i * MathConstants<float>::pi / 3.0f;
        const Point<float> p (c.x + std::cos (a) * nutR, c.y + std::sin (a) * nutR);
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillPath (hex, AffineTransform::translation (0.0f, 1.5f));
    ColourGradient nut (Colour (0xffc7cacd), c.x - nutR, c.y - nutR, Colour (0xff55585c), c.x + nutR, c.y + nutR, false);
    g.setGradientFill (nut);
    g.fillPath (hex);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.strokePath (hex, PathStrokeType (0.6f));

    const float boreR = nutR * 0.52f;
    g.setColour (Colour (0xff141516));
    g.fillEllipse (c.x - boreR, c.y - boreR, boreR * 2.0f, boreR * 2.0f);

    // bat handle
    const bool on = getToggleState();
    const float len = unit * 0.72f;
    const Point<float> dir = horizontal ? Point<float> (on ? 1.0f : -1.0f, 0.0f) : Point<float> (0.0f, on ? -1.0f : 1.0f);
    const Point<float> perp (-dir.y, dir.x);
    const auto tip = c + dir * len;
    const float wBase = unit * 0.15f, wTip = unit * 0.11f;

    Path bat;
    bat.startNewSubPath (c + perp * wBase);
    bat.lineTo (tip + perp * wTip);
    bat.lineTo (tip - perp * wTip);
    bat.lineTo (c - perp * wBase);
    bat.closeSubPath();

    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillPath (bat, AffineTransform::translation (1.2f, 2.0f));

    ColourGradient chrome (Colour (0xff8d9196), (c + perp * wBase).x, (c + perp * wBase).y,
                           Colour (0xff8d9196), (c - perp * wBase).x, (c - perp * wBase).y, false);
    chrome.addColour (0.35, Colour (0xfff2f3f4));
    chrome.addColour (0.6,  Colour (0xffb7bbbf));
    g.setGradientFill (chrome);
    g.fillPath (bat);

    const float ballR = wTip * 1.35f;
    ColourGradient ball (Colour (0xfff7f8f9), tip.x - ballR * 0.5f, tip.y - ballR * 0.6f, Colour (0xff6e7276), tip.x + ballR, tip.y + ballR, true);
    g.setGradientFill (ball);
    g.fillEllipse (tip.x - ballR, tip.y - ballR, ballR * 2.0f, ballR * 2.0f);

    if (highlighted || down)
    {
        g.setColour (theme::creamGlow.withAlpha (down ? 0.18f : 0.08f));
        g.fillEllipse (b.withSizeKeepingCentre (unit * 1.2f, unit * 1.2f));
    }
}
}
