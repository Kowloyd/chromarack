#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <memory>

namespace chroma
{
    // MIDI CC → parameter mapping. The audio thread only touches atomics;
    // parameter changes are forwarded to the host from the message thread.
    class MidiLearn
    {
    public:
        explicit MidiLearn (juce::AudioProcessor& processor);

        // message thread
        void startLearning (int parameterIndex)   { learning.store (parameterIndex); }
        void cancelLearning()                     { learning.store (-1); }
        int  learningParameter() const noexcept   { return learning.load(); }
        void clearParameter (int parameterIndex);
        int  ccForParameter (int parameterIndex) const noexcept;
        void applyPending();
        juce::String toString() const;
        void fromString (const juce::String&);

        // audio thread
        void handleMidi (const juce::MidiBuffer& midi) noexcept;

    private:
        juce::AudioProcessor& processor;
        std::array<std::atomic<int>, 128> ccToParam;
        std::atomic<int> learning { -1 };
        int numParams = 0;
        std::unique_ptr<std::atomic<float>[]> pendingValue;
        std::unique_ptr<std::atomic<bool>[]>  pendingDirty;
    };
}
