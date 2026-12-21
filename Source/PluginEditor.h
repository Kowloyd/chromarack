#pragma once
#include "PluginProcessor.h"
#include "GUI/ChromaLookAndFeel.h"
#include "GUI/UiContext.h"
#include "GUI/Panels/TopBar.h"
#include "GUI/Panels/ModulePanel.h"
#include "GUI/Panels/RoutingPanel.h"
#include "GUI/Panels/MotionDesignerPanel.h"
#include "GUI/Panels/ModMatrixPanel.h"
#include "GUI/Panels/MasterPanel.h"
#include "GUI/Panels/PresetBrowser.h"

// The whole interface is laid out once on a fixed 1500 × 1000 canvas and
// scaled with an affine transform. Every element is vector-drawn, so it stays
// crisp at 50–150 % and on HiDPI screens, and proportions never change.
class ChromaRackAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::Timer
{
public:
    static constexpr int baseWidth = 1500, baseHeight = 1000;

    explicit ChromaRackAudioProcessorEditor (ChromaRackAudioProcessor&);
    ~ChromaRackAudioProcessorEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

private:
    class RackContent;

    void timerCallback() override;

    ChromaRackAudioProcessor& audioProcessor;
    chroma::ChromaLookAndFeel lookAndFeel;
    chroma::UiContext ctx;
    std::unique_ptr<RackContent> content;
    juce::TooltipWindow tooltips { this, 700 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChromaRackAudioProcessorEditor)
};
