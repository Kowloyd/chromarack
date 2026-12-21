#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace chroma
{
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Tempo-synced divisions shared by Motion channels and the delay.
    struct SyncDivision { const char* name; double beats; };
    const std::vector<SyncDivision>& syncDivisions();
    int syncDivisionIndexFromNormalised (float normalised);
}
