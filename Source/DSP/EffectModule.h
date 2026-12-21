#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DspUtils.h"
#include "../Modulation/ModulationEngine.h"

namespace chroma
{
    // Reads a parameter on the audio thread, adding matrix modulation in the
    // normalised domain so modulation always respects the parameter's skew.
    class ModParam
    {
    public:
        void attach (juce::AudioProcessorValueTreeState& s, const juce::String& id)
        {
            raw    = s.getRawParameterValue (id);
            param  = s.getParameter (id);
            target = modTargetForParam (id);
            jassert (raw != nullptr && param != nullptr);
        }

        float get (const ModulationEngine& m) const noexcept
        {
            const float v = raw->load (std::memory_order_relaxed);
            if (target == ModTarget::None) return v;
            const float off = m.getTargetOffset (target);
            if (std::abs (off) < 1.0e-6f) return v;
            return param->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, param->convertTo0to1 (v) + off));
        }

        float plain() const noexcept { return raw->load (std::memory_order_relaxed); }
        bool  on() const noexcept    { return raw->load (std::memory_order_relaxed) > 0.5f; }

    private:
        std::atomic<float>* raw = nullptr;
        juce::RangedAudioParameter* param = nullptr;
        ModTarget target = ModTarget::None;
    };

    // ---------------------------------------------------------------------------
    //  Base class for the six rack modules.
    //  Handles engine on/off (click-free), wet/dry mix and the activity LED.
    //  Subclasses only implement processModule(), which must write a 100 % wet
    //  signal in place. To drop in your existing DSP, derive from this class and
    //  call your engine inside processModule().
    // ---------------------------------------------------------------------------
    class EffectModule
    {
    public:
        virtual ~EffectModule() = default;

        virtual void attach (juce::AudioProcessorValueTreeState& s) = 0;

        void prepare (double sr, int maxBlock)
        {
            sampleRate = sr;
            dryL.assign ((size_t) maxBlock, 0.0f);
            dryR.assign ((size_t) maxBlock, 0.0f);
            enable.reset (sr, 0.025);
            mixSmooth.reset (sr, 0.04);
            enable.setCurrentAndTargetValue (onParam.on() ? 1.0f : 0.0f);
            mixSmooth.setCurrentAndTargetValue (mixParam.plain());
            prepareModule (sr, maxBlock);
        }

        void reset() { resetModule(); }

        void process (float* L, float* R, int n, const ModulationEngine& mod)
        {
            const bool isOn = onParam.on();
            enabled.store (isOn, std::memory_order_relaxed);
            enable.setTargetValue (isOn ? 1.0f : 0.0f);
            mixSmooth.setTargetValue (mixParam.get (mod));

            if (! isOn && ! enable.isSmoothing())
            {
                if (running && resetsWhenDisabled()) resetModule();
                running = false;
                activity.store (0.0f, std::memory_order_relaxed);
                return;                                   // true pass-through
            }
            running = true;

            std::copy (L, L + n, dryL.begin());
            std::copy (R, R + n, dryR.begin());

            processModule (L, R, n, mod);

            float peak = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                const float g = enable.getNextValue() * mixSmooth.getNextValue();
                peak = std::max (peak, std::max (std::abs (L[i]), std::abs (R[i])));
                L[i] = dryL[(size_t) i] + g * (L[i] - dryL[(size_t) i]);
                R[i] = dryR[(size_t) i] + g * (R[i] - dryR[(size_t) i]);
            }
            activity.store (std::max (peak, activity.load (std::memory_order_relaxed) * 0.92f), std::memory_order_relaxed);
        }

        bool  isEnabled() const noexcept    { return enabled.load (std::memory_order_relaxed); }
        float getActivity() const noexcept  { return activity.load (std::memory_order_relaxed); }

    protected:
        virtual void prepareModule (double sr, int maxBlock) = 0;
        virtual void resetModule() = 0;
        virtual void processModule (float* L, float* R, int n, const ModulationEngine& mod) = 0;
        virtual bool resetsWhenDisabled() const { return true; }

        ModParam onParam, mixParam;
        double sampleRate = 48000.0;
        float sr() const noexcept { return (float) sampleRate; }

    private:
        std::vector<float> dryL, dryR;
        juce::SmoothedValue<float> enable, mixSmooth;
        bool running = false;
        std::atomic<bool> enabled { false };
        std::atomic<float> activity { 0.0f };
    };
}
