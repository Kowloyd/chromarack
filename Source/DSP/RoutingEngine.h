#pragma once
#include "EffectModule.h"
#include "../Parameters/ParameterIDs.h"
#include <array>

namespace chroma
{
    // Connects the six modules according to routing_mode + route_slot1..6.
    //  Serial          : IN → slot1 → … → slot6 → OUT
    //  Parallel        : every module fed from IN, deltas summed
    //  Frequency Split : LR4 crossover; slots 1–3 on LOW band, 4–6 on HIGH band
    //  Feedback Matrix : serial chain with the output fed back to the input
    class RoutingEngine
    {
    public:
        using ModuleArray = std::array<EffectModule*, ids::numModules>;

        void attach (juce::AudioProcessorValueTreeState& s, ModuleArray modules);
        void prepare (double sampleRate, int maxBlock);
        void reset();
        void process (float* L, float* R, int n, const ModulationEngine& mod);

        // Effective processing order (duplicates in automation are repaired).
        std::array<int, ids::numModules> currentOrder() const noexcept;

    private:
        struct Crossover
        {
            dsp::Svf lp1, lp2, hp1, hp2;
            void set (float hz, float sr) { lp1.set (hz, 0.7071f, sr); lp2.set (hz, 0.7071f, sr); hp1.set (hz, 0.7071f, sr); hp2.set (hz, 0.7071f, sr); }
            void reset() { lp1.reset(); lp2.reset(); hp1.reset(); hp2.reset(); }
        };

        ModuleArray modules {};
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* split = nullptr;
        std::atomic<float>* feedback = nullptr;
        std::array<std::atomic<float>*, ids::numModules> slots {};

        std::vector<float> dryL, dryR, tmpL, tmpR, accL, accR, lowL, lowR, fbL, fbR;
        std::array<Crossover, 2> xover;
        std::array<dsp::DcBlocker, 2> fbDc;
        int lastFbLength = 0;
        double sampleRate = 48000.0;
    };
}
