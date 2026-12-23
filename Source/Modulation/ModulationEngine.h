#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "../Parameters/ModTargets.h"
#include "../DSP/DspUtils.h"

namespace chroma
{
    struct HostTiming
    {
        double bpm = 120.0;
        double ppq = 0.0;
        bool playing = false;
        bool ppqValid = false;
    };

    // Eight Motion channels + envelope follower + random → modulation matrix.
    // Runs at control rate (once per 64-sample chunk) on the audio thread.
    class ModulationEngine
    {
    public:
        static constexpr int numChannels = 8;
        static constexpr int curveSize   = 64;
        using Curve = std::array<float, curveSize>;

        enum Shape { ShapeCurve = 0, ShapeSine, ShapeTriangle, ShapeRamp, ShapeSquare, ShapeRandom, ShapeSteps, ShapeEnvelope };
        enum Direction { Forward = 0, Reverse, PingPong };

        void attach (juce::AudioProcessorValueTreeState& state);
        void prepare (double sampleRate);
        void reset();

        // Thread-safe: may be called from the message thread at any time.
        void setCurve (int channel, const Curve& curve);

        // Audio thread.
        void process (float inputPeak, int numSamples, const HostTiming& timing);
        float getTargetOffset (ModTarget t) const noexcept { return offsets[(size_t) t]; }

        // GUI telemetry (lock-free reads).
        float getChannelValue (int ch) const noexcept   { return uiValue[(size_t) ch].load (std::memory_order_relaxed); }
        float getChannelPhase (int ch) const noexcept   { return uiPhase[(size_t) ch].load (std::memory_order_relaxed); }
        float getSourceValue (int src) const noexcept   { return uiSource[(size_t) juce::jlimit (0, numModSources - 1, src)].load (std::memory_order_relaxed); }
        float getTargetOffsetUi (int t) const noexcept  { return uiOffset[(size_t) juce::jlimit (0, numModTargets - 1, t)].load (std::memory_order_relaxed); }

        // Shared with the Motion Designer display so the drawing matches the engine exactly.
        static float warpPhase (float p, float curve) noexcept;
        static float evaluateShape (int shape, float phase, const Curve& table, float randomValue) noexcept;
        static Curve defaultCurve (int channel);

    private:
        struct Channel
        {
            std::atomic<float>* rate = nullptr; std::atomic<float>* depth = nullptr; std::atomic<float>* phase = nullptr;
            std::atomic<float>* offset = nullptr; std::atomic<float>* direction = nullptr; std::atomic<float>* shape = nullptr;
            std::atomic<float>* curve = nullptr; std::atomic<float>* smooth = nullptr; std::atomic<float>* sync = nullptr;
            juce::RangedAudioParameter* rateParam = nullptr;
            double ph = 0.0;
            float randomValue = 0.5f, smoothed = 0.0f;
            bool envelopeDone = true;
        };

        struct Slot { std::atomic<float>* src = nullptr; std::atomic<float>* dst = nullptr; std::atomic<float>* amt = nullptr; std::atomic<float>* on = nullptr; };

        std::array<Channel, numChannels> channels;
        std::array<Slot, 8> slots;
        std::array<Curve, numChannels> activeCurves {}, pendingCurves {};
        std::array<bool, numChannels> pendingDirty {};
        juce::SpinLock curveLock;

        std::array<float, numModTargets> offsets {};
        std::array<float, numModSources> sources {};

        double sampleRate = 48000.0;
        float envValue = 0.0f, randomValue = 0.0f, randomTarget = 0.0f, randomTimer = 0.0f;
        float onsetReference = 0.0f;
        bool onsetArmed = true;
        dsp::Rng rng { 0xC0FFEEu };

        std::array<std::atomic<float>, numChannels> uiValue {}, uiPhase {};
        std::array<std::atomic<float>, numModSources> uiSource {};
        std::array<std::atomic<float>, numModTargets> uiOffset {};
    };
}
