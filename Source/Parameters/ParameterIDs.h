#pragma once
#include <juce_core/juce_core.h>

// =============================================================================
//  CHROMA RACK — stable parameter IDs
//  These strings are the contract with DAW automation, presets and MIDI Learn.
//  If your existing project uses different IDs, change them HERE only — every
//  DSP and GUI class refers to these constants, never to string literals.
// =============================================================================
namespace chroma::ids
{
    // ---- Module 01 — CHROMA GRAIN ------------------------------------------
    inline constexpr const char* grainOn        = "grain_on";
    inline constexpr const char* grainPosition  = "grain_position";
    inline constexpr const char* grainSize      = "grain_size";
    inline constexpr const char* grainDensity   = "grain_density";
    inline constexpr const char* grainTexture   = "grain_texture";
    inline constexpr const char* grainPitch     = "grain_pitch";
    inline constexpr const char* grainSpread    = "grain_spread";
    inline constexpr const char* grainFeedback  = "grain_feedback";
    inline constexpr const char* grainFreeze    = "grain_freeze";
    inline constexpr const char* grainWet       = "grain_wet";

    // ---- Module 02 — CHROMA CAPTURE ----------------------------------------
    inline constexpr const char* captureOn          = "capture_on";
    inline constexpr const char* captureSensitivity = "capture_sensitivity";
    inline constexpr const char* captureThreshold   = "capture_threshold";
    inline constexpr const char* captureAttack      = "capture_attack";
    inline constexpr const char* captureRelease     = "capture_release";
    inline constexpr const char* captureLength      = "capture_length";
    inline constexpr const char* captureHold        = "capture_hold";
    inline constexpr const char* captureTrigger     = "capture_trigger";
    inline constexpr const char* captureSwell       = "capture_swell";
    inline constexpr const char* captureDecay       = "capture_decay";
    inline constexpr const char* capturePitch       = "capture_pitch";
    inline constexpr const char* captureMix         = "capture_mix";

    // ---- Module 03 — CHROMA LOSS -------------------------------------------
    inline constexpr const char* lossOn        = "loss_on";
    inline constexpr const char* lossBits      = "loss_bits";
    inline constexpr const char* lossRate      = "loss_rate";
    inline constexpr const char* lossJitter    = "loss_jitter";
    inline constexpr const char* lossDropout   = "loss_dropout";
    inline constexpr const char* lossError     = "loss_error";
    inline constexpr const char* lossFilter    = "loss_filter";
    inline constexpr const char* lossDiffusion = "loss_diffusion";
    inline constexpr const char* lossNoise     = "loss_noise";
    inline constexpr const char* lossMix       = "loss_mix";

    // ---- Module 04 — CHROMA MEDIA ------------------------------------------
    inline constexpr const char* mediaOn         = "media_on";
    inline constexpr const char* mediaWow        = "media_wow";
    inline constexpr const char* mediaFlutter    = "media_flutter";
    inline constexpr const char* mediaDrift      = "media_drift";
    inline constexpr const char* mediaSaturation = "media_saturation";
    inline constexpr const char* mediaHeadBump   = "media_headbump";
    inline constexpr const char* mediaNoise      = "media_noise";
    inline constexpr const char* mediaDropout    = "media_dropout";
    inline constexpr const char* mediaBandwidth  = "media_bandwidth";
    inline constexpr const char* mediaMechanical = "media_mechanical";
    inline constexpr const char* mediaMix        = "media_mix";

    // ---- Module 05 — CHROMA LOOP -------------------------------------------
    inline constexpr const char* loopOn         = "loop_on";
    inline constexpr const char* loopRecord     = "loop_record";
    inline constexpr const char* loopOverdub    = "loop_overdub";
    inline constexpr const char* loopPlay       = "loop_play";
    inline constexpr const char* loopLength     = "loop_length";
    inline constexpr const char* loopFeedback   = "loop_feedback";
    inline constexpr const char* loopReverse    = "loop_reverse";
    inline constexpr const char* loopPitch      = "loop_pitch";
    inline constexpr const char* loopStability  = "loop_stability";
    inline constexpr const char* loopModulation = "loop_modulation";
    inline constexpr const char* loopMix        = "loop_mix";

    // ---- Module 06 — CHROMA TIME -------------------------------------------
    inline constexpr const char* timeOn         = "time_on";
    inline constexpr const char* timeTime       = "time_time";
    inline constexpr const char* timeFeedback   = "time_feedback";
    inline constexpr const char* timeMix        = "time_mix";
    inline constexpr const char* timeTone       = "time_tone";
    inline constexpr const char* timeModulation = "time_mod";
    inline constexpr const char* timeWidth      = "time_width";
    inline constexpr const char* timeDiffusion  = "time_diffusion";
    inline constexpr const char* timePitch      = "time_pitch";
    inline constexpr const char* timeSaturation = "time_saturation";
    inline constexpr const char* timeSync       = "time_sync";

    // ---- Global / master ---------------------------------------------------
    inline constexpr const char* inGain       = "in_gain";
    inline constexpr const char* outGain      = "out_gain";
    inline constexpr const char* masterMix    = "master_mix";
    inline constexpr const char* masterWidth  = "master_width";
    inline constexpr const char* limiter      = "master_limiter";
    inline constexpr const char* bypass       = "master_bypass";

    // ---- Routing -----------------------------------------------------------
    inline constexpr const char* routingMode     = "routing_mode";
    inline constexpr const char* routingSplit    = "routing_split";
    inline constexpr const char* routingFeedback = "routing_feedback";
    inline juce::String routeSlot (int slot)  { return "route_slot" + juce::String (slot + 1); }

    // ---- Scenes ------------------------------------------------------------
    inline constexpr const char* sceneMorph = "scene_morph";
    inline constexpr const char* sceneGlide = "scene_glide";

    // ---- Motion Designer (8 channels) --------------------------------------
    inline juce::String motion (int channel, const char* suffix)
    {
        return "motion" + juce::String (channel + 1) + "_" + suffix;
    }
    inline constexpr const char* mRate      = "rate";
    inline constexpr const char* mDepth     = "depth";
    inline constexpr const char* mPhase     = "phase";
    inline constexpr const char* mOffset    = "offset";
    inline constexpr const char* mDirection = "direction";
    inline constexpr const char* mShape     = "shape";
    inline constexpr const char* mCurve     = "curve";
    inline constexpr const char* mSmooth    = "smooth";
    inline constexpr const char* mSync      = "sync";

    // ---- Modulation matrix (8 slots) ---------------------------------------
    inline juce::String modSource (int slot) { return "mod" + juce::String (slot + 1) + "_src"; }
    inline juce::String modDest   (int slot) { return "mod" + juce::String (slot + 1) + "_dst"; }
    inline juce::String modAmount (int slot) { return "mod" + juce::String (slot + 1) + "_amt"; }
    inline juce::String modEnabled (int slot) { return "mod" + juce::String (slot + 1) + "_on"; }

    inline constexpr int numModules       = 6;
    inline constexpr int numMotionChannels = 8;
    inline constexpr int numModSlots       = 8;
}

namespace chroma
{
    enum ModuleIndex : int { Grain = 0, Capture, Loss, Media, Loop, Time };

    inline const juce::StringArray& moduleNames()
    {
        static const juce::StringArray names { "Grain", "Capture", "Loss", "Media", "Loop", "Time" };
        return names;
    }

    inline const juce::StringArray& routingModeNames()
    {
        static const juce::StringArray names { "Serial", "Parallel", "Frequency Split", "Feedback Matrix" };
        return names;
    }

    enum class RoutingMode : int { Serial = 0, Parallel, FrequencySplit, FeedbackMatrix };
}
