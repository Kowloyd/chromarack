#pragma once
#include "../PluginProcessor.h"

namespace chroma
{
    // Handed to every GUI component so it can reach the parameter tree and
    // processor services without global state.
    struct UiContext
    {
        ChromaRackAudioProcessor& processor;
        juce::AudioProcessorValueTreeState& state;

        juce::RangedAudioParameter& param (const juce::String& id) const
        {
            auto* p = state.getParameter (id);
            jassert (p != nullptr);          // unknown parameter ID
            return *p;
        }

        // Writes a new module order (slot -> module) to route_slot1..6 as host gestures.
        void setRoutingOrder (const std::array<int, ids::numModules>& order) const
        {
            for (int s = 0; s < ids::numModules; ++s)
            {
                auto& p = param (ids::routeSlot (s));
                const float n = p.convertTo0to1 ((float) order[(size_t) s]);
                if (std::abs (p.getValue() - n) < 1.0e-4f) continue;
                p.beginChangeGesture();
                p.setValueNotifyingHost (n);
                p.endChangeGesture();
            }
        }
    };
}
