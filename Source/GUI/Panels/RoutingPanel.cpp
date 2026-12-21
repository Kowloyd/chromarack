#include "RoutingPanel.h"
#include "../Theme.h"
#include "../ModuleDefinitions.h"

namespace chroma
{
using namespace juce;

namespace
{
    void drawJack (Graphics& g, Point<float> c, float r = 5.5f)
    {
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (c.x - r - 1.0f, c.y - r, r * 2.0f + 2.0f, r * 2.0f + 2.0f);
        ColourGradient ring (Colour (0xffd2d5d8), c.x - r, c.y - r, Colour (0xff595c60), c.x + r, c.y + r, false);
        g.setGradientFill (ring);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff070708));
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.55f, r * 1.1f, r * 1.1f);
    }

    void drawCable (Graphics& g, Point<float> from, Point<float> to, Colour colour, float extraSag = 0.0f)
    {
        const auto d = to - from;
        const float dist = d.getDistanceFromOrigin();
        const float sag = 8.0f + dist * 0.16f + extraSag;
        const float pull = jmax (18.0f, std::abs (d.x) * 0.3f);

        Path p;
        p.startNewSubPath (from);
        p.cubicTo (from + Point<float> (pull, sag), to + Point<float> (-pull, sag), to);

        g.setColour (Colours::black.withAlpha (0.35f));
        g.strokePath (p, PathStrokeType (3.6f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (1.0f, 2.2f));
        g.setColour (colour.darker (0.5f));
        g.strokePath (p, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (colour);
        g.strokePath (p, PathStrokeType (2.1f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (Colours::white.withAlpha (0.22f));
        g.strokePath (p, PathStrokeType (0.7f), AffineTransform::translation (0.0f, -0.6f));

        // plugs
        for (auto pt : { from, to })
        {
            g.setColour (Colour (0xff1a1b1d));
            g.fillEllipse (pt.x - 3.2f, pt.y - 3.2f, 6.4f, 6.4f);
            g.setColour (colour.brighter (0.2f));
            g.drawEllipse (pt.x - 3.2f, pt.y - 3.2f, 6.4f, 6.4f, 0.8f);
        }
    }
}

// =============================================================================
class RoutingPanel::PatchCanvas : public Component
{
public:
    explicit PatchCanvas (UiContext& c) : ctx (c) { setMouseCursor (MouseCursor::PointingHandCursor); }

    void setMode (int m) { if (m != mode) { mode = m; repaint(); } }

    void refresh()
    {
        const auto o = ctx.processor.getRoutingOrder();
        bool changed = o != order;
        order = o;
        for (int m = 0; m < 6; ++m)
        {
            const auto& mod = ctx.processor.getModule (m);
            const bool on = mod.isEnabled();
            const float act = on ? jlimit (0.0f, 1.0f, mod.getActivity() * 2.5f) : 0.0f;
            if (on != enabled[(size_t) m] || std::abs (act - activity[(size_t) m]) > 0.05f) changed = true;
            enabled[(size_t) m] = on;
            activity[(size_t) m] = act;
        }
        if (changed) repaint();
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        theme::drawRecess (g, b, 4.0f);

        // fine dotted grid like a perforated patch field
        g.setColour (theme::cream.withAlpha (0.04f));
        for (float x = b.getX() + 8.0f; x < b.getRight(); x += 12.0f)
            for (float y = b.getY() + 8.0f; y < b.getBottom(); y += 12.0f)
                g.fillRect (x, y, 1.0f, 1.0f);

        const auto chips = layoutChips();
        const auto in = inJack(), out = outJack();
        auto chipFor = [&] (int slot) -> const Chip& { return chips[(size_t) slot]; };
        const auto inColour = theme::cream.withAlpha (0.9f);

        g.setFont (theme::font (8.0f, true, 0.25f));
        g.setColour (theme::cream.withAlpha (0.45f));
        g.drawText ("IN",  Rectangle<float> (in.x - 12.0f, in.y - 22.0f, 24.0f, 10.0f), Justification::centred, false);
        g.drawText ("OUT", Rectangle<float> (out.x - 14.0f, out.y - 22.0f, 28.0f, 10.0f), Justification::centred, false);

        switch ((RoutingMode) mode)
        {
            case RoutingMode::Serial:
            case RoutingMode::FeedbackMatrix:
            {
                drawCable (g, in, chipFor (0).in, inColour);
                for (int s = 0; s < 5; ++s)
                    drawCable (g, chipFor (s).out, chipFor (s + 1).in, cableFor (chipFor (s).module));
                drawCable (g, chipFor (5).out, out, cableFor (chipFor (5).module));
                if (mode == (int) RoutingMode::FeedbackMatrix)
                {
                    drawCable (g, out, in, theme::creamGlow.withAlpha (0.75f), (float) getHeight() * 0.25f);
                    g.setColour (theme::creamGlow.withAlpha (0.6f));
                    g.drawText ("FEEDBACK", Rectangle<float> (b.getCentreX() - 40.0f, b.getBottom() - 16.0f, 80.0f, 10.0f), Justification::centred, false);
                }
                break;
            }
            case RoutingMode::Parallel:
                for (int s = 0; s < 6; ++s)
                {
                    drawCable (g, in, chipFor (s).in, inColour);
                    drawCable (g, chipFor (s).out, out, cableFor (chipFor (s).module));
                }
                break;
            case RoutingMode::FrequencySplit:
            {
                const auto x = splitNode();
                drawCable (g, in, x, inColour);
                drawCable (g, x, chipFor (0).in, theme::cream.withAlpha (0.6f));
                drawCable (g, x, chipFor (3).in, theme::cream.withAlpha (0.6f));
                for (int s : { 0, 1, 3, 4 })
                    drawCable (g, chipFor (s).out, chipFor (s + 1).in, cableFor (chipFor (s).module));
                drawCable (g, chipFor (2).out, out, cableFor (chipFor (2).module));
                drawCable (g, chipFor (5).out, out, cableFor (chipFor (5).module));
                g.setColour (Colour (0xff1a1b1d));
                g.fillEllipse (x.x - 6.0f, x.y - 6.0f, 12.0f, 12.0f);
                g.setColour (theme::cream.withAlpha (0.6f));
                g.drawEllipse (x.x - 6.0f, x.y - 6.0f, 12.0f, 12.0f, 1.0f);
                g.drawText ("X", Rectangle<float> (x.x - 6.0f, x.y - 6.0f, 12.0f, 12.0f), Justification::centred, false);
                g.setColour (theme::cream.withAlpha (0.4f));
                g.drawText ("LOW",  Rectangle<float> (chipFor (0).r.getX(), chipFor (0).r.getY() - 13.0f, 40.0f, 10.0f), Justification::left, false);
                g.drawText ("HIGH", Rectangle<float> (chipFor (3).r.getX(), chipFor (3).r.getY() - 13.0f, 40.0f, 10.0f), Justification::left, false);
                break;
            }
        }

        drawJack (g, in);
        drawJack (g, out);

        for (const auto& c : chips)
            drawChip (g, c, dragKind == DragKind::Chip && c.module == dragModule ? 0.35f : 1.0f);

        if (dragKind == DragKind::Cable)
        {
            const auto& src = chipOfModule (chips, dragModule);
            drawCable (g, src.out, dragPos, cableFor (dragModule));
        }
        else if (dragKind == DragKind::Chip)
        {
            auto ghost = chipOfModule (chips, dragModule);
            const auto delta = dragPos - ghost.r.getCentre();
            ghost.r = ghost.r.translated (delta.x, delta.y);
            ghost.in += delta; ghost.out += delta;
            drawChip (g, ghost, 0.85f);
        }
    }

    void mouseDown (const MouseEvent& e) override
    {
        const auto chips = layoutChips();
        dragKind = DragKind::None;
        for (const auto& c : chips)
        {
            if (c.out.getDistanceFrom (e.position) < 9.0f) { dragKind = DragKind::Cable; dragModule = c.module; break; }
            if (c.r.contains (e.position))                 { dragKind = DragKind::Chip;  dragModule = c.module; break; }
        }
        dragPos = e.position;
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (dragKind == DragKind::None) return;
        dragPos = e.position;
        repaint();
    }

    void mouseUp (const MouseEvent& e) override
    {
        const auto kind = dragKind;
        dragKind = DragKind::None;
        if (kind == DragKind::None) return;

        const auto chips = layoutChips();
        int target = -1;
        for (const auto& c : chips)
            if (c.r.expanded (8.0f).contains (e.position)) target = c.module;

        if (target >= 0 && target != dragModule && e.getDistanceFromDragStart() > 4)
        {
            auto o = order;
            const auto posOf = [&] (int m) { return (int) (std::find (o.begin(), o.end(), m) - o.begin()); };

            if (kind == DragKind::Chip)
            {
                std::swap (o[(size_t) posOf (dragModule)], o[(size_t) posOf (target)]);
            }
            else   // cable: place target directly after the source
            {
                std::vector<int> v (o.begin(), o.end());
                v.erase (std::find (v.begin(), v.end(), target));
                const auto src = std::find (v.begin(), v.end(), dragModule);
                v.insert (src + 1, target);
                std::copy (v.begin(), v.end(), o.begin());
            }
            writeOrder (o);
        }
        repaint();
    }

    void mouseDoubleClick (const MouseEvent& e) override
    {
        for (const auto& c : layoutChips())
            if (c.r.contains (e.position))
            {
                auto& p = ctx.param (moduleDefinitions()[(size_t) c.module].onParam);
                p.beginChangeGesture();
                p.setValueNotifyingHost (p.getValue() > 0.5f ? 0.0f : 1.0f);
                p.endChangeGesture();
            }
    }

private:
    enum class DragKind { None, Chip, Cable };
    struct Chip { Rectangle<float> r; int module = 0; Point<float> in, out; };

    static Colour cableFor (int module) { return theme::cableColour (module); }

    Point<float> inJack() const  { return { 16.0f, (float) getHeight() * 0.5f }; }
    Point<float> outJack() const { return { (float) getWidth() - 16.0f, (float) getHeight() * 0.5f }; }
    Point<float> splitNode() const { return { 44.0f, (float) getHeight() * 0.5f }; }

    static const Chip& chipOfModule (const std::vector<Chip>& chips, int m)
    {
        for (const auto& c : chips) if (c.module == m) return c;
        return chips.front();
    }

    std::vector<Chip> layoutChips() const
    {
        std::vector<Chip> chips (6);
        const float W = (float) getWidth(), H = (float) getHeight();
        const float cy = H * 0.5f;

        auto place = [&] (int slot, Rectangle<float> r)
        {
            auto& c = chips[(size_t) slot];
            c.r = r;
            c.module = order[(size_t) slot];
            c.in  = { r.getX(), r.getCentreY() };
            c.out = { r.getRight(), r.getCentreY() };
        };

        if (mode == (int) RoutingMode::Parallel)
        {
            const float chipH = jmin (22.0f, (H - 30.0f) / 6.0f - 5.0f), chipW = 150.0f;
            const float top = cy - (chipH * 6.0f + 5.0f * 5.0f) * 0.5f;
            for (int s = 0; s < 6; ++s)
                place (s, { W * 0.5f - chipW * 0.5f, top + (float) s * (chipH + 5.0f), chipW, chipH });
        }
        else
        {
            const float left = mode == (int) RoutingMode::FrequencySplit ? 70.0f : 46.0f;
            const float right = W - 40.0f;
            const float gap = 24.0f;
            const float chipW = (right - left - gap * 2.0f) / 3.0f, chipH = 30.0f;
            const float rowOffset = jmin (38.0f, H * 0.22f);
            for (int s = 0; s < 6; ++s)
            {
                const int col = s % 3;
                const float y = (s < 3 ? cy - rowOffset : cy + rowOffset) - chipH * 0.5f;
                place (s, { left + (float) col * (chipW + gap), y, chipW, chipH });
            }
        }
        return chips;
    }

    void drawChip (Graphics& g, const Chip& c, float alpha) const
    {
        const auto panel = theme::moduleColour (c.module);
        const bool on = enabled[(size_t) c.module];
        const float a = alpha * (on ? 1.0f : 0.45f);

        g.setColour (Colours::black.withAlpha (0.5f * a));
        g.fillRoundedRectangle (c.r.translated (0.0f, 1.5f), 3.0f);
        g.setColour (panel.withAlpha (a));
        g.fillRoundedRectangle (c.r, 3.0f);
        g.setColour (Colours::white.withAlpha (0.12f * a));
        g.drawRoundedRectangle (c.r.reduced (0.5f), 3.0f, 0.8f);

        const auto& def = moduleDefinitions()[(size_t) c.module];
        g.setFont (theme::font (jmin (9.0f, c.r.getHeight() * 0.42f), true, 0.04f));
        g.setColour (theme::textOn (panel).withMultipliedAlpha (a));
        g.drawText (def.number + " " + def.name, c.r.reduced (8.0f, 0.0f).withTrimmedRight (6.0f), Justification::centredLeft, true);

        // activity LED
        const float act = activity[(size_t) c.module];
        const auto led = Point<float> (c.r.getRight() - 9.0f, c.r.getCentreY());
        g.setColour (theme::creamGlow.withAlpha ((on ? 0.25f + 0.75f * act : 0.08f) * alpha));
        g.fillEllipse (led.x - 2.2f, led.y - 2.2f, 4.4f, 4.4f);

        drawJack (g, c.in, 4.2f);
        drawJack (g, c.out, 4.2f);
    }

    void writeOrder (const std::array<int, 6>& o)
    {
        ctx.setRoutingOrder (o);
        order = o;
    }

    UiContext& ctx;
    int mode = 0;
    std::array<int, 6> order { 0, 1, 2, 3, 4, 5 };
    std::array<bool, 6> enabled {};
    std::array<float, 6> activity {};
    DragKind dragKind = DragKind::None;
    int dragModule = 0;
    Point<float> dragPos;
};

// =============================================================================
RoutingPanel::RoutingPanel (UiContext& c)
    : ctx (c),
      splitKnob (c, ids::routingSplit, "SPLIT", KnobStyle::Metal),
      feedbackKnob (c, ids::routingFeedback, "FDBK", KnobStyle::Metal)
{
    canvas = std::make_unique<PatchCanvas> (ctx);
    addAndMakeVisible (*canvas);

    const StringArray labels { "SERIAL", "PARALLEL", "SPLIT", "FEEDBACK" };
    auto& modeParam = ctx.param (ids::routingMode);
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = modeButtons.add (new IlluminatedButton (labels[i]));
        b->onClick = [this, i] (const MouseEvent&) { if (modeAttachment) modeAttachment->setValueAsCompleteGesture ((float) i); };
        b->setTooltip (routingModeNames()[i]);
        addAndMakeVisible (b);
    }
    modeAttachment = std::make_unique<ParameterAttachment> (modeParam, [this] (float v)
    {
        mode = roundToInt (v);
        for (int i = 0; i < modeButtons.size(); ++i) modeButtons[i]->setLit (i == mode);
        canvas->setMode (mode);
        splitKnob.setAlpha (mode == (int) RoutingMode::FrequencySplit ? 1.0f : 0.4f);
        feedbackKnob.setAlpha (mode == (int) RoutingMode::FeedbackMatrix ? 1.0f : 0.4f);
    });
    modeAttachment->sendInitialUpdate();

    addAndMakeVisible (splitKnob);
    addAndMakeVisible (feedbackKnob);
}

RoutingPanel::~RoutingPanel() = default;

void RoutingPanel::refresh()
{
    canvas->refresh();
    splitKnob.refresh();
    feedbackKnob.refresh();
}

void RoutingPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    r.removeFromTop (20);
    auto buttons = r.removeFromTop (26);
    const int bw = (buttons.getWidth() - 3 * 6) / 4;
    for (int i = 0; i < modeButtons.size(); ++i)
        modeButtons[i]->setBounds (buttons.getX() + i * (bw + 6), buttons.getY(), bw, 26);
    r.removeFromTop (8);

    auto knobs = r.removeFromRight (62);
    splitKnob.setBounds (knobs.removeFromTop (knobs.getHeight() / 2).withSizeKeepingCentre (58, 70));
    feedbackKnob.setBounds (knobs.withSizeKeepingCentre (58, 70));
    r.removeFromRight (6);
    canvas->setBounds (r);
}

void RoutingPanel::paint (Graphics& g)
{
    g.setFont (theme::font (9.5f, true, 0.4f));
    theme::drawEngraved (g, "ROUTING", { 12.0f, 8.0f, 200.0f, 14.0f }, Justification::left, theme::cream.withAlpha (0.7f), false);
}
}
