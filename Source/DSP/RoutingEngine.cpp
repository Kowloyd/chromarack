#include "RoutingEngine.h"

namespace chroma
{
void RoutingEngine::attach (juce::AudioProcessorValueTreeState& s, ModuleArray m)
{
    modules  = m;
    mode     = s.getRawParameterValue (ids::routingMode);
    split    = s.getRawParameterValue (ids::routingSplit);
    feedback = s.getRawParameterValue (ids::routingFeedback);
    for (int i = 0; i < ids::numModules; ++i)
        slots[(size_t) i] = s.getRawParameterValue (ids::routeSlot (i));
}

void RoutingEngine::prepare (double sr, int maxBlock)
{
    sampleRate = sr;
    for (auto* v : { &dryL, &dryR, &tmpL, &tmpR, &accL, &accR, &lowL, &lowR, &fbL, &fbR })
        v->assign ((size_t) maxBlock, 0.0f);
    reset();
}

void RoutingEngine::reset()
{
    for (auto& x : xover) x.reset();
    for (auto& d : fbDc) d.reset();
    std::fill (fbL.begin(), fbL.end(), 0.0f);
    std::fill (fbR.begin(), fbR.end(), 0.0f);
    lastFbLength = 0;
}

std::array<int, ids::numModules> RoutingEngine::currentOrder() const noexcept
{
    std::array<int, ids::numModules> order {};
    std::array<bool, ids::numModules> used {};
    int count = 0;
    for (auto* s : slots)
    {
        const int m = juce::jlimit (0, ids::numModules - 1, (int) s->load());
        if (! used[(size_t) m]) { used[(size_t) m] = true; order[(size_t) count++] = m; }
    }
    for (int m = 0; m < ids::numModules; ++m)
        if (! used[(size_t) m]) order[(size_t) count++] = m;
    return order;
}

void RoutingEngine::process (float* L, float* R, int n, const ModulationEngine& mod)
{
    const auto order = currentOrder();
    const auto routing = (RoutingMode) juce::jlimit (0, 3, (int) mode->load());

    auto runChain = [&] (float* l, float* r, int from, int to)
    {
        for (int k = from; k < to; ++k)
            modules[(size_t) order[(size_t) k]]->process (l, r, n, mod);
    };

    switch (routing)
    {
        case RoutingMode::Serial:
            runChain (L, R, 0, ids::numModules);
            break;

        case RoutingMode::Parallel:
        {
            std::copy (L, L + n, dryL.begin());
            std::copy (R, R + n, dryR.begin());
            std::fill (accL.begin(), accL.begin() + n, 0.0f);
            std::fill (accR.begin(), accR.begin() + n, 0.0f);
            int active = 0;
            for (int k = 0; k < ids::numModules; ++k)
            {
                auto* m = modules[(size_t) order[(size_t) k]];
                std::copy (dryL.begin(), dryL.begin() + n, tmpL.begin());
                std::copy (dryR.begin(), dryR.begin() + n, tmpR.begin());
                m->process (tmpL.data(), tmpR.data(), n, mod);
                if (m->isEnabled()) ++active;
                for (int i = 0; i < n; ++i)
                {
                    accL[(size_t) i] += tmpL[(size_t) i] - dryL[(size_t) i];
                    accR[(size_t) i] += tmpR[(size_t) i] - dryR[(size_t) i];
                }
            }
            const float norm = 1.0f / std::sqrt ((float) std::max (1, active));
            for (int i = 0; i < n; ++i)
            {
                L[i] = dryL[(size_t) i] + accL[(size_t) i] * norm;
                R[i] = dryR[(size_t) i] + accR[(size_t) i] * norm;
            }
            break;
        }

        case RoutingMode::FrequencySplit:
        {
            const float sr = (float) sampleRate;
            xover[0].set (split->load(), sr);
            xover[1].set (split->load(), sr);
            for (int i = 0; i < n; ++i)
            {
                auto& a = xover[0]; auto& b = xover[1];
                lowL[(size_t) i] = a.lp2.process (a.lp1.process (L[i]).lp).lp;
                tmpL[(size_t) i] = a.hp2.process (a.hp1.process (L[i]).hp).hp;
                lowR[(size_t) i] = b.lp2.process (b.lp1.process (R[i]).lp).lp;
                tmpR[(size_t) i] = b.hp2.process (b.hp1.process (R[i]).hp).hp;
            }
            runChain (lowL.data(), lowR.data(), 0, 3);
            runChain (tmpL.data(), tmpR.data(), 3, ids::numModules);
            for (int i = 0; i < n; ++i)
            {
                L[i] = lowL[(size_t) i] + tmpL[(size_t) i];
                R[i] = lowR[(size_t) i] + tmpR[(size_t) i];
            }
            break;
        }

        case RoutingMode::FeedbackMatrix:
        {
            const float amt = feedback->load();
            for (int i = 0; i < std::min (n, lastFbLength); ++i)
            {
                L[i] += fbL[(size_t) i] * amt;
                R[i] += fbR[(size_t) i] * amt;
            }
            runChain (L, R, 0, ids::numModules);
            for (int i = 0; i < n; ++i)
            {
                fbL[(size_t) i] = dsp::softClip (fbDc[0].process (L[i]));
                fbR[(size_t) i] = dsp::softClip (fbDc[1].process (R[i]));
            }
            lastFbLength = n;
            break;
        }
    }
}
}
