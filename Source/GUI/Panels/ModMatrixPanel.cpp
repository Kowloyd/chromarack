#include "ModMatrixPanel.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;

ModMatrixPanel::ModMatrixPanel (UiContext& c) : ctx (c)
{
    for (int i = 0; i < ids::numModSlots; ++i)
    {
        auto* row = rows.add (new Row());
        row->source.attach (ctx.param (ids::modSource (i)));
        row->dest.attach (ctx.param (ids::modDest (i)));
        row->source.setJustification (Justification::centredLeft);
        row->dest.setJustification (Justification::centredLeft);

        row->amount.setSliderStyle (Slider::LinearHorizontal);
        row->amount.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        row->amount.getProperties().set ("chromaStyle", "bipolar");
        row->amount.setPopupDisplayEnabled (true, true, this);
        row->amount.setVelocityModeParameters (0.4, 1, 0.0, true, ModifierKeys::shiftModifier);
        row->amountAttachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (ctx.state, ids::modAmount (i), row->amount);
        row->amount.setDoubleClickReturnValue (true, 0.0);
        row->amount.setTooltip ("Modulation depth  -  double-click: zero");
        row->activity.setLedColour (theme::seaPine.brighter (0.3f));
        row->enable.setHorizontal (true);
        row->enable.attach (ctx.state, ids::modEnabled (i));
        addAndMakeVisible (row->enable);

        addAndMakeVisible (row->source);
        addAndMakeVisible (row->dest);
        addAndMakeVisible (row->amount);
        addAndMakeVisible (row->activity);
    }
}

ModMatrixPanel::~ModMatrixPanel() = default;

void ModMatrixPanel::refresh()
{
    const auto& mod = ctx.processor.getModulation();
    for (int i = 0; i < rows.size(); ++i)
    {
        const int src = rows[i]->source.getSelectedIndex();
        const bool on = rows[i]->enable.getToggleState();
        const bool active = on && src > 0 && rows[i]->dest.getSelectedIndex() > 0;
        const float alpha = on ? 1.0f : 0.4f;
        for (juce::Component* comp : { (juce::Component*) &rows[i]->source, (juce::Component*) &rows[i]->dest, (juce::Component*) &rows[i]->amount })
            if (std::abs (comp->getAlpha() - alpha) > 0.01f) comp->setAlpha (alpha);
        rows[i]->activity.setLevel (active ? std::abs (mod.getSourceValue (src)) * (float) std::abs (rows[i]->amount.getValue()) * 1.5f + 0.15f : 0.0f);
    }
}

void ModMatrixPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    r.removeFromTop (22);
    r.removeFromTop (14);    // column captions
    const int rowH = juce::jmin (26, r.getHeight() / juce::jmax (1, rows.size()));

    for (int i = 0; i < rows.size(); ++i)
    {
        auto line = r.removeFromTop (rowH).reduced (0, 3);
        line.removeFromLeft (16);
        rows[i]->enable.setBounds (line.removeFromLeft (28).withSizeKeepingCentre (28, 20));
        line.removeFromLeft (2);
        rows[i]->activity.setBounds (line.removeFromLeft (12).withSizeKeepingCentre (12, 12));
        line.removeFromLeft (4);
        rows[i]->source.setBounds (line.removeFromLeft (96));
        line.removeFromLeft (14);
        rows[i]->dest.setBounds (line.removeFromLeft (118));
        line.removeFromLeft (8);
        rows[i]->amount.setBounds (line);
    }
}

void ModMatrixPanel::paint (Graphics& g)
{
    g.setFont (theme::font (9.5f, true, 0.4f));
    theme::drawEngraved (g, "MODULATION MATRIX", { 12.0f, 8.0f, 220.0f, 14.0f }, Justification::left, theme::cream.withAlpha (0.7f), false);

    if (rows.isEmpty()) return;
    g.setFont (theme::font (7.5f, true, 0.3f));
    g.setColour (theme::cream.withAlpha (0.35f));
    const float capY = (float) rows[0]->source.getY() - 15.0f;
    g.drawText ("ON", Rectangle<float> ((float) rows[0]->enable.getX(), capY, (float) rows[0]->enable.getWidth(), 10.0f), Justification::centred, false);
    g.drawText ("SOURCE",      Rectangle<float> ((float) rows[0]->source.getX(), capY, 100.0f, 10.0f), Justification::left, false);
    g.drawText ("DESTINATION", Rectangle<float> ((float) rows[0]->dest.getX(),   capY, 120.0f, 10.0f), Justification::left, false);
    g.drawText ("DEPTH",       Rectangle<float> ((float) rows[0]->amount.getX(), capY, (float) rows[0]->amount.getWidth(), 10.0f), Justification::centred, false);

    for (int i = 0; i < rows.size(); ++i)
    {
        const auto src = rows[i]->source.getBounds().toFloat();
        const auto dst = rows[i]->dest.getBounds().toFloat();
        g.setFont (theme::font (8.5f, true));
        g.setColour (theme::cream.withAlpha (0.35f));
        g.drawText (String (i + 1), Rectangle<float> (12.0f, src.getY(), 16.0f, src.getHeight()), Justification::centredLeft, false);

        // signal-flow arrow
        const float ay = src.getCentreY(), ax0 = src.getRight() + 3.0f, ax1 = dst.getX() - 3.0f;
        g.setColour (theme::cream.withAlpha (0.3f));
        g.drawLine (ax0, ay, ax1 - 2.0f, ay, 0.8f);
        Path head;
        head.addTriangle (ax1, ay, ax1 - 4.0f, ay - 2.5f, ax1 - 4.0f, ay + 2.5f);
        g.fillPath (head);
    }
}
}
