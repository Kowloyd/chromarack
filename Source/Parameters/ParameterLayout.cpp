#include "ParameterLayout.h"
#include "ParameterIDs.h"
#include "ModTargets.h"

namespace chroma
{
namespace
{
    using Layout  = juce::AudioProcessorValueTreeState::ParameterLayout;
    using Float   = juce::AudioParameterFloat;
    using Bool    = juce::AudioParameterBool;
    using Choice  = juce::AudioParameterChoice;
    using Fmt     = std::function<juce::String (float, int)>;

    constexpr int version = 1;

    // ---- value formatting ---------------------------------------------------
    const Fmt pct      = [] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; };
    const Fmt pctBi    = [] (float v, int) { auto i = juce::roundToInt (v * 100.0f); return (i > 0 ? "+" : "") + juce::String (i) + "%"; };
    const Fmt ms       = [] (float v, int) { return v < 1000.0f ? juce::String (v, v < 10.0f ? 1 : 0) + " ms"
                                                                : juce::String (v / 1000.0f, 2) + " s"; };
    const Fmt semis    = [] (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " st"; };
    const Fmt hz       = [] (float v, int) { return v >= 1000.0f ? juce::String (v / 1000.0f, 1) + " kHz"
                                                                 : juce::String (juce::roundToInt (v)) + " Hz"; };
    const Fmt lfoHz    = [] (float v, int) { return juce::String (v, v < 1.0f ? 2 : 1) + " Hz"; };
    const Fmt db       = [] (float v, int) { return (v > 0.0f ? "+" : "") + juce::String (v, 1) + " dB"; };
    const Fmt bits     = [] (float v, int) { return juce::String (v, 1) + " bit"; };
    const Fmt perSec   = [] (float v, int) { return juce::String (v, 1) + " /s"; };
    const Fmt degrees  = [] (float v, int) { return juce::String (juce::roundToInt (v * 360.0f)) + juce::String (juce::CharPointer_UTF8 ("\xc2\xb0")); };
    const Fmt tilt     = [] (float v, int) { if (std::abs (v) < 0.02f) return juce::String ("Flat");
                                             return juce::String (v < 0 ? "Dark " : "Bright ") + juce::String (juce::roundToInt (std::abs (v) * 100.0f)); };

    juce::NormalisableRange<float> range (float lo, float hi, float centre = -1.0f, float step = 0.0f)
    {
        juce::NormalisableRange<float> r (lo, hi, step);
        if (centre > lo && centre < hi)
            r.setSkewForCentre (centre);
        return r;
    }

    void addFloat (Layout& l, const juce::String& id, const juce::String& name,
                   juce::NormalisableRange<float> r, float def, const Fmt& fmt)
    {
        l.add (std::make_unique<Float> (juce::ParameterID { id, version }, name, r, def,
                                        juce::AudioParameterFloatAttributes().withStringFromValueFunction (fmt)));
    }

    void addBool (Layout& l, const juce::String& id, const juce::String& name, bool def)
    {
        l.add (std::make_unique<Bool> (juce::ParameterID { id, version }, name, def));
    }

    void addChoice (Layout& l, const juce::String& id, const juce::String& name,
                    const juce::StringArray& items, int def)
    {
        l.add (std::make_unique<Choice> (juce::ParameterID { id, version }, name, items, def));
    }
}

const std::vector<SyncDivision>& syncDivisions()
{
    static const std::vector<SyncDivision> d
    {
        { "8 bar", 32.0 }, { "4 bar", 16.0 }, { "2 bar", 8.0 }, { "1 bar", 4.0 },
        { "1/2", 2.0 },    { "1/4.", 1.5 },   { "1/4", 1.0 },   { "1/8.", 0.75 },
        { "1/4T", 2.0 / 3.0 }, { "1/8", 0.5 }, { "1/8T", 1.0 / 3.0 }, { "1/16", 0.25 },
        { "1/32", 0.125 }
    };
    return d;
}

int syncDivisionIndexFromNormalised (float n)
{
    const auto count = (int) syncDivisions().size();
    return juce::jlimit (0, count - 1, (int) std::floor (juce::jlimit (0.0f, 0.9999f, n) * (float) count));
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace ids;
    Layout l;

    // ---- 01 GRAIN -----------------------------------------------------------
    addBool  (l, grainOn,       "Grain On", false);
    addFloat (l, grainPosition, "Grain Position", range (0, 1),            0.25f, pct);
    addFloat (l, grainSize,     "Grain Size",     range (10, 500, 100),    120.0f, ms);
    addFloat (l, grainDensity,  "Grain Density",  range (1, 80, 15),       12.0f, perSec);
    addFloat (l, grainTexture,  "Grain Texture",  range (0, 1),            0.3f, pct);
    addFloat (l, grainPitch,    "Grain Pitch",    range (-24, 24),         0.0f, semis);
    addFloat (l, grainSpread,   "Grain Spread",   range (0, 1),            0.35f, pct);
    addFloat (l, grainFeedback, "Grain Feedback", range (0, 0.95f),        0.2f, pct);
    addBool  (l, grainFreeze,   "Grain Freeze", false);
    addFloat (l, grainWet,      "Grain Wet",      range (0, 1),            0.5f, pct);

    // ---- 02 CAPTURE ---------------------------------------------------------
    addBool  (l, captureOn,          "Capture On", false);
    addFloat (l, captureSensitivity, "Capture Sensitivity", range (0, 1),           0.5f, pct);
    addFloat (l, captureThreshold,   "Capture Threshold",   range (-60, 0),         -24.0f, db);
    addFloat (l, captureAttack,      "Capture Attack",      range (1, 200, 20),     10.0f, ms);
    addFloat (l, captureRelease,     "Capture Release",     range (10, 2000, 200),  250.0f, ms);
    addFloat (l, captureLength,      "Capture Length",      range (50, 2000, 400),  400.0f, ms);
    addBool  (l, captureHold,        "Capture Hold", false);
    addBool  (l, captureTrigger,     "Capture Trigger", false);
    addFloat (l, captureSwell,       "Capture Swell",       range (0, 3000, 400),   300.0f, ms);
    addFloat (l, captureDecay,       "Capture Decay",       range (50, 8000, 1200), 1500.0f, ms);
    addFloat (l, capturePitch,       "Capture Pitch",       range (-24, 24),        0.0f, semis);
    addFloat (l, captureMix,         "Capture Mix",         range (0, 1),           0.5f, pct);

    // ---- 03 LOSS ------------------------------------------------------------
    addBool  (l, lossOn,        "Loss On", false);
    addFloat (l, lossBits,      "Loss Bit Depth",   range (1, 16),              10.0f, bits);
    addFloat (l, lossRate,      "Loss Sample Rate", range (500, 48000, 8000),   16000.0f, hz);
    addFloat (l, lossJitter,    "Loss Jitter",      range (0, 1),               0.1f, pct);
    addFloat (l, lossDropout,   "Loss Dropout",     range (0, 1),               0.0f, pct);
    addFloat (l, lossError,     "Loss Error",       range (0, 1),               0.05f, pct);
    addFloat (l, lossFilter,    "Loss Filter",      range (200, 20000, 3000),   9000.0f, hz);
    addFloat (l, lossDiffusion, "Loss Diffusion",   range (0, 1),               0.2f, pct);
    addFloat (l, lossNoise,     "Loss Noise",       range (0, 1),               0.1f, pct);
    addFloat (l, lossMix,       "Loss Mix",         range (0, 1),               0.5f, pct);

    // ---- 04 MEDIA -----------------------------------------------------------
    addBool  (l, mediaOn,         "Media On", true);
    addFloat (l, mediaWow,        "Media Wow",        range (0, 1),             0.25f, pct);
    addFloat (l, mediaFlutter,    "Media Flutter",    range (0, 1),             0.2f, pct);
    addFloat (l, mediaDrift,      "Media Drift",      range (0, 1),             0.15f, pct);
    addFloat (l, mediaSaturation, "Media Saturation", range (0, 1),             0.3f, pct);
    addFloat (l, mediaHeadBump,   "Media Head Bump",  range (0, 1),             0.3f, pct);
    addFloat (l, mediaNoise,      "Media Noise",      range (0, 1),             0.15f, pct);
    addFloat (l, mediaDropout,    "Media Dropout",    range (0, 1),             0.0f, pct);
    addFloat (l, mediaBandwidth,  "Media Bandwidth",  range (1000, 20000, 5000), 9000.0f, hz);
    addFloat (l, mediaMechanical, "Media Mechanical", range (0, 1),             0.1f, pct);
    addFloat (l, mediaMix,        "Media Mix",        range (0, 1),             0.6f, pct);

    // ---- 05 LOOP ------------------------------------------------------------
    addBool  (l, loopOn,         "Loop On", false);
    addBool  (l, loopRecord,     "Loop Record", false);
    addBool  (l, loopOverdub,    "Loop Overdub", false);
    addBool  (l, loopPlay,       "Loop Playback", true);
    addFloat (l, loopLength,     "Loop Length",     range (0.05f, 1),  1.0f, pct);
    addFloat (l, loopFeedback,   "Loop Feedback",   range (0, 1),      0.9f, pct);
    addBool  (l, loopReverse,    "Loop Reverse", false);
    addFloat (l, loopPitch,      "Loop Pitch",      range (-12, 12),   0.0f, semis);
    addFloat (l, loopStability,  "Loop Stability",  range (0, 1),      0.85f, pct);
    addFloat (l, loopModulation, "Loop Modulation", range (0, 1),      0.1f, pct);
    addFloat (l, loopMix,        "Loop Mix",        range (0, 1),      0.5f, pct);

    // ---- 06 TIME ------------------------------------------------------------
    addBool  (l, timeOn,         "Time On", true);
    addFloat (l, timeTime,       "Delay Time",       range (1, 2000, 300), 380.0f, ms);
    addFloat (l, timeFeedback,   "Delay Feedback",   range (0, 0.98f),     0.45f, pct);
    addFloat (l, timeMix,        "Delay Mix",        range (0, 1),         0.35f, pct);
    addFloat (l, timeTone,       "Delay Tone",       range (-1, 1),        0.0f, tilt);
    addFloat (l, timeModulation, "Delay Modulation", range (0, 1),         0.15f, pct);
    addFloat (l, timeWidth,      "Delay Width",      range (0, 1),         0.3f, pct);
    addFloat (l, timeDiffusion,  "Delay Diffusion",  range (0, 1),         0.2f, pct);
    addFloat (l, timePitch,      "Delay Pitch",      range (-12, 12),      0.0f, semis);
    addFloat (l, timeSaturation, "Delay Saturation", range (0, 1),         0.2f, pct);
    addBool  (l, timeSync,       "Delay Sync", false);

    // ---- MASTER -------------------------------------------------------------
    addFloat (l, inGain,      "Input Gain",   range (-24, 24), 0.0f, db);
    addFloat (l, outGain,     "Output Gain",  range (-24, 24), 0.0f, db);
    addFloat (l, masterMix,   "Master Mix",   range (0, 1),    1.0f, pct);
    addFloat (l, masterWidth, "Stereo Width", range (0, 2),    1.0f, pct);
    addBool  (l, limiter,     "Output Limiter", true);
    addBool  (l, bypass,      "Master Bypass", false);

    // ---- ROUTING ------------------------------------------------------------
    addChoice (l, routingMode, "Routing Mode", routingModeNames(), 0);
    addFloat  (l, routingSplit,    "Split Frequency",   range (80, 8000, 800), 800.0f, hz);
    addFloat  (l, routingFeedback, "Matrix Feedback",   range (0, 0.9f),       0.3f, pct);
    for (int s = 0; s < numModules; ++s)
        addChoice (l, routeSlot (s), "Route Slot " + juce::String (s + 1), moduleNames(), s);

    // ---- SCENES -------------------------------------------------------------
    addFloat (l, sceneMorph, "Scene Morph", range (0, 1),          0.0f, pct);
    addFloat (l, sceneGlide, "Scene Glide", range (0, 4000, 600),  400.0f, ms);

    // ---- MOTION DESIGNER ----------------------------------------------------
    const juce::StringArray directions { "Forward", "Reverse", "Ping-Pong" };
    const juce::StringArray shapes     { "Curve", "Sine", "Triangle", "Ramp", "Square", "Random", "Steps", "Envelope" };
    for (int c = 0; c < numMotionChannels; ++c)
    {
        const auto n = "Motion " + juce::String (c + 1) + " ";
        addFloat  (l, motion (c, mRate),   n + "Rate",      range (0.01f, 20, 1), 0.25f * (float) (c + 1), lfoHz);
        addFloat  (l, motion (c, mDepth),  n + "Depth",     range (0, 1),         0.5f, pct);
        addFloat  (l, motion (c, mPhase),  n + "Phase",     range (0, 1),         0.0f, degrees);
        addFloat  (l, motion (c, mOffset), n + "Offset",    range (-1, 1),        0.0f, pctBi);
        addChoice (l, motion (c, mDirection), n + "Direction", directions, 0);
        addChoice (l, motion (c, mShape),  n + "Shape",     shapes, c == 0 ? 0 : 1);
        addFloat  (l, motion (c, mCurve),  n + "Curve",     range (-1, 1),        0.0f, pctBi);
        addFloat  (l, motion (c, mSmooth), n + "Smoothing", range (0, 1),         0.1f, pct);
        addBool   (l, motion (c, mSync),   n + "Sync", false);
    }

    // ---- MOD MATRIX ---------------------------------------------------------
    for (int s = 0; s < numModSlots; ++s)
    {
        const auto n = "Mod " + juce::String (s + 1) + " ";
        addChoice (l, modSource (s), n + "Source",      modSourceNames(), 0);
        addChoice (l, modDest (s),   n + "Destination", modTargetNames(), 0);
        addFloat  (l, modAmount (s), n + "Amount",      range (-1, 1), 0.0f, pctBi);
        addBool   (l, modEnabled (s), n + "Active", true);
    }

    return l;
}
}
