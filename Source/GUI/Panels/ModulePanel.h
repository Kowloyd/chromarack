#pragma once
#include "../UiContext.h"
#include "../ModuleDefinitions.h"
#include "../Components/Knob.h"
#include "../Components/ToggleSwitch.h"
#include "../Components/IlluminatedButton.h"
#include "../Components/Led.h"

namespace chroma
{
    // One physical Eurorack-style module. The same instance renders three ways:
    //   Compact  – full panel in the six-module overview
    //   Expanded – wide detailed panel with live parameter read-outs
    //   Strip    – slim summary (title, power, LED, mix) next to an expanded module
    class ModulePanel : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        enum class Layout { Compact, Expanded, Strip };

        ModulePanel (UiContext& ctx, const ModuleDef& def);
        ~ModulePanel() override;

        void setLayout (Layout l);
        Layout getLayout() const noexcept { return layout; }
        void setSelected (bool s);
        int getIndex() const noexcept { return def.index; }

        std::function<void (int)> onSelect;

        // Dragging the header moves the module in the signal chain.
        enum class DragPhase { Start, Move, End };
        std::function<void (int, const juce::MouseEvent&, DragPhase)> onHeaderDrag;

        void refresh();               // ~30 Hz from the editor
        void resized() override;
        void paintOverChildren (juce::Graphics&) override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDrag (const juce::MouseEvent&) override;
        void mouseUp (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;

    private:
        class Face;
        class LoopStatus;
        class Readout;

        void layoutCompact();
        void layoutExpanded();
        void layoutStrip();
        float placeRows (juce::Rectangle<float> area, int firstRow, int lastRow, float scale);
        void placeButtons (juce::Rectangle<float> area);
        static float rowHeight (ControlType t);

        UiContext& ctx;
        const ModuleDef& def;
        Layout layout = Layout::Compact;
        bool selected = false;

        std::unique_ptr<Face> face;
        ToggleSwitch power;
        Led led;
        juce::OwnedArray<Knob> knobs;
        std::vector<std::vector<Knob*>> knobRows;
        juce::OwnedArray<juce::Component> buttonControls;
        std::unique_ptr<Knob> stripMix;
        std::unique_ptr<LoopStatus> loopStatus;
        std::unique_ptr<Readout> readout;
        int refreshCounter = 0;
        bool headerPress = false, draggingHeader = false;
        static constexpr int headerHeight = 76;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModulePanel)
    };
}
