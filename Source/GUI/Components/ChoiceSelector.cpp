#include "ChoiceSelector.h"
#include "../Theme.h"

namespace chroma
{
void ChoiceSelector::attach (juce::RangedAudioParameter& p)
{
    param = &p;
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (&p))
        options = choice->choices;
    attachment = std::make_unique<juce::ParameterAttachment> (p, [this] (float v)
    {
        selected = juce::roundToInt (v);
        repaint();
    });
    attachment->sendInitialUpdate();
    setTooltip (p.getName (64));
}

void ChoiceSelector::setOptions (const juce::StringArray& o, int s)
{
    options = o;
    selected = juce::jlimit (0, juce::jmax (0, options.size() - 1), s);
    repaint();
}

void ChoiceSelector::setSelectedIndex (int index, bool notify)
{
    selected = juce::jlimit (0, juce::jmax (0, options.size() - 1), index);
    repaint();
    if (notify && onChange) onChange (selected);
}

void ChoiceSelector::choose (int index)
{
    index = juce::jlimit (0, juce::jmax (0, options.size() - 1), index);
    if (attachment != nullptr) attachment->setValueAsCompleteGesture ((float) index);
    else                       selected = index;
    repaint();
    if (onChange) onChange (index);
}

void ChoiceSelector::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    theme::drawRecess (g, r, 3.0f);
    g.setFont (theme::font (fontHeight, false, 0.04f));
    g.setColour (selected == 0 && options[0] == "None" ? theme::cream.withAlpha (0.35f) : theme::creamGlow.withAlpha (0.9f));
    g.drawText (options[selected], r.reduced (6.0f, 0.0f), justification, true);

    // tiny caret
    const float cx = r.getRight() - 6.0f, cy = r.getCentreY();
    juce::Path tri;
    tri.addTriangle (cx - 2.5f, cy - 1.2f, cx + 2.5f, cy - 1.2f, cx, cy + 1.8f);
    g.setColour (theme::cream.withAlpha (0.3f));
    g.fillPath (tri);
}

void ChoiceSelector::mouseDown (const juce::MouseEvent&)
{
    juce::PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    for (int i = 0; i < options.size(); ++i)
        m.addItem (i + 1, options[i], true, i == selected);

    juce::Component::SafePointer<ChoiceSelector> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                     [safe] (int result) { if (safe != nullptr && result > 0) safe->choose (result - 1); });
}

void ChoiceSelector::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) < 0.01f) return;
    choose (selected + (w.deltaY < 0 ? 1 : -1));
}
}
