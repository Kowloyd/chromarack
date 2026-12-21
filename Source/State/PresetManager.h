#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class ChromaRackAudioProcessor;

namespace chroma
{
    struct PresetInfo
    {
        juce::String name, category;
        bool isFactory = false;
        int factoryIndex = -1;
        juce::File file;
        juce::String key() const { return isFactory ? "factory:" + name : "user:" + category + "/" + name; }
    };

    // Factory + user presets, categories, search, favourites, import/export.
    // Message thread only. Broadcasts a change whenever the list or the current preset changes.
    class PresetManager : public juce::ChangeBroadcaster
    {
    public:
        static constexpr const char* fileExtension = ".chromapreset";

        explicit PresetManager (ChromaRackAudioProcessor& processor);

        static const juce::StringArray& categories();

        void refresh();
        const std::vector<PresetInfo>& all() const noexcept { return presets; }
        std::vector<int> filter (const juce::String& search, const juce::String& categoryFilter) const;

        bool load (int index);
        void step (int direction);
        bool saveCurrent();
        bool saveAs (const juce::String& name, const juce::String& category);
        bool rename (int index, const juce::String& newName);
        bool remove (int index);
        bool importFile (const juce::File& file);
        bool exportCurrent (const juce::File& file) const;

        bool isFavourite (int index) const;
        void toggleFavourite (int index);

        int getCurrentIndex() const noexcept            { return current; }
        juce::String getCurrentName() const             { return currentName; }
        juce::String getCurrentCategory() const         { return currentCategory; }
        void setCurrentLabel (const juce::String& name, const juce::String& category) { currentName = name; currentCategory = category; }
        juce::File getUserDirectory() const;

    private:
        juce::File fileFor (const juce::String& name, const juce::String& category) const;
        void loadFavourites();
        void saveFavourites() const;
        int indexOfKey (const juce::String& key) const;

        ChromaRackAudioProcessor& processor;
        std::vector<PresetInfo> presets;
        juce::StringArray favourites;
        int current = -1;
        juce::String currentName { "Init" }, currentCategory { "Init" };
    };
}
