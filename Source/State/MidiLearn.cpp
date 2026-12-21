#include "MidiLearn.h"

namespace chroma
{
MidiLearn::MidiLearn (juce::AudioProcessor& p) : processor (p)
{
    for (auto& c : ccToParam) c.store (-1);
    numParams    = processor.getParameters().size();
    pendingValue = std::make_unique<std::atomic<float>[]> ((size_t) numParams);
    pendingDirty = std::make_unique<std::atomic<bool>[]> ((size_t) numParams);
    for (int i = 0; i < numParams; ++i) { pendingValue[(size_t) i].store (0.0f); pendingDirty[(size_t) i].store (false); }
}

void MidiLearn::clearParameter (int index)
{
    for (auto& c : ccToParam)
        if (c.load() == index) c.store (-1);
}

int MidiLearn::ccForParameter (int index) const noexcept
{
    for (int cc = 0; cc < 128; ++cc)
        if (ccToParam[(size_t) cc].load() == index) return cc;
    return -1;
}

void MidiLearn::handleMidi (const juce::MidiBuffer& midi) noexcept
{
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isController()) continue;

        const int cc = msg.getControllerNumber();
        const int target = learning.load();
        if (target >= 0 && target < numParams)
        {
            for (auto& c : ccToParam)
                if (c.load() == target) c.store (-1);
            ccToParam[(size_t) cc].store (target);
            learning.store (-1);
        }

        const int index = ccToParam[(size_t) cc].load();
        if (index >= 0 && index < numParams)
        {
            pendingValue[(size_t) index].store ((float) msg.getControllerValue() / 127.0f);
            pendingDirty[(size_t) index].store (true);
        }
    }
}

void MidiLearn::applyPending()
{
    const auto& params = processor.getParameters();
    for (int i = 0; i < numParams; ++i)
    {
        if (! pendingDirty[(size_t) i].exchange (false)) continue;
        auto* p = params[i];
        p->beginChangeGesture();
        p->setValueNotifyingHost (pendingValue[(size_t) i].load());
        p->endChangeGesture();
    }
}

juce::String MidiLearn::toString() const
{
    juce::StringArray pairs;
    for (int cc = 0; cc < 128; ++cc)
        if (const int idx = ccToParam[(size_t) cc].load(); idx >= 0)
            if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (processor.getParameters()[idx]))
                pairs.add (juce::String (cc) + "=" + p->paramID);
    return pairs.joinIntoString (";");
}

void MidiLearn::fromString (const juce::String& s)
{
    for (auto& c : ccToParam) c.store (-1);
    const auto& params = processor.getParameters();
    for (const auto& pair : juce::StringArray::fromTokens (s, ";", ""))
    {
        const int cc = pair.upToFirstOccurrenceOf ("=", false, false).getIntValue();
        const auto id = pair.fromFirstOccurrenceOf ("=", false, false);
        if (! juce::isPositiveAndBelow (cc, 128)) continue;
        for (int i = 0; i < params.size(); ++i)
            if (auto* p = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[i]); p != nullptr && p->paramID == id)
                ccToParam[(size_t) cc].store (i);
    }
}
}
