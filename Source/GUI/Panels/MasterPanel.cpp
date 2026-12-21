#include "MasterPanel.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;

MasterPanel::MasterPanel (UiContext& c)
    : ctx (c),
      input  (c, ids::inGain,      "INPUT",  KnobStyle::Black),
      output (c, ids::outGain,     "OUTPUT", KnobStyle::Black),
      mix    (c, ids::masterMix,   "MIX",    KnobStyle::Cream),
      width  (c, ids::masterWidth, "WIDTH",  KnobStyle::Metal),
      glide  (c, ids::sceneGlide,  "GLIDE",  KnobStyle::Metal)
{
    for (auto* k : { &input, &output, &mix, &width, &glide })
    {
        k->setLabelColour (theme::cream.withAlpha (0.75f));
        addAndMakeVisible (k);
    }

    limiter.attach (ctx.state, ids::limiter);
    addAndMakeVisible (limiter);

    bypass.attach (ctx.param (ids::bypass), IlluminatedButton::Mode::Latching);
    addAndMakeVisible (bypass);

    for (int i = 0; i < SceneManager::numScenes; ++i)
    {
        auto* b = scenes.add (new IlluminatedButton (String (i + 1)));
        b->onClick = [this, i] (const MouseEvent& e)
        {
            if (e.mods.isShiftDown()) { ctx.processor.getScenes().store (i); updateSceneButtons(); return; }
            sceneClicked (i);
        };
        b->setTooltip ("Scene " + String (i + 1) + "  -  click: recall  /  shift-click: store");
        addAndMakeVisible (b);
    }

    store.onClick   = [this] (const MouseEvent&) { setAction (action == SceneAction::Store   ? SceneAction::Recall : SceneAction::Store); };
    assignA.onClick = [this] (const MouseEvent&) { setAction (action == SceneAction::AssignA ? SceneAction::Recall : SceneAction::AssignA); };
    assignB.onClick = [this] (const MouseEvent&) { setAction (action == SceneAction::AssignB ? SceneAction::Recall : SceneAction::AssignB); };
    store.setTooltip ("Arm store, then choose a scene");
    assignA.setTooltip ("Choose the scene for morph side A");
    assignB.setTooltip ("Choose the scene for morph side B");
    for (auto* b : { &store, &assignA, &assignB }) addAndMakeVisible (b);

    morph.setSliderStyle (Slider::LinearHorizontal);
    morph.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    morph.getProperties().set ("chromaStyle", "fader");
    morph.setPopupDisplayEnabled (true, false, this);
    morphAttachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (ctx.state, ids::sceneMorph, morph);
    morph.setTooltip ("Scene morph A > B");
    addAndMakeVisible (morph);

    addAndMakeVisible (meters);
    updateSceneButtons();
}

MasterPanel::~MasterPanel() = default;

void MasterPanel::setAction (SceneAction a)
{
    action = a;
    store.setLit (a == SceneAction::Store);
    assignA.setLit (a == SceneAction::AssignA);
    assignB.setLit (a == SceneAction::AssignB);
}

void MasterPanel::sceneClicked (int i)
{
    auto& sm = ctx.processor.getScenes();
    switch (action)
    {
        case SceneAction::Store:   sm.store (i); break;
        case SceneAction::AssignA: sm.setA (i); break;
        case SceneAction::AssignB: sm.setB (i); break;
        case SceneAction::Recall:  sm.recall (i); break;
    }
    setAction (SceneAction::Recall);
    updateSceneButtons();
}

void MasterPanel::updateSceneButtons()
{
    auto& sm = ctx.processor.getScenes();
    for (int i = 0; i < scenes.size(); ++i)
    {
        scenes[i]->setLit (sm.getActive() == i);
        scenes[i]->setAlpha (sm.isUsed (i) ? 1.0f : 0.55f);
        String mark;
        if (sm.getA() == i) mark += "A";
        if (sm.getB() == i) mark += mark.isEmpty() ? "B" : " B";
        scenes[i]->setSecondaryMark (mark);
    }
}

void MasterPanel::refresh()
{
    for (auto* k : { &input, &output, &mix, &width, &glide }) k->refresh();
    updateSceneButtons();
    auto& p = ctx.processor;
    meters.setLevels ({ p.takeMeterPeak (0), p.takeMeterPeak (1), p.takeMeterPeak (2), p.takeMeterPeak (3) });
}

void MasterPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 8);
    r.removeFromTop (14);

    masterArea = r.removeFromLeft (470);
    auto m = masterArea;
    const int kw = 74;
    input.setBounds  (m.removeFromLeft (kw).withSizeKeepingCentre (kw, 70));
    output.setBounds (m.removeFromLeft (kw).withSizeKeepingCentre (kw, 70));
    mix.setBounds    (m.removeFromLeft (kw + 10).withSizeKeepingCentre (kw + 10, 84));
    width.setBounds  (m.removeFromLeft (kw).withSizeKeepingCentre (kw, 70));
    auto lim = m.removeFromLeft (60);
    limiter.setBounds (lim.withSizeKeepingCentre (24, 34).translated (0, -6));
    bypass.setBounds (m.withSizeKeepingCentre (70, 44));

    r.removeFromLeft (16);
    meters.setBounds (r.removeFromRight (440).withSizeKeepingCentre (440, 80));
    r.removeFromRight (16);

    sceneArea = r;
    auto s = r;
    auto top = s.removeFromTop (s.getHeight() / 2 + 4);
    const int sb = juce::jmin (40, (top.getWidth() - 7 * 5) / 8);
    auto sceneRow = top.withSizeKeepingCentre (sb * 8 + 5 * 7, 30).translated (0, 4);
    for (int i = 0; i < scenes.size(); ++i)
    {
        scenes[i]->setBounds (sceneRow.removeFromLeft (sb).withSizeKeepingCentre (sb, 28));
        sceneRow.removeFromLeft (5);
    }

    auto bottom = s.reduced (0, 4);
    store.setBounds (bottom.removeFromLeft (58).withSizeKeepingCentre (58, 24));
    bottom.removeFromLeft (6);
    assignA.setBounds (bottom.removeFromLeft (30).withSizeKeepingCentre (30, 24));
    bottom.removeFromLeft (4);
    auto glideArea = bottom.removeFromRight (56);
    glide.setBounds (glideArea.withSizeKeepingCentre (56, juce::jmin (56, glideArea.getHeight() + 14)).translated (0, -6));
    assignB.setBounds (bottom.removeFromRight (30).withSizeKeepingCentre (30, 24));
    bottom.removeFromRight (4);
    morph.setBounds (bottom.withSizeKeepingCentre (bottom.getWidth(), 28));
}

void MasterPanel::paint (Graphics& g)
{
    const auto caption = theme::cream.withAlpha (0.7f);
    g.setFont (theme::font (9.5f, true, 0.4f));
    theme::drawEngraved (g, "MASTER", { 14.0f, 6.0f, 200.0f, 14.0f }, Justification::left, caption, false);
    theme::drawEngraved (g, "SCENES", { (float) sceneArea.getX(), 6.0f, 200.0f, 14.0f }, Justification::left, caption, false);
    theme::drawEngraved (g, "OUTPUT METERING", { (float) meters.getX(), 6.0f, 200.0f, 14.0f }, Justification::left, caption, false);

    g.setFont (theme::labelFont());
    const auto lim = limiter.getBounds().toFloat();
    theme::drawEngraved (g, "LIMIT", { lim.getCentreX() - 30.0f, lim.getBottom() + 2.0f, 60.0f, 12.0f }, Justification::centred, caption, false);
    const auto mo = morph.getBounds().toFloat();
    theme::drawEngraved (g, "MORPH", { mo.getCentreX() - 30.0f, mo.getBottom() - 2.0f, 60.0f, 12.0f }, Justification::centred, caption.withMultipliedAlpha (0.8f), false);

    // separators
    g.setColour (Colours::black.withAlpha (0.6f));
    for (const int x : { sceneArea.getX() - 8, meters.getX() - 8 })
        g.fillRect ((float) x, 10.0f, 1.0f, (float) getHeight() - 20.0f);
    g.setColour (Colours::white.withAlpha (0.05f));
    for (const int x : { sceneArea.getX() - 7, meters.getX() - 7 })
        g.fillRect ((float) x, 10.0f, 1.0f, (float) getHeight() - 20.0f);
}
}
