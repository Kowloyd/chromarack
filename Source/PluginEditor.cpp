#include "PluginEditor.h"
#include "GUI/Theme.h"
#include "GUI/ModuleDefinitions.h"

using namespace chroma;

// =============================================================================
//  RackContent — the 1500 × 1000 instrument face
// =============================================================================
class ChromaRackAudioProcessorEditor::RackContent : public juce::Component
{
public:
    // layout constants (base pixels)
    static constexpr int topH = 72;
    static constexpr int rackTop = 72, rackBottom = 590, railH = 14;
    static constexpr int lowerTop = 598, lowerBottom = 872;
    static constexpr int masterTop = 880, masterBottom = 992;
    static constexpr int side = 14;

    explicit RackContent (UiContext& c) : ctx (c), top (c), routing (c), motion (c), matrix (c), master (c), browser (c)
    {
        addAndMakeVisible (top);
        for (const auto& def : moduleDefinitions())
        {
            auto* p = modules.add (new ModulePanel (ctx, def));
            p->onSelect = [this] (int i) { select (i); };
            p->onHeaderDrag = [this] (int i, const juce::MouseEvent& e, ModulePanel::DragPhase ph) { handleDrag (i, e, ph); };
            addAndMakeVisible (p);
        }
        addAndMakeVisible (routing);
        addAndMakeVisible (motion);
        addAndMakeVisible (matrix);
        addAndMakeVisible (master);
        addChildComponent (browser);

        top.onBrowse   = [this] { browser.setVisible (true); browser.toFront (true); };
        top.onViewMode = [this] (bool e) { setExpanded (e); };
        browser.onClose = [this] { browser.setVisible (false); };

        expanded = ctx.processor.uiExpanded.load();
        selected = juce::jlimit (0, 5, ctx.processor.uiSelectedModule.load());
        top.setExpanded (expanded);
        order = ctx.processor.getRoutingOrder();
        updateSelection();
    }

    TopBar& getTopBar() noexcept { return top; }

    void setUiScale (float scale)
    {
        const float boost = scale < 1.0f ? juce::jmin (1.4f, std::sqrt (1.0f / scale)) : 1.0f;
        if (std::abs (boost - textBoost) > 0.001f) { textBoost = boost; repaintAll (*this); }
    }

    void setExpanded (bool e)
    {
        expanded = e;
        ctx.processor.uiExpanded.store (e);
        top.setExpanded (e);
        layoutModules();
    }

    void select (int i)
    {
        if (expanded && i == selected) { setExpanded (false); return; }   // click the big panel again → back to compact
        selected = i;
        ctx.processor.uiSelectedModule.store (i);
        if (expanded) layoutModules();
        updateSelection();
    }

    void refresh()
    {
        if (dragging < 0)
        {
            const auto o = ctx.processor.getRoutingOrder();
            if (o != order) { order = o; layoutModules (true); }
        }
        for (auto* m : modules) m->refresh();
        routing.refresh();
        motion.refresh();
        matrix.refresh();
        master.refresh();
    }

    void resized() override
    {
        top.setBounds (0, 0, baseWidth, topH);
        layoutModules();
        routing.setBounds (side, lowerTop, 460, lowerBottom - lowerTop);
        motion.setBounds (side + 468, lowerTop, 604, lowerBottom - lowerTop);
        matrix.setBounds (side + 1080, lowerTop, baseWidth - side * 2 - 1080, lowerBottom - lowerTop);
        master.setBounds (side, masterTop, baseWidth - side * 2, masterBottom - masterTop);
        browser.setBounds (getLocalBounds());
    }

    void paint (juce::Graphics& g) override
    {
        using namespace juce;
        theme::textBoost() = textBoost;
        const auto b = getLocalBounds().toFloat();

        // black anodised chassis
        ColourGradient chassis (Colour (0xff17181b), 0.0f, 0.0f, Colour (0xff0b0c0d), 0.0f, b.getBottom(), false);
        g.setGradientFill (chassis);
        g.fillRect (b);
        theme::drawBrushed (g, b, 0.018f, 1);

        // side cheeks
        for (const float x : { 0.0f, (float) baseWidth - side })
        {
            ColourGradient cheek (Colour (0xff222428), x, 0.0f, Colour (0xff0e0f10), x + side, 0.0f, false);
            g.setGradientFill (cheek);
            g.fillRect (x, (float) topH, (float) side, b.getHeight() - topH);
        }

        // rack well behind the modules
        const Rectangle<float> well ((float) side, (float) rackTop, (float) (baseWidth - side * 2), (float) (rackBottom - rackTop));
        g.setColour (Colour (0xff060607));
        g.fillRect (well);

        drawRail (g, { well.getX(), well.getY(), well.getWidth(), (float) railH });
        drawRail (g, { well.getX(), well.getBottom() - railH, well.getWidth(), (float) railH });
        drawSignalFlow (g);

        // lower and master sub-plates
        for (auto r : { routing.getBounds(), motion.getBounds(), matrix.getBounds(), master.getBounds() })
            drawPlate (g, r.toFloat());

        // chassis screws
        for (const float y : { (float) rackTop + 20.0f, (float) rackBottom - 20.0f, (float) lowerTop + 30.0f, (float) masterBottom - 16.0f })
        {
            theme::drawScrew (g, { side * 0.5f, y }, 3.2f);
            theme::drawScrew (g, { baseWidth - side * 0.5f, y }, 3.2f);
        }

        // maker's plate
        g.setFont (theme::font (7.5f, true, 0.4f));
        g.setColour (theme::cream.withAlpha (0.22f));
        g.drawText ("CHROMA RACK  /  84HP  /  SERIAL 0001", Rectangle<float> (0.0f, (float) masterBottom, b.getWidth(), b.getBottom() - masterBottom),
                    Justification::centred, false);
    }

private:
    static void repaintAll (juce::Component& c)
    {
        c.repaint();
        for (auto* child : c.getChildren()) repaintAll (*child);
    }

    // Chevrons on the top rail between neighbouring modules show the chain direction.
    void drawSignalFlow (juce::Graphics& g)
    {
        using namespace juce;
        const auto mode = (RoutingMode) (int) ctx.state.getRawParameterValue (ids::routingMode)->load();
        const auto rects = slotRects (dragging >= 0 ? previewOrder : order);
        const float y = (float) rackTop + railH * 0.5f;

        g.setFont (theme::font (7.5f, true, 0.3f));
        g.setColour (theme::creamGlow.withAlpha (0.55f));
        g.drawText ("IN", Rectangle<float> ((float) rects[0].getX() + 4.0f, y - 5.0f, 20.0f, 10.0f), Justification::left, false);
        g.drawText ("OUT", Rectangle<float> ((float) rects[5].getRight() - 26.0f, y - 5.0f, 24.0f, 10.0f), Justification::right, false);
        if (mode == RoutingMode::FrequencySplit)
        {
            g.drawText ("LOW", Rectangle<float> ((float) rects[1].getCentreX() - 20.0f, y - 5.0f, 40.0f, 10.0f), Justification::centred, false);
            g.drawText ("HIGH", Rectangle<float> ((float) rects[4].getCentreX() - 20.0f, y - 5.0f, 40.0f, 10.0f), Justification::centred, false);
        }

        for (int k = 0; k < ids::numModules - 1; ++k)
        {
            const float x = ((float) rects[(size_t) k].getRight() + (float) rects[(size_t) k + 1].getX()) * 0.5f;
            if (mode == RoutingMode::Parallel)
            {
                g.fillEllipse (x - 1.5f, y - 1.5f, 3.0f, 3.0f);                 // parallel: no order, just a dot
            }
            else if (mode == RoutingMode::FrequencySplit && k == 2)
            {
                g.fillRect (x - 0.75f, y - 4.0f, 1.5f, 8.0f);                   // band divider
            }
            else
            {
                Path chevron;
                chevron.startNewSubPath (x - 2.5f, y - 3.5f);
                chevron.lineTo (x + 2.0f, y);
                chevron.lineTo (x - 2.5f, y + 3.5f);
                g.strokePath (chevron, PathStrokeType (1.3f, PathStrokeType::mitered, PathStrokeType::rounded));
            }
        }
    }

    void drawRail (juce::Graphics& g, juce::Rectangle<float> r)
    {
        using namespace juce;
        ColourGradient grad (Colour (0xff3a3d41), 0.0f, r.getY(), Colour (0xff16171a), 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (r);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.fillRect (r.getX(), r.getY(), r.getWidth(), 1.0f);
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRect (r.getX(), r.getCentreY() - 0.5f, r.getWidth(), 1.0f);
        // threaded strip holes
        for (float x = r.getX() + 6.0f; x < r.getRight() - 4.0f; x += 10.16f)
        {
            g.setColour (Colours::black.withAlpha (0.55f));
            g.fillEllipse (x, r.getCentreY() - 1.6f, 3.2f, 3.2f);
        }
    }

    void drawPlate (juce::Graphics& g, juce::Rectangle<float> r)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 4.0f);
        ColourGradient grad (Colour (0xff1d1f22), 0.0f, r.getY(), Colour (0xff141518), 0.0f, r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, 4.0f);
        theme::drawBrushed (g, r.reduced (2.0f), 0.015f, (int) r.getX());
        g.setColour (Colours::white.withAlpha (0.07f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 0.5f, r.getRight() - 4.0f, r.getY() + 0.5f, 1.0f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    using Order = std::array<int, ids::numModules>;

    // Rectangles for each chain slot (left → right) for a given module order.
    std::array<juce::Rectangle<int>, ids::numModules> slotRects (const Order& o) const
    {
        std::array<juce::Rectangle<int>, ids::numModules> r;
        const int y = rackTop + railH + 2;
        const int h = rackBottom - railH - 2 - y;
        const int inner = baseWidth - side * 2;
        const int gap = 4;
        const int bigW = 742;
        const int compactW = (inner - gap * 5) / 6;
        const int stripW = (inner - bigW - gap * 5) / 5;
        const int total = expanded ? bigW + stripW * 5 + gap * 5 : compactW * 6 + gap * 5;
        int x = side + (inner - total) / 2;
        for (int k = 0; k < ids::numModules; ++k)
        {
            const int w = ! expanded ? compactW : (o[(size_t) k] == selected ? bigW : stripW);
            r[(size_t) k] = { x, y, w, h };
            x += w + gap;
        }
        return r;
    }

    void layoutModules (bool animate = false) { layoutModules (order, animate, -1); }

    void layoutModules (const Order& o, bool animate, int skipModule)
    {
        const auto rects = slotRects (o);
        auto& animator = juce::Desktop::getInstance().getAnimator();
        for (int k = 0; k < ids::numModules; ++k)
        {
            auto* m = modules[o[(size_t) k]];
            m->setLayout (! expanded ? ModulePanel::Layout::Compact
                                     : (m->getIndex() == selected ? ModulePanel::Layout::Expanded : ModulePanel::Layout::Strip));
            if (m->getIndex() == skipModule) continue;
            if (animate && isShowing()) animator.animateComponent (m, rects[(size_t) k], 1.0f, 170, false, 1.0, 1.0);
            else                        { animator.cancelAnimation (m, false); m->setBounds (rects[(size_t) k]); }
        }
        updateSelection();
        repaint (0, rackTop, baseWidth, railH + 2);
    }

    static Order moved (Order o, int module, int toSlot)
    {
        std::vector<int> v (o.begin(), o.end());
        v.erase (std::find (v.begin(), v.end(), module));
        v.insert (v.begin() + juce::jlimit (0, (int) v.size(), toSlot), module);
        std::copy (v.begin(), v.end(), o.begin());
        return o;
    }

    void handleDrag (int module, const juce::MouseEvent& e, ModulePanel::DragPhase phase)
    {
        auto* panel = modules[module];
        const auto pos = e.getEventRelativeTo (this).position;

        if (phase == ModulePanel::DragPhase::Start)
        {
            dragging = module;
            grabOffset = pos.x - (float) panel->getX();
            previewOrder = order;
            juce::Desktop::getInstance().getAnimator().cancelAnimation (panel, false);
            panel->toFront (false);
            panel->setAlpha (0.92f);
            return;
        }

        if (phase == ModulePanel::DragPhase::Move)
        {
            const int x = juce::jlimit (side, baseWidth - side - panel->getWidth(), juce::roundToInt (pos.x - grabOffset));
            panel->setTopLeftPosition (x, panel->getY());

            // choose the slot whose centre is nearest to the dragged panel
            const float centre = (float) panel->getBounds().getCentreX();
            int best = 0; float bestDist = 1.0e9f;
            for (int k = 0; k < ids::numModules; ++k)
            {
                const auto candidate = moved (order, module, k);
                const float d = std::abs ((float) slotRects (candidate)[(size_t) k].getCentreX() - centre);
                if (d < bestDist) { bestDist = d; best = k; }
            }
            const auto preview = moved (order, module, best);
            if (preview != previewOrder)
            {
                previewOrder = preview;
                layoutModules (previewOrder, true, module);
            }
            return;
        }

        // End: commit to the routing engine and settle the panel into its slot
        panel->setAlpha (1.0f);
        dragging = -1;
        if (previewOrder != order)
        {
            order = previewOrder;
            ctx.setRoutingOrder (order);
        }
        layoutModules (true);
    }

    void updateSelection()
    {
        for (auto* m : modules) m->setSelected (m->getIndex() == selected);
    }

    UiContext& ctx;
    TopBar top;
    juce::OwnedArray<ModulePanel> modules;
    RoutingPanel routing;
    MotionDesignerPanel motion;
    ModMatrixPanel matrix;
    MasterPanel master;
    PresetBrowser browser;
    bool expanded = false;
    int selected = 0;
    float textBoost = 1.0f;
    Order order { 0, 1, 2, 3, 4, 5 }, previewOrder { 0, 1, 2, 3, 4, 5 };
    int dragging = -1;
    float grabOffset = 0.0f;
};

// =============================================================================
ChromaRackAudioProcessorEditor::ChromaRackAudioProcessorEditor (ChromaRackAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), ctx { p, p.getState() }
{
    setLookAndFeel (&lookAndFeel);
    tooltips.setLookAndFeel (&lookAndFeel);

    content = std::make_unique<RackContent> (ctx);
    addAndMakeVisible (*content);

    content->getTopBar().onZoom = [this] (float scale) { setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale)); };

    setResizable (true, true);
    setResizeLimits (baseWidth / 2, baseHeight / 2, baseWidth * 3 / 2, baseHeight * 3 / 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);

    const float scale = juce::jlimit (0.5f, 1.5f, audioProcessor.uiScale.load());
    setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));

    startTimerHz (30);
}

ChromaRackAudioProcessorEditor::~ChromaRackAudioProcessorEditor()
{
    stopTimer();
    tooltips.setLookAndFeel (nullptr);
    content = nullptr;
    setLookAndFeel (nullptr);
}

void ChromaRackAudioProcessorEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseWidth;
    content->setTransform (juce::AffineTransform::scale (scale));
    content->setBounds (0, 0, baseWidth, baseHeight);
    audioProcessor.uiScale.store (scale);
    content->getTopBar().setZoom (scale);
    content->setUiScale (scale);
}

void ChromaRackAudioProcessorEditor::timerCallback()
{
    content->refresh();
}
