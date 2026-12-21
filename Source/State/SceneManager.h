#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace chroma
{
    // Eight snapshot scenes, glide-recall and A/B morphing (message thread only).
    class SceneManager
    {
    public:
        static constexpr int numScenes = 8;

        explicit SceneManager (juce::AudioProcessorValueTreeState& state);

        void store (int index);
        void recall (int index);
        bool isUsed (int index) const noexcept   { return used[(size_t) index]; }
        int  getActive() const noexcept          { return active; }
        void setA (int index)                    { sceneA = index; lastMorph = -1.0f; }
        void setB (int index)                    { sceneB = index; lastMorph = -1.0f; }
        int  getA() const noexcept               { return sceneA; }
        int  getB() const noexcept               { return sceneB; }

        void tick (double dtSeconds);   // called ~60× per second

        juce::ValueTree toValueTree() const;
        void fromValueTree (const juce::ValueTree&);
        void clearAll();

    private:
        std::vector<float> capture() const;
        void apply (const std::vector<float>& values);

        std::vector<juce::RangedAudioParameter*> params;
        std::array<std::vector<float>, numScenes> scenes;
        std::array<bool, numScenes> used {};
        int active = -1, sceneA = 0, sceneB = 1;
        float lastMorph = -1.0f;
        bool gliding = false;
        double glideT = 0.0;
        std::vector<float> glideFrom, glideTo;
        std::atomic<float>* morph = nullptr;
        std::atomic<float>* glide = nullptr;
    };
}
