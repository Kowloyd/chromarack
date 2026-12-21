#include "PresetManager.h"
#include "FactoryPresets.h"
#include "../PluginProcessor.h"

namespace chroma
{
PresetManager::PresetManager (ChromaRackAudioProcessor& p) : processor (p)
{
    getUserDirectory().createDirectory();
    loadFavourites();
    refresh();
}

const juce::StringArray& PresetManager::categories()
{
    static const juce::StringArray c { "Init", "Ambient", "Texture", "Lo-Fi", "Rhythmic", "Experimental", "User" };
    return c;
}

juce::File PresetManager::getUserDirectory() const
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");     // ~/Library/Application Support
   #endif
    return base.getChildFile ("CHROMA RACK").getChildFile ("Presets");
}

juce::File PresetManager::fileFor (const juce::String& name, const juce::String& category) const
{
    return getUserDirectory().getChildFile (juce::File::createLegalFileName (category))
                             .getChildFile (juce::File::createLegalFileName (name) + fileExtension);
}

void PresetManager::refresh()
{
    const auto currentKey = juce::isPositiveAndBelow (current, (int) presets.size()) ? presets[(size_t) current].key() : juce::String();
    presets.clear();

    const auto& factory = factoryPresets();
    for (int i = 0; i < (int) factory.size(); ++i)
    {
        PresetInfo info;
        info.name = factory[(size_t) i].name;
        info.category = factory[(size_t) i].category;
        info.isFactory = true;
        info.factoryIndex = i;
        presets.push_back (info);
    }

    std::vector<PresetInfo> user;
    for (const auto& entry : juce::RangedDirectoryIterator (getUserDirectory(), true, juce::String ("*") + fileExtension))
    {
        PresetInfo info;
        info.file = entry.getFile();
        info.name = info.file.getFileNameWithoutExtension();
        info.category = info.file.getParentDirectory() == getUserDirectory() ? juce::String ("User")
                                                                             : info.file.getParentDirectory().getFileName();
        user.push_back (info);
    }
    std::sort (user.begin(), user.end(), [] (const auto& a, const auto& b)
               { return a.category == b.category ? a.name.compareNatural (b.name) < 0 : a.category < b.category; });
    presets.insert (presets.end(), user.begin(), user.end());

    current = indexOfKey (currentKey);
    sendChangeMessage();
}

int PresetManager::indexOfKey (const juce::String& key) const
{
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].key() == key) return i;
    return -1;
}

std::vector<int> PresetManager::filter (const juce::String& search, const juce::String& cat) const
{
    std::vector<int> result;
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const auto& p = presets[(size_t) i];
        if (cat == "Favourites" && ! isFavourite (i)) continue;
        if (cat == "Factory" && ! p.isFactory) continue;
        if (cat == "User" && p.isFactory) continue;
        if (cat.isNotEmpty() && cat != "All" && cat != "Favourites" && cat != "Factory" && cat != "User" && p.category != cat) continue;
        if (search.isNotEmpty() && ! p.name.containsIgnoreCase (search) && ! p.category.containsIgnoreCase (search)) continue;
        result.push_back (i);
    }
    return result;
}

bool PresetManager::load (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return false;
    const auto& info = presets[(size_t) index];

    if (info.isFactory)
    {
        processor.resetToDefaults();
        auto& st = processor.getState();
        for (const auto& [id, value] : factoryPresets()[(size_t) info.factoryIndex].values)
            if (auto* p = st.getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 (value));
    }
    else
    {
        auto xml = juce::XmlDocument::parse (info.file);
        if (xml == nullptr) return false;
        auto tree = juce::ValueTree::fromXml (*xml);
        if (! tree.isValid()) return false;
        processor.restoreStateTree (tree, false);
    }

    current = index;
    currentName = info.name;
    currentCategory = info.category;
    sendChangeMessage();
    return true;
}

void PresetManager::step (int direction)
{
    if (presets.empty()) return;
    const int n = (int) presets.size();
    load (((current < 0 ? 0 : current + direction) % n + n) % n);
}

bool PresetManager::saveCurrent()
{
    if (juce::isPositiveAndBelow (current, (int) presets.size()) && ! presets[(size_t) current].isFactory)
        return saveAs (presets[(size_t) current].name, presets[(size_t) current].category);
    return false;
}

bool PresetManager::saveAs (const juce::String& name, const juce::String& category)
{
    const auto cleanName = name.trim();
    if (cleanName.isEmpty()) return false;
    const auto cat = category.isEmpty() ? juce::String ("User") : category;

    auto tree = processor.createStateTree (false);
    tree.setProperty ("presetName", cleanName, nullptr);
    tree.setProperty ("presetCategory", cat, nullptr);

    auto file = fileFor (cleanName, cat);
    file.getParentDirectory().createDirectory();
    if (auto xml = tree.createXml(); xml == nullptr || ! xml->writeTo (file))
        return false;

    currentName = cleanName;
    currentCategory = cat;
    refresh();
    current = indexOfKey ("user:" + cat + "/" + file.getFileNameWithoutExtension());
    sendChangeMessage();
    return true;
}

bool PresetManager::rename (int index, const juce::String& newName)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return false;
    auto& info = presets[(size_t) index];
    if (info.isFactory || newName.trim().isEmpty()) return false;

    const auto oldKey = info.key();
    const auto target = fileFor (newName.trim(), info.category);
    if (target.exists() || ! info.file.moveFileTo (target)) return false;

    if (favourites.contains (oldKey))
    {
        favourites.removeString (oldKey);
        favourites.add ("user:" + info.category + "/" + target.getFileNameWithoutExtension());
        saveFavourites();
    }
    if (index == current) currentName = target.getFileNameWithoutExtension();
    refresh();
    return true;
}

bool PresetManager::remove (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return false;
    const auto info = presets[(size_t) index];
    if (info.isFactory || ! info.file.moveToTrash()) return false;
    favourites.removeString (info.key());
    saveFavourites();
    if (index == current) current = -1;
    refresh();
    return true;
}

bool PresetManager::importFile (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    if (! tree.isValid() || tree.getType() != processor.getState().state.getType()) return false;

    const auto name = tree.getProperty ("presetName", file.getFileNameWithoutExtension()).toString();
    const auto cat  = tree.getProperty ("presetCategory", "User").toString();
    auto dest = fileFor (name, cat);
    dest.getParentDirectory().createDirectory();
    if (! file.copyFileTo (dest)) return false;
    refresh();
    load (indexOfKey ("user:" + cat + "/" + dest.getFileNameWithoutExtension()));
    return true;
}

bool PresetManager::exportCurrent (const juce::File& file) const
{
    auto tree = processor.createStateTree (false);
    tree.setProperty ("presetName", currentName, nullptr);
    tree.setProperty ("presetCategory", currentCategory, nullptr);
    auto xml = tree.createXml();
    return xml != nullptr && xml->writeTo (file.withFileExtension (juce::String (fileExtension).substring (1)));
}

bool PresetManager::isFavourite (int index) const
{
    return juce::isPositiveAndBelow (index, (int) presets.size()) && favourites.contains (presets[(size_t) index].key());
}

void PresetManager::toggleFavourite (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) presets.size())) return;
    const auto key = presets[(size_t) index].key();
    if (favourites.contains (key)) favourites.removeString (key);
    else                           favourites.add (key);
    saveFavourites();
    sendChangeMessage();
}

void PresetManager::loadFavourites()
{
    const auto f = getUserDirectory().getChildFile ("favourites.txt");
    favourites = juce::StringArray::fromLines (f.loadFileAsString());
    favourites.removeEmptyStrings();
}

void PresetManager::saveFavourites() const
{
    getUserDirectory().getChildFile ("favourites.txt").replaceWithText (favourites.joinIntoString ("\n"));
}
}
