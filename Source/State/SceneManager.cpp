#include "SceneManager.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
SceneManager::SceneManager (juce::AudioProcessorValueTreeState& s)
{
    // Performance controls and the scene controls themselves are not part of a scene.
    const juce::StringArray excluded { ids::sceneMorph, ids::sceneGlide, ids::bypass,
                                       ids::loopRecord, ids::loopOverdub, ids::loopPlay,
                                       ids::inGain, ids::outGain };

    for (auto* p : s.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (! excluded.contains (rp->paramID))
                params.push_back (rp);

    morph = s.getRawParameterValue (ids::sceneMorph);
    glide = s.getRawParameterValue (ids::sceneGlide);
}

std::vector<float> SceneManager::capture() const
{
    std::vector<float> v;
    v.reserve (params.size());
    for (auto* p : params) v.push_back (p->getValue());
    return v;
}

void SceneManager::apply (const std::vector<float>& values)
{
    for (size_t i = 0; i < params.size() && i < values.size(); ++i)
    {
        auto* p = params[i];
        if (std::abs (p->getValue() - values[i]) < 1.0e-5f) continue;
        p->beginChangeGesture();
        p->setValueNotifyingHost (values[i]);
        p->endChangeGesture();
    }
}

void SceneManager::store (int index)
{
    if (! juce::isPositiveAndBelow (index, numScenes)) return;
    scenes[(size_t) index] = capture();
    used[(size_t) index] = true;
    active = index;
}

void SceneManager::recall (int index)
{
    if (! juce::isPositiveAndBelow (index, numScenes) || ! used[(size_t) index]) return;
    active = index;
    glideFrom = capture();
    glideTo = scenes[(size_t) index];
    glideT = 0.0;
    gliding = true;
}

void SceneManager::tick (double dt)
{
    if (gliding)
    {
        const double glideSeconds = juce::jmax (0.0, (double) glide->load() * 0.001);
        glideT = glideSeconds <= 0.0 ? 1.0 : glideT + dt / glideSeconds;
        const auto t = (float) juce::jmin (1.0, glideT);
        const float s = t * t * (3.0f - 2.0f * t);          // smoothstep

        std::vector<float> v (glideTo.size());
        for (size_t i = 0; i < v.size(); ++i)
            v[i] = glideFrom[i] + (glideTo[i] - glideFrom[i]) * s;
        apply (v);

        if (t >= 1.0f) { gliding = false; lastMorph = morph->load(); }
        return;
    }

    const float m = morph->load();
    if (std::abs (m - lastMorph) > 1.0e-4f)
    {
        lastMorph = m;
        if (used[(size_t) sceneA] && used[(size_t) sceneB])
        {
            const auto& a = scenes[(size_t) sceneA];
            const auto& b = scenes[(size_t) sceneB];
            std::vector<float> v (a.size());
            for (size_t i = 0; i < v.size(); ++i)
                v[i] = a[i] + (b[i] - a[i]) * m;
            apply (v);
        }
    }
}

juce::ValueTree SceneManager::toValueTree() const
{
    juce::ValueTree t ("SCENES");
    t.setProperty ("a", sceneA, nullptr);
    t.setProperty ("b", sceneB, nullptr);
    t.setProperty ("active", active, nullptr);
    for (int i = 0; i < numScenes; ++i)
    {
        if (! used[(size_t) i]) continue;
        juce::ValueTree s ("SCENE");
        s.setProperty ("index", i, nullptr);
        for (size_t k = 0; k < params.size() && k < scenes[(size_t) i].size(); ++k)
            s.setProperty (params[k]->paramID, scenes[(size_t) i][k], nullptr);
        t.appendChild (s, nullptr);
    }
    return t;
}

void SceneManager::fromValueTree (const juce::ValueTree& t)
{
    clearAll();
    if (! t.isValid()) return;
    sceneA = juce::jlimit (0, numScenes - 1, (int) t.getProperty ("a", 0));
    sceneB = juce::jlimit (0, numScenes - 1, (int) t.getProperty ("b", 1));
    active = (int) t.getProperty ("active", -1);
    for (const auto& s : t)
    {
        const int i = s.getProperty ("index", -1);
        if (! juce::isPositiveAndBelow (i, numScenes)) continue;
        auto values = capture();                      // unknown IDs keep current values
        for (size_t k = 0; k < params.size(); ++k)
            if (s.hasProperty (params[k]->paramID))
                values[k] = (float) s.getProperty (params[k]->paramID);
        scenes[(size_t) i] = std::move (values);
        used[(size_t) i] = true;
    }
    lastMorph = morph->load();                        // never jump on load
}

void SceneManager::clearAll()
{
    for (auto& s : scenes) s.clear();
    used.fill (false);
    active = -1; sceneA = 0; sceneB = 1; gliding = false;
    lastMorph = morph != nullptr ? morph->load() : -1.0f;
}
}
