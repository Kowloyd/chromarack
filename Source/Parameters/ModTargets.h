#pragma once
#include "ParameterIDs.h"

namespace chroma
{
    // Destinations the modulation matrix can address. The order is part of the
    // saved state (mod*_dst is a choice parameter) — only ever APPEND new entries.
    enum class ModTarget : int
    {
        None = 0,
        GrainPosition, GrainSize, GrainDensity, GrainPitch, GrainSpread, GrainFeedback,
        CapturePitch, CaptureLength,
        LossBits, LossRate, LossError, LossFilter,
        MediaWow, MediaFlutter, MediaSaturation, MediaBandwidth,
        LoopPitch, LoopFeedback, LoopLength,
        TimeTime, TimeFeedback, TimeTone, TimePitch, TimeModulation,
        MasterMix, MasterWidth,
        Count
    };

    inline constexpr int numModTargets = (int) ModTarget::Count;

    struct ModTargetInfo { const char* name; const char* paramId; };

    inline const ModTargetInfo& modTargetInfo (int index)
    {
        static const ModTargetInfo table[numModTargets] =
        {
            { "None",              nullptr },
            { "Grain Position",    ids::grainPosition },
            { "Grain Size",        ids::grainSize },
            { "Grain Density",     ids::grainDensity },
            { "Grain Pitch",       ids::grainPitch },
            { "Grain Spread",      ids::grainSpread },
            { "Grain Feedback",    ids::grainFeedback },
            { "Capture Pitch",     ids::capturePitch },
            { "Capture Length",    ids::captureLength },
            { "Loss Bit Depth",    ids::lossBits },
            { "Loss Sample Rate",  ids::lossRate },
            { "Digital Error",     ids::lossError },
            { "Loss Filter",       ids::lossFilter },
            { "Tape Wow",          ids::mediaWow },
            { "Tape Flutter",      ids::mediaFlutter },
            { "Tape Saturation",   ids::mediaSaturation },
            { "Tape Bandwidth",    ids::mediaBandwidth },
            { "Loop Pitch",        ids::loopPitch },
            { "Loop Feedback",     ids::loopFeedback },
            { "Loop Length",       ids::loopLength },
            { "Delay Time",        ids::timeTime },
            { "Delay Feedback",    ids::timeFeedback },
            { "Delay Tone",        ids::timeTone },
            { "Delay Pitch",       ids::timePitch },
            { "Delay Modulation",  ids::timeModulation },
            { "Master Mix",        ids::masterMix },
            { "Stereo Width",      ids::masterWidth },
        };
        return table[juce::jlimit (0, numModTargets - 1, index)];
    }

    inline juce::StringArray modTargetNames()
    {
        juce::StringArray s;
        for (int i = 0; i < numModTargets; ++i)
            s.add (modTargetInfo (i).name);
        return s;
    }

    inline ModTarget modTargetForParam (const juce::String& paramId)
    {
        for (int i = 1; i < numModTargets; ++i)
            if (paramId == modTargetInfo (i).paramId)
                return (ModTarget) i;
        return ModTarget::None;
    }

    // Modulation sources. Same rule: append only.
    enum class ModSource : int
    {
        None = 0,
        Motion1, Motion2, Motion3, Motion4, Motion5, Motion6, Motion7, Motion8,
        Envelope, Random,
        Count
    };

    inline constexpr int numModSources = (int) ModSource::Count;

    inline juce::StringArray modSourceNames()
    {
        juce::StringArray s { "None" };
        for (int i = 1; i <= 8; ++i)
            s.add ("Motion " + juce::String (i));
        s.add ("Env Follower");
        s.add ("Random");
        return s;
    }
}
