#include "TopBar.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;

TopBar::TopBar (UiContext& c) : ctx (c)
{
    for (auto* b : { &prev, &next, &save, &browse, &compact, &expanded })
        addAndMakeVisible (b);

    prev.onClick    = [this] (const MouseEvent&) { ctx.processor.getPresets().step (-1); };
    next.onClick    = [this] (const MouseEvent&) { ctx.processor.getPresets().step (1); };
    browse.onClick  = [this] (const MouseEvent&) { if (onBrowse) onBrowse(); };
    save.onClick    = [this] (const MouseEvent&)
    {
        if (! ctx.processor.getPresets().saveCurrent() && onBrowse) onBrowse();   // factory preset → browser for "Save As"
    };
    compact.onClick  = [this] (const MouseEvent&) { if (onViewMode) onViewMode (false); };
    expanded.onClick = [this] (const MouseEvent&) { if (onViewMode) onViewMode (true); };

    prev.setTooltip ("Previous preset");
    next.setTooltip ("Next preset");
    save.setTooltip ("Save (overwrites the current user preset)");
    browse.setTooltip ("Open the preset browser");

    zoom.setOptions ({ "50%", "75%", "100%", "125%", "150%" }, 2);
    zoom.onChange = [this] (int i) { if (onZoom) onZoom (zoomSteps[i]); };
    zoom.setTooltip ("Interface size");
    addAndMakeVisible (zoom);

    ctx.processor.getPresets().addChangeListener (this);
}

TopBar::~TopBar() { ctx.processor.getPresets().removeChangeListener (this); }

void TopBar::setExpanded (bool e)
{
    compact.setLit (! e);
    expanded.setLit (e);
}

void TopBar::setZoom (float scale)
{
    int best = 2;
    for (int i = 0; i < 5; ++i)
        if (std::abs (zoomSteps[i] - scale) < std::abs (zoomSteps[best] - scale)) best = i;
    zoom.setSelectedIndex (best, false);
}

void TopBar::changeListenerCallback (ChangeBroadcaster*) { repaint(); }

Rectangle<float> TopBar::presetWindow() const
{
    return Rectangle<float> (420.0f, 40.0f).withCentre ({ (float) getWidth() * 0.5f, (float) getHeight() * 0.5f + 2.0f });
}

void TopBar::resized()
{
    const auto w = presetWindow();
    prev.setBounds (Rectangle<float> (30.0f, 26.0f).withCentre ({ w.getX() - 22.0f, w.getCentreY() }).toNearestInt());
    next.setBounds (Rectangle<float> (30.0f, 26.0f).withCentre ({ w.getRight() + 22.0f, w.getCentreY() }).toNearestInt());
    save.setBounds (Rectangle<float> (64.0f, 26.0f).withCentre ({ w.getRight() + 82.0f, w.getCentreY() }).toNearestInt());
    browse.setBounds (Rectangle<float> (74.0f, 26.0f).withCentre ({ w.getRight() + 156.0f, w.getCentreY() }).toNearestInt());

    auto r = getLocalBounds().reduced (24, 0);
    zoom.setBounds (r.removeFromRight (64).withSizeKeepingCentre (64, 22));
    r.removeFromRight (12);
    expanded.setBounds (r.removeFromRight (86).withSizeKeepingCentre (86, 26));
    compact.setBounds (r.removeFromRight (86).withSizeKeepingCentre (86, 26));
}

void TopBar::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    // top plate
    ColourGradient plate (Colour (0xff1c1e21), 0.0f, 0.0f, Colour (0xff111214), 0.0f, b.getBottom(), false);
    g.setGradientFill (plate);
    g.fillRect (b);
    theme::drawBrushed (g, b, 0.02f, 3);
    g.setColour (Colours::black);
    g.fillRect (b.removeFromBottom (1.0f));

    // logo
    g.setFont (theme::font (26.0f, true, 0.32f));
    theme::drawEngraved (g, "CHROMA RACK", { 26.0f, 14.0f, 360.0f, 30.0f }, Justification::left, theme::cream, false);
    g.setFont (theme::font (8.0f, true, 0.42f));
    theme::drawEngraved (g, "EXPERIMENTAL MODULAR EFFECTS LABORATORY", { 27.0f, 44.0f, 360.0f, 12.0f },
                         Justification::left, theme::cream.withAlpha (0.4f), false);

    // preset window
    const auto w = presetWindow();
    theme::drawRecess (g, w, 4.0f);
    auto& presets = ctx.processor.getPresets();
    const int cur = presets.getCurrentIndex();
    const bool fav = presets.isFavourite (cur);

    g.setFont (theme::font (8.0f, true, 0.3f));
    g.setColour (theme::cream.withAlpha (0.4f));
    g.drawText (presets.getCurrentCategory().toUpperCase(), w.reduced (12.0f, 0.0f).withTrimmedBottom (20.0f).translated (0.0f, 3.0f),
                Justification::centred, false);
    g.setFont (theme::font (14.0f, false, 0.06f));
    g.setColour (theme::creamGlow);
    g.drawText (presets.getCurrentName(), w.reduced (30.0f, 0.0f).withTrimmedTop (13.0f), Justification::centred, true);

    // favourite star
    Path star;
    star.addStar ({ w.getRight() - 16.0f, w.getCentreY() }, 5, 2.6f, 6.0f);
    g.setColour (fav ? theme::creamGlow : theme::cream.withAlpha (0.2f));
    if (fav) g.fillPath (star); else g.strokePath (star, PathStrokeType (0.8f));
}

void TopBar::mouseUp (const MouseEvent& e)
{
    const auto w = presetWindow();
    if (! w.contains (e.position)) return;
    auto& presets = ctx.processor.getPresets();
    if (e.position.x > w.getRight() - 30.0f) presets.toggleFavourite (presets.getCurrentIndex());
    else if (onBrowse) onBrowse();
}
}
