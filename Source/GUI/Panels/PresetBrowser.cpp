#include "PresetBrowser.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;

PresetBrowser::PresetBrowser (UiContext& c) : ctx (c)
{
    setWantsKeyboardFocus (true);

    search.setTextToShowWhenEmpty ("Search presets", theme::cream.withAlpha (0.3f));
    search.setFont (theme::font (13.0f));
    search.setIndents (10, 7);
    search.onTextChange = [this] { updateFilter(); };
    addAndMakeVisible (search);

    list.setModel (this);
    list.setRowHeight (26);
    list.setColour (ListBox::backgroundColourId, Colours::transparentBlack);
    addAndMakeVisible (list);

    categoryNames = { "All", "Favourites", "Factory", "User" };
    for (const auto& cat : PresetManager::categories())
        if (cat != "User") categoryNames.add (cat);

    for (const auto& name : categoryNames)
    {
        auto* b = categoryButtons.add (new IlluminatedButton (name.toUpperCase()));
        b->onClick = [this, name] (const MouseEvent&) { category = name; updateFilter(); };
        addAndMakeVisible (b);
    }

    auto& presets = ctx.processor.getPresets();
    auto addAction = [this] (const String& text, std::function<void()> fn)
    {
        auto* b = actionButtons.add (new IlluminatedButton (text));
        b->onClick = [fn] (const MouseEvent&) { fn(); };
        addAndMakeVisible (b);
    };

    addAction ("LOAD", [this, pm = &presets] { if (auto i = selectedPreset(); i >= 0) pm->load (i); });
    addAction ("SAVE", [this, pm = &presets]
    {
        if (! pm->saveCurrent())
            askForName ("Save Preset", pm->getCurrentName(), true, [pm] (String n, String cat) { pm->saveAs (n, cat); });
    });
    addAction ("SAVE AS", [this, pm = &presets]
    {
        askForName ("Save Preset As", pm->getCurrentName(), true, [pm] (String n, String cat) { pm->saveAs (n, cat); });
    });
    addAction ("RENAME", [this, pm = &presets]
    {
        const int i = selectedPreset();
        if (i < 0 || pm->all()[(size_t) i].isFactory) return;
        askForName ("Rename Preset", pm->all()[(size_t) i].name, false, [pm, i] (String n, String) { pm->rename (i, n); });
    });
    addAction ("DELETE", [this, pm = &presets]
    {
        const int i = selectedPreset();
        if (i < 0 || pm->all()[(size_t) i].isFactory) return;
        const auto name = pm->all()[(size_t) i].name;
        // Built by hand so it compiles unchanged on JUCE 8 and JUCE 9.
        auto* confirm = new AlertWindow ("Delete Preset", "Move \"" + name + "\" to the trash?", MessageBoxIconType::WarningIcon, this);
        confirm->setLookAndFeel (&getLookAndFeel());
        confirm->addButton ("Delete", 1, KeyPress (KeyPress::returnKey));
        confirm->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        confirm->enterModalState (true, ModalCallbackFunction::create ([pm, i] (int result) { if (result == 1) pm->remove (i); }), true);
    });
    addAction ("IMPORT", [this, pm = &presets]
    {
        chooser = std::make_unique<FileChooser> ("Import preset", File::getSpecialLocation (File::userHomeDirectory),
                                                 String ("*") + PresetManager::fileExtension);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                              [pm] (const FileChooser& fc)
                              {
                                  if (fc.getResult().existsAsFile()) pm->importFile (fc.getResult());
                              });
    });
    addAction ("EXPORT", [this, pm = &presets]
    {
        chooser = std::make_unique<FileChooser> ("Export preset",
                                                 File::getSpecialLocation (File::userHomeDirectory)
                                                     .getChildFile (pm->getCurrentName() + PresetManager::fileExtension),
                                                 String ("*") + PresetManager::fileExtension);
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting,
                              [pm] (const FileChooser& fc)
                              {
                                  if (fc.getResult() != File()) pm->exportCurrent (fc.getResult());
                              });
    });
    addAction ("CLOSE", [this] { if (onClose) onClose(); });

    presets.addChangeListener (this);
    updateFilter();
}

PresetBrowser::~PresetBrowser()
{
    ctx.processor.getPresets().removeChangeListener (this);
    list.setModel (nullptr);
}

void PresetBrowser::visibilityChanged()
{
    if (isVisible())
    {
        ctx.processor.getPresets().refresh();
        search.grabKeyboardFocus();
    }
}

void PresetBrowser::changeListenerCallback (ChangeBroadcaster*) { updateFilter(); }

void PresetBrowser::updateFilter()
{
    auto& presets = ctx.processor.getPresets();
    filtered = presets.filter (search.getText(), category);
    for (int i = 0; i < categoryButtons.size(); ++i)
        categoryButtons[i]->setLit (categoryNames[i] == category);
    list.updateContent();

    const auto it = std::find (filtered.begin(), filtered.end(), presets.getCurrentIndex());
    if (it != filtered.end()) list.selectRow ((int) (it - filtered.begin()), true, true);
    repaint();
}

int PresetBrowser::selectedPreset() const
{
    const int row = list.getSelectedRow();
    return juce::isPositiveAndBelow (row, (int) filtered.size()) ? filtered[(size_t) row] : -1;
}

int PresetBrowser::getNumRows() { return (int) filtered.size(); }

void PresetBrowser::paintListBoxItem (int row, Graphics& g, int width, int height, bool selected)
{
    if (! juce::isPositiveAndBelow (row, (int) filtered.size())) return;
    auto& presets = ctx.processor.getPresets();
    const int index = filtered[(size_t) row];
    const auto& info = presets.all()[(size_t) index];
    const bool current = index == presets.getCurrentIndex();
    auto r = Rectangle<int> (width, height).toFloat();

    if (selected)
    {
        g.setColour (theme::cream.withAlpha (0.08f));
        g.fillRoundedRectangle (r.reduced (2.0f, 1.0f), 3.0f);
    }

    // favourite star (click target)
    Path star;
    star.addStar ({ 18.0f, r.getCentreY() }, 5, 2.6f, 6.0f);
    const bool fav = presets.isFavourite (index);
    g.setColour (fav ? theme::creamGlow : theme::cream.withAlpha (0.18f));
    if (fav) g.fillPath (star); else g.strokePath (star, PathStrokeType (0.8f));

    g.setFont (theme::font (12.5f, current, 0.03f));
    g.setColour (current ? theme::creamGlow : theme::cream.withAlpha (0.85f));
    g.drawText (info.name, r.withTrimmedLeft (36.0f).withTrimmedRight (170.0f), Justification::centredLeft, true);

    g.setFont (theme::font (9.0f, true, 0.2f));
    g.setColour (theme::cream.withAlpha (0.4f));
    g.drawText (info.category.toUpperCase(), r.withTrimmedRight (70.0f).removeFromRight (100.0f), Justification::centredRight, false);
    g.setColour (info.isFactory ? theme::seaPine : theme::cream.withAlpha (0.5f));
    g.drawText (info.isFactory ? "FACTORY" : "USER", r.removeFromRight (62.0f), Justification::centredRight, false);
}

void PresetBrowser::listBoxItemClicked (int row, const MouseEvent& e)
{
    if (e.x < 32 && juce::isPositiveAndBelow (row, (int) filtered.size()))
        ctx.processor.getPresets().toggleFavourite (filtered[(size_t) row]);
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const MouseEvent&)
{
    if (juce::isPositiveAndBelow (row, (int) filtered.size()))
        ctx.processor.getPresets().load (filtered[(size_t) row]);
}

void PresetBrowser::askForName (const String& title, const String& initial, bool withCategory,
                                std::function<void (String, String)> done)
{
    auto* aw = new AlertWindow (title, {}, MessageBoxIconType::NoIcon, this);
    aw->setLookAndFeel (&getLookAndFeel());
    aw->addTextEditor ("name", initial, "Name");
    if (withCategory)
    {
        StringArray cats = PresetManager::categories();
        cats.removeString ("Init");
        aw->addComboBox ("category", cats, "Category");
        const int idx = cats.indexOf (ctx.processor.getPresets().getCurrentCategory());
        aw->getComboBoxComponent ("category")->setSelectedItemIndex (idx >= 0 ? idx : cats.indexOf ("User"));
    }
    aw->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    aw->enterModalState (true, ModalCallbackFunction::create ([aw, withCategory, done] (int result)
    {
        if (result == 1)
        {
            const auto name = aw->getTextEditorContents ("name");
            const auto cat = withCategory ? aw->getComboBoxComponent ("category")->getText() : String();
            done (name, cat);
        }
    }), true);
}

Rectangle<int> PresetBrowser::panelBounds() const
{
    return getLocalBounds().withSizeKeepingCentre (820, 580);
}

void PresetBrowser::resized()
{
    auto p = panelBounds().reduced (24);
    p.removeFromTop (34);
    search.setBounds (p.removeFromTop (34));
    p.removeFromTop (14);

    auto actions = p.removeFromBottom (32);
    const int aw = (actions.getWidth() - 7 * 8) / 8;
    for (int i = 0; i < actionButtons.size(); ++i)
        actionButtons[i]->setBounds (actions.getX() + i * (aw + 8), actions.getY(), aw, 30);
    p.removeFromBottom (14);

    auto cats = p.removeFromLeft (150);
    for (auto* b : categoryButtons)
    {
        b->setBounds (cats.removeFromTop (28).reduced (0, 2));
        cats.removeFromTop (2);
    }
    p.removeFromLeft (14);
    list.setBounds (p);
}

void PresetBrowser::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f));        // scrim over the rack

    const auto p = panelBounds().toFloat();
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (p.translated (0.0f, 6.0f).expanded (4.0f), 8.0f);
    ColourGradient plate (Colour (0xff1e2023), p.getX(), p.getY(), Colour (0xff131416), p.getX(), p.getBottom(), false);
    g.setGradientFill (plate);
    g.fillRoundedRectangle (p, 5.0f);
    theme::drawBrushed (g, p.reduced (2.0f), 0.02f, 9);
    g.setColour (Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (p.reduced (0.5f), 5.0f, 1.0f);

    for (const auto& pt : { p.getTopLeft() + Point<float> (12, 12), p.getTopRight() + Point<float> (-12, 12),
                            p.getBottomLeft() + Point<float> (12, -12), p.getBottomRight() + Point<float> (-12, -12) })
        theme::drawScrew (g, pt, 3.6f);

    g.setFont (theme::font (11.0f, true, 0.45f));
    theme::drawEngraved (g, "PRESET LIBRARY", { p.getX() + 28.0f, p.getY() + 20.0f, 300.0f, 16.0f }, Justification::left, theme::cream.withAlpha (0.8f), false);
    g.setFont (theme::font (9.0f, false, 0.1f));
    g.setColour (theme::cream.withAlpha (0.35f));
    g.drawText (String ((int) filtered.size()) + " presets", Rectangle<float> (p.getRight() - 228.0f, p.getY() + 20.0f, 200.0f, 16.0f),
                Justification::right, false);

    theme::drawRecess (g, list.getBounds().toFloat().expanded (4.0f), 4.0f);
}

void PresetBrowser::mouseUp (const MouseEvent& e)
{
    if (! panelBounds().contains (e.getPosition()) && onClose) onClose();
}

bool PresetBrowser::keyPressed (const KeyPress& k)
{
    if (k == KeyPress::escapeKey && onClose) { onClose(); return true; }
    if (k == KeyPress::returnKey) { if (auto i = selectedPreset(); i >= 0) ctx.processor.getPresets().load (i); return true; }
    return false;
}
}
