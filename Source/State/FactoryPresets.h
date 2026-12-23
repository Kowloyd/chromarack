#pragma once
#include <vector>
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
    // Factory presets are expressed as plain parameter values applied on top of
    // the defaults (with every module switched off first). Choice parameters
    // take their index, booleans 0 / 1.
    // One parameter value; accepts int, enum or float literals without narrowing warnings.
    struct FactoryValue
    {
        template <typename Number>
        FactoryValue (const juce::String& parameterId, Number v) : id (parameterId), value (static_cast<float> (v)) {}
        juce::String id;
        float value;
    };

    struct FactoryPreset
    {
        const char* name;
        const char* category;
        std::vector<FactoryValue> values;
    };

    inline const std::vector<FactoryPreset>& factoryPresets()
    {
        using namespace ids;
        static const std::vector<FactoryPreset> list
        {
            { "Init", "Init", {} },

            { "Dust Cathedral", "Ambient", {
                { grainOn, 1 }, { grainPosition, 0.4f }, { grainSize, 220 }, { grainDensity, 18 }, { grainPitch, 12 },
                { grainSpread, 0.7f }, { grainFeedback, 0.45f }, { grainWet, 0.55f },
                { timeOn, 1 }, { timeTime, 620 }, { timeFeedback, 0.62f }, { timeMix, 0.4f }, { timeDiffusion, 0.7f }, { timeTone, -0.3f } } },

            { "Endless Haze", "Ambient", {
                { loopOn, 1 }, { loopMix, 0.6f }, { loopFeedback, 0.85f }, { loopStability, 0.6f }, { loopModulation, 0.3f },
                { timeOn, 1 }, { timeTime, 900 }, { timeFeedback, 0.7f }, { timeMix, 0.45f }, { timeDiffusion, 0.8f },
                { modSource (0), 1 }, { modDest (0), 22 }, { modAmount (0), 0.35f } } },

            { "Cassette Memory", "Lo-Fi", {
                { mediaOn, 1 }, { mediaWow, 0.45f }, { mediaFlutter, 0.35f }, { mediaSaturation, 0.5f }, { mediaHeadBump, 0.5f },
                { mediaNoise, 0.25f }, { mediaBandwidth, 6000 }, { mediaMix, 0.85f },
                { lossOn, 1 }, { lossBits, 12 }, { lossRate, 22000 }, { lossMix, 0.4f } } },

            { "Broken Codec", "Lo-Fi", {
                { lossOn, 1 }, { lossBits, 6 }, { lossRate, 6000 }, { lossJitter, 0.5f }, { lossDropout, 0.3f },
                { lossError, 0.4f }, { lossFilter, 5000 }, { lossMix, 0.8f } } },

            { "Captured Bloom", "Texture", {
                { captureOn, 1 }, { captureThreshold, -30 }, { captureLength, 600 }, { captureSwell, 900 }, { captureDecay, 4000 }, { captureMix, 0.6f },
                { timeOn, 1 }, { timeTime, 450 }, { timeFeedback, 0.5f }, { timeMix, 0.35f } } },

            { "Granular Shimmer", "Texture", {
                { grainOn, 1 }, { grainPitch, 12 }, { grainDensity, 40 }, { grainSize, 90 }, { grainTexture, 0.2f },
                { grainWet, 0.5f }, { grainFeedback, 0.3f },
                { timeOn, 1 }, { timePitch, 12 }, { timeFeedback, 0.55f }, { timeDiffusion, 0.6f }, { timeMix, 0.35f } } },

            { "Tape Delay 1978", "Rhythmic", {
                { timeOn, 1 }, { timeTime, 375 }, { timeFeedback, 0.5f }, { timeSaturation, 0.5f }, { timeTone, -0.4f },
                { timeModulation, 0.3f }, { timeMix, 0.4f },
                { mediaOn, 1 }, { mediaWow, 0.2f }, { mediaFlutter, 0.15f }, { mediaSaturation, 0.4f }, { mediaMix, 0.7f } } },

            { "Pulse Steps", "Rhythmic", {
                { lossOn, 1 }, { lossMix, 0.9f }, { lossBits, 9 },
                { motion (0, mShape), 6 }, { motion (0, mSync), 1 }, { motion (0, mDepth), 1.0f },
                { modSource (0), 1 }, { modDest (0), 9 }, { modAmount (0), -0.5f } } },

            { "Film Archive", "Experimental", {
                { routingMode, 1 },
                { mediaOn, 1 }, { mediaWow, 0.6f }, { mediaDrift, 0.6f }, { mediaMechanical, 0.6f }, { mediaDropout, 0.3f },
                { mediaNoise, 0.4f }, { mediaMix, 1.0f },
                { lossOn, 1 }, { lossBits, 10 }, { lossRate, 11000 }, { lossMix, 0.3f } } },

            { "Split Worlds", "Experimental", {
                { routingMode, 2 }, { routingSplit, 600 },
                { routeSlot (0), Media }, { routeSlot (1), Loss }, { routeSlot (2), Capture },
                { routeSlot (3), Grain }, { routeSlot (4), Time }, { routeSlot (5), Loop },
                { mediaOn, 1 }, { mediaSaturation, 0.6f }, { grainOn, 1 }, { grainPitch, 12 }, { grainWet, 0.6f },
                { timeOn, 1 }, { timeMix, 0.4f } } },

            { "Feedback Garden", "Experimental", {
                { routingMode, 3 }, { routingFeedback, 0.55f },
                { grainOn, 1 }, { grainWet, 0.5f }, { timeOn, 1 }, { timeMix, 0.3f },
                { modSource (0), 1 }, { modDest (0), 1 }, { modAmount (0), 0.4f },
                { modSource (1), 10 }, { modDest (1), 20 }, { modAmount (1), 0.15f } } },

            // Motion 1 as an ENVELOPE: every note opens the lo-fi filter, then it closes again
            { "Envelope Codec", "Lo-Fi", {
                { lossOn, 1 }, { lossBits, 9 }, { lossRate, 14000 }, { lossFilter, 900 }, { lossMix, 0.9f },
                { motion (0, mShape), 7 }, { motion (0, mRate), 2.5f }, { motion (0, mDepth), 1.0f }, { motion (0, mSmooth), 0.05f },
                { modSource (0), 1 }, { modDest (0), 12 }, { modAmount (0), 0.7f } } },

            // grain size and delay feedback breathe with each phrase
            { "Breathing Grains", "Texture", {
                { grainOn, 1 }, { grainSize, 160 }, { grainDensity, 24 }, { grainSpread, 0.6f }, { grainWet, 0.6f },
                { timeOn, 1 }, { timeTime, 520 }, { timeFeedback, 0.45f }, { timeMix, 0.3f }, { timeDiffusion, 0.5f },
                { motion (0, mShape), 7 }, { motion (0, mRate), 0.6f }, { motion (0, mDepth), 1.0f },
                { modSource (0), 1 }, { modDest (0), 2 }, { modAmount (0), 0.5f },
                { modSource (1), 1 }, { modDest (1), 21 }, { modAmount (1), 0.3f } } },

            // play, then press CAPTURE (or HOLD) to freeze a fragment into a tape pad
            { "Capture Pad", "Ambient", {
                { captureOn, 1 }, { captureThreshold, 0 }, { captureLength, 900 }, { captureSwell, 1200 },
                { captureDecay, 6000 }, { captureMix, 0.8f },
                { mediaOn, 1 }, { mediaWow, 0.35f }, { mediaFlutter, 0.2f }, { mediaSaturation, 0.35f }, { mediaMix, 0.8f },
                { timeOn, 1 }, { timeTime, 700 }, { timeFeedback, 0.55f }, { timeDiffusion, 0.8f }, { timeMix, 0.35f } } },
        };
        return list;
    }
}
