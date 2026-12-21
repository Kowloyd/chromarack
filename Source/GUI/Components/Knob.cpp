#include "Knob.h"
#include "../Theme.h"

namespace chroma
{
Knob::Knob (UiContext& c, const juce::String& id, const juce::String& text, KnobStyle style)
    : ctx (c), paramId (id), label (text), parameter (c.param (id))
{
    dial.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    dial.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    dial.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
    dial.setMouseDragSensitivity (220);
    dial.setVelocityModeParameters (0.35, 1, 0.0, true, juce::ModifierKeys::shiftModifier);   // Shift = fine
    dial.setScrollWheelEnabled (true);
    dial.getProperties().set ("knobStyle", (int) style);
    dial.getProperties().set ("tickColour", labelColour.toString());
    dial.onPopup = [this] { showMenu(); };
    dial.onDragStart = [this] { dragging = true; repaint(); };
    dial.onDragEnd   = [this] { dragging = false; repaint(); };
    dial.onValueChange = [this] { if (hovering || dragging) repaint(); };
    dial.addMouseListener (this, false);
    addAndMakeVisible (dial);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (ctx.state, paramId, dial);
    dial.setDoubleClickReturnValue (true, parameter.convertFrom0to1 (parameter.getDefaultValue()));
    dial.setTooltip (parameter.getName (64) + "  -  double-click: reset  /  shift-drag: fine  /  right-click: MIDI learn");

    modTarget = modTargetForParam (paramId);
    setRepaintsOnMouseActivity (true);
}

Knob::~Knob() { dial.removeMouseListener (this); }

void Knob::setLabelColour (juce::Colour c)
{
    labelColour = c;
    dial.getProperties().set ("tickColour", c.toString());
    repaint();
}

void Knob::resized()
{
    auto r = getLocalBounds().toFloat();
    const float dialSize = juce::jmin (r.getWidth(), r.getHeight() - labelHeight);
    dial.setBounds (juce::Rectangle<float> (dialSize, dialSize).withCentre ({ r.getCentreX(), dialSize * 0.5f }).toNearestInt());
}

juce::String Knob::valueText() const
{
    const float v = (float) dial.getValue();
    if (formatter) return formatter (v);
    return parameter.getText (parameter.convertTo0to1 (v), 16);
}

bool Knob::isLearning() const
{
    return ctx.processor.getMidiLearn().learningParameter() == parameter.getParameterIndex();
}

void Knob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto textArea = r.removeFromBottom (labelHeight);
    const bool light = labelColour.getPerceivedBrightness() < 0.5f;   // dark text ⇒ light panel

    if (isLearning())
    {
        const bool blink = (juce::Time::getMillisecondCounter() / 300) % 2 == 0;
        g.setFont (theme::labelFont());
        g.setColour (blink ? theme::creamGlow : labelColour.withAlpha (0.5f));
        g.drawText ("LEARN", textArea, juce::Justification::centred, false);
        return;
    }

    if (hovering || dragging)
    {
        g.setFont (theme::valueFont());
        theme::drawEngraved (g, valueText(), textArea, juce::Justification::centred,
                             light ? labelColour : theme::creamGlow, light);
    }
    else
    {
        g.setFont (theme::labelFont());
        theme::drawEngraved (g, label, textArea, juce::Justification::centred, labelColour, light);
    }
}

void Knob::mouseEnter (const juce::MouseEvent&) { hovering = true;  repaint(); }
void Knob::mouseExit (const juce::MouseEvent&)
{
    hovering = isMouseOver (true);
    repaint();
}

void Knob::refresh()
{
    const float mod = modTarget == ModTarget::None ? 0.0f : ctx.processor.getModulation().getTargetOffsetUi ((int) modTarget);
    if (std::abs (mod - lastMod) > 0.002f)
    {
        lastMod = mod;
        dial.getProperties().set ("modOffset", (double) mod);
        dial.repaint();
    }
    const bool learning = isLearning();
    if (learning || learning != lastLearning) repaint();
    lastLearning = learning;
}

void Knob::showMenu()
{
    auto& midi = ctx.processor.getMidiLearn();
    const int index = parameter.getParameterIndex();
    const int cc = midi.ccForParameter (index);

    juce::PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    m.addSectionHeader (parameter.getName (64));
    m.addItem (1, isLearning() ? "Cancel MIDI Learn" : "MIDI Learn");
    m.addItem (2, cc >= 0 ? "Clear MIDI (CC " + juce::String (cc) + ")" : juce::String ("Clear MIDI"), cc >= 0);
    m.addSeparator();
    m.addItem (3, "Reset to Default");

    juce::Component::SafePointer<Knob> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&dial), [safe, index] (int result)
    {
        if (safe == nullptr) return;
        auto& learn = safe->ctx.processor.getMidiLearn();
        switch (result)
        {
            case 1: if (safe->isLearning()) learn.cancelLearning(); else learn.startLearning (index); break;
            case 2: learn.clearParameter (index); break;
            case 3:
                safe->parameter.beginChangeGesture();
                safe->parameter.setValueNotifyingHost (safe->parameter.getDefaultValue());
                safe->parameter.endChangeGesture();
                break;
            default: break;
        }
        safe->repaint();
    });
}
}
