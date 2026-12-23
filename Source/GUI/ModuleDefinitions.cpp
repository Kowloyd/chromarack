#include "ModuleDefinitions.h"
#include "../Parameters/ParameterIDs.h"

namespace chroma
{
const std::vector<ModuleDef>& moduleDefinitions()
{
    using namespace ids;
    using T = ControlType;
    using S = KnobStyle;

    static const std::vector<ModuleDef> defs
    {
        { 0, "01", "CHROMA", "GRAIN", "GRN", grainOn, grainWet,
          { { { grainPosition, "POSITION", T::KnobLarge, S::Cream }, { grainSize, "SIZE", T::KnobLarge, S::Cream } },
            { { grainDensity, "DENSITY", T::KnobMedium, S::Black }, { grainTexture, "TEXTURE", T::KnobMedium, S::Black }, { grainPitch, "PITCH", T::KnobMedium, S::Black } },
            { { grainSpread, "SPREAD", T::KnobSmall, S::Metal }, { grainFeedback, "FEEDBACK", T::KnobSmall, S::Metal }, { grainWet, "WET", T::KnobSmall, S::Metal } } },
          { { grainFreeze, "FREEZE", T::Button } },
          Motif::Grain, "granular texture engine" },

        { 1, "02", "CHROMA", "CAPTURE", "CPT", captureOn, captureMix,
          { { { captureThreshold, "THRESHOLD", T::KnobLarge, S::Black }, { captureLength, "LENGTH", T::KnobLarge, S::Black } },
            { { captureSensitivity, "SENSE", T::KnobMedium, S::Cream }, { captureAttack, "ATTACK", T::KnobMedium, S::Cream }, { captureRelease, "RELEASE", T::KnobMedium, S::Cream } },
            { { captureSwell, "SWELL", T::KnobSmall, S::Metal }, { captureDecay, "DECAY", T::KnobSmall, S::Metal }, { capturePitch, "PITCH", T::KnobSmall, S::Metal }, { captureMix, "MIX", T::KnobSmall, S::Metal } } },
          { { captureTrigger, "CAPTURE", T::MomentaryButton }, { captureHold, "HOLD", T::Button } },
          Motif::Capture, "transient capture & sustain" },

        { 2, "03", "CHROMA", "LOSS", "LSS", lossOn, lossMix,
          { { { lossBits, "BIT DEPTH", T::KnobLarge, S::Cream }, { lossRate, "SAMPLE RATE", T::KnobLarge, S::Cream } },
            { { lossJitter, "JITTER", T::KnobMedium, S::Black }, { lossDropout, "DROPOUT", T::KnobMedium, S::Black }, { lossError, "ERROR", T::KnobMedium, S::Black } },
            { { lossFilter, "FILTER", T::KnobSmall, S::Metal }, { lossDiffusion, "DIFFUSE", T::KnobSmall, S::Metal }, { lossNoise, "NOISE", T::KnobSmall, S::Metal }, { lossMix, "MIX", T::KnobSmall, S::Metal } } },
          {},
          Motif::Loss, "digital degradation" },

        { 3, "04", "CHROMA", "MEDIA", "MDA", mediaOn, mediaMix,
          { { { mediaWow, "WOW", T::KnobLarge, S::Cream }, { mediaFlutter, "FLUTTER", T::KnobLarge, S::Cream } },
            { { mediaDrift, "DRIFT", T::KnobMedium, S::Black }, { mediaSaturation, "SATURATE", T::KnobMedium, S::Black }, { mediaHeadBump, "HEAD BUMP", T::KnobMedium, S::Black } },
            { { mediaBandwidth, "BANDWIDTH", T::KnobSmall, S::Metal }, { mediaNoise, "NOISE", T::KnobSmall, S::Metal }, { mediaDropout, "DROPOUT", T::KnobSmall, S::Metal } },
            { { mediaMechanical, "MECHANICAL", T::KnobSmall, S::Metal }, { mediaMix, "MIX", T::KnobSmall, S::Metal } } },
          {},
          Motif::Media, "worn tape transport" },

        { 4, "05", "CHROMA", "LOOP", "LP", loopOn, loopMix,
          { { { loopLength, "LENGTH", T::KnobLarge, S::Cream }, { loopFeedback, "FEEDBACK", T::KnobLarge, S::Cream } },
            { { loopPitch, "PITCH", T::KnobMedium, S::Black }, { loopStability, "STABILITY", T::KnobMedium, S::Black }, { loopModulation, "MOD", T::KnobMedium, S::Black } },
            { { loopMix, "MIX", T::KnobSmall, S::Metal } } },
          { { loopRecord, "REC", T::Button }, { loopOverdub, "DUB", T::Button }, { loopPlay, "PLAY", T::Button }, { loopReverse, "REV", T::Button } },
          Motif::Loop, "varispeed recorder" },

        { 5, "06", "CHROMA", "TIME", "TME", timeOn, timeMix,
          { { { timeTime, "TIME", T::KnobLarge, S::Metal }, { timeFeedback, "FEEDBACK", T::KnobLarge, S::Metal } },
            { { timeMix, "MIX", T::KnobMedium, S::Cream }, { timeTone, "TONE", T::KnobMedium, S::Black }, { timeModulation, "MOD", T::KnobMedium, S::Black } },
            { { timeWidth, "WIDTH", T::KnobSmall, S::Black }, { timeDiffusion, "DIFFUSE", T::KnobSmall, S::Black }, { timePitch, "PITCH", T::KnobSmall, S::Black }, { timeSaturation, "DRIVE", T::KnobSmall, S::Black } } },
          { { timeSync, "SYNC", T::Toggle } },
          Motif::Time, "precision delay" },
    };
    return defs;
}
}
