#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace chroma
{
    enum class KnobStyle { Black = 0, Cream, Metal };
    enum class ControlType { KnobLarge, KnobMedium, KnobSmall, Button, MomentaryButton, Toggle };

    struct ControlDef
    {
        juce::String paramId;
        juce::String label;
        ControlType type;
        KnobStyle style = KnobStyle::Black;
    };

    enum class Motif { Grain, Capture, Loss, Media, Loop, Time };

    // Data-driven panel description: rows of controls from top to bottom,
    // followed by a row of illuminated buttons / toggles.
    struct ModuleDef
    {
        int index;
        juce::String number, family, name, shortName;
        juce::String onParam, mixParam;
        std::vector<std::vector<ControlDef>> rows;
        std::vector<ControlDef> buttons;
        Motif motif;
        juce::String tagline;
    };

    const std::vector<ModuleDef>& moduleDefinitions();
}
