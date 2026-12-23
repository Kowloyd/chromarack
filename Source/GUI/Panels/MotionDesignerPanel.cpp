#include "MotionDesignerPanel.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;
using Curve = ModulationEngine::Curve;

// =============================================================================
class MotionDesignerPanel::Display : public Component
{
public:
    explicit Display (UiContext& c) : ctx (c) { setMouseCursor (MouseCursor::CrosshairCursor); }

    void setChannel (int ch) { channel = ch; repaint(); }

    void refresh()
    {
        const auto& mod = ctx.processor.getModulation();
        const float p = mod.getChannelPhase (channel), v = mod.getChannelValue (channel);
        const auto sig = paramSignature();
        if (std::abs (p - phase) > 0.002f || std::abs (v - value) > 0.002f || sig != lastSignature)
        {
            phase = p; value = v; lastSignature = sig;
            repaint();
        }
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        theme::drawRecess (g, b, 4.0f);
        const auto r = plotArea();

        // grid
        for (int i = 0; i <= 16; ++i)
        {
            const float x = r.getX() + r.getWidth() * (float) i / 16.0f;
            g.setColour (theme::cream.withAlpha (i % 4 == 0 ? 0.10f : 0.04f));
            g.fillRect (x - 0.25f, r.getY(), 0.5f, r.getHeight());
        }
        for (int i = 0; i <= 4; ++i)
        {
            const float y = r.getY() + r.getHeight() * (float) i / 4.0f;
            g.setColour (theme::cream.withAlpha (i == 2 ? 0.12f : 0.045f));
            g.fillRect (r.getX(), y - 0.25f, r.getWidth(), 0.5f);
        }

        // timeline
        g.setFont (theme::font (7.5f, false, 0.1f));
        g.setColour (theme::cream.withAlpha (0.3f));
        for (int i = 0; i < 16; ++i)
            g.drawText (String (i + 1), Rectangle<float> (r.getX() + r.getWidth() * (float) i / 16.0f, r.getBottom() + 2.0f, r.getWidth() / 16.0f, 9.0f),
                        Justification::centred, false);

        const auto& table = ctx.processor.getCurve (channel);
        const int shapeIndex = (int) raw (ids::mShape);
        const float depth = raw (ids::mDepth), offset = raw (ids::mOffset), curve = raw (ids::mCurve);

        // primary (cream): the drawn / selected shape, unipolar
        if (shapeIndex == ModulationEngine::ShapeSteps)
        {
            const float w = r.getWidth() / 16.0f;
            for (int s = 0; s < 16; ++s)
            {
                const float v = table[(size_t) s * 4];
                auto bar = Rectangle<float> (r.getX() + w * (float) s + 1.5f, r.getBottom() - v * r.getHeight(), w - 3.0f, v * r.getHeight());
                g.setColour (theme::cream.withAlpha (0.16f));
                g.fillRect (bar);
                g.setColour (theme::cream.withAlpha (0.85f));
                g.fillRect (bar.withHeight (1.6f));
            }
        }
        else
        {
            Path p;
            for (int i = 0; i <= 240; ++i)
            {
                const float x = (float) i / 240.0f;
                const float v = ModulationEngine::evaluateShape (shapeIndex, x, table, randomPreview (x));
                const Point<float> pt (r.getX() + x * r.getWidth(), r.getBottom() - v * r.getHeight());
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (theme::creamGlow.withAlpha (0.12f));
            g.strokePath (p, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (theme::cream.withAlpha (0.92f));
            g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // secondary (sea pine): the resulting bipolar modulation (curve warp, depth, offset)
        {
            Path p;
            for (int i = 0; i <= 240; ++i)
            {
                const float x = (float) i / 240.0f;
                const float u = ModulationEngine::evaluateShape (shapeIndex, ModulationEngine::warpPhase (x, curve), table, randomPreview (x));
                const float v = jlimit (-1.0f, 1.0f, (u * 2.0f - 1.0f) * depth + offset);
                const Point<float> pt (r.getX() + x * r.getWidth(), r.getCentreY() - v * r.getHeight() * 0.5f);
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.setColour (theme::seaPine.withAlpha (0.85f));
            g.strokePath (p, PathStrokeType (1.2f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        // playhead
        const float px = r.getX() + phase * r.getWidth();
        g.setColour (theme::creamGlow.withAlpha (0.35f));
        g.fillRect (px - 0.5f, r.getY(), 1.0f, r.getHeight());
        const float py = r.getCentreY() - value * r.getHeight() * 0.5f;
        g.setColour (theme::seaPine.brighter (0.4f));
        g.fillEllipse (px - 3.5f, py - 3.5f, 7.0f, 7.0f);
        g.setColour (theme::creamGlow.withAlpha (0.25f));
        g.drawEllipse (px - 6.0f, py - 6.0f, 12.0f, 12.0f, 1.0f);

        // header line inside the display
        static const char* shapeNames[] = { "CURVE", "SINE", "TRIANGLE", "RAMP", "SQUARE", "RANDOM", "STEPS", "ENVELOPE" };
        g.setFont (theme::font (8.5f, true, 0.2f));
        g.setColour (theme::cream.withAlpha (0.5f));
        g.drawText ("MOTION " + String (channel + 1) + "   " + shapeNames[jlimit (0, 7, shapeIndex)],
                    Rectangle<float> (r.getX() + 4.0f, b.getY() + 6.0f, 220.0f, 10.0f), Justification::left, false);
        g.setColour (theme::cream.withAlpha (0.28f));
        g.drawText ("draw  /  shift: move  /  alt: smooth  /  right-click: presets",
                    Rectangle<float> (r.getRight() - 320.0f, b.getY() + 6.0f, 316.0f, 10.0f), Justification::right, false);
    }

    void mouseDown (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { showPresets(); return; }
        ensureEditable();
        startTable = ctx.processor.getCurve (channel);
        lastPos = e.position;
        edit (e, true);
    }

    void mouseDrag (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        edit (e, false);
        lastPos = e.position;
    }

private:
    Rectangle<float> plotArea() const { return getLocalBounds().toFloat().reduced (10.0f, 0.0f).withTrimmedTop (20.0f).withTrimmedBottom (14.0f); }
    float raw (const char* suffix) const { return ctx.state.getRawParameterValue (ids::motion (channel, suffix))->load(); }

    int64 paramSignature() const
    {
        int64 s = (int64) raw (ids::mShape);
        for (auto* id : { ids::mDepth, ids::mOffset, ids::mCurve })
            s = s * 1009 + (int64) (raw (id) * 1000.0f);
        return s * 31 + channel;
    }

    static float randomPreview (float x)
    {
        Random rng (4242 + (int) (x * 8.0f));
        return rng.nextFloat();
    }

    void ensureEditable()
    {
        const int shapeIndex = (int) raw (ids::mShape);
        if (shapeIndex == ModulationEngine::ShapeCurve || shapeIndex == ModulationEngine::ShapeSteps) return;

        auto t = ctx.processor.getCurve (channel);
        Curve baked {};
        for (int i = 0; i < ModulationEngine::curveSize; ++i)
        {
            const float x = (float) i / (float) (ModulationEngine::curveSize - 1);
            baked[(size_t) i] = ModulationEngine::evaluateShape (shapeIndex, x, t, randomPreview (x));
        }
        ctx.processor.setCurve (channel, baked);
        auto& p = ctx.param (ids::motion (channel, ids::mShape));
        p.beginChangeGesture();
        p.setValueNotifyingHost (p.convertTo0to1 ((float) ModulationEngine::ShapeCurve));
        p.endChangeGesture();
    }

    void edit (const MouseEvent& e, bool first)
    {
        const auto r = plotArea();
        auto t = ctx.processor.getCurve (channel);
        constexpr int N = ModulationEngine::curveSize;
        auto toIndex = [&] (float x) { return jlimit (0, N - 1, roundToInt ((x - r.getX()) / r.getWidth() * (float) (N - 1))); };
        auto toValue = [&] (float y) { return jlimit (0.0f, 1.0f, (r.getBottom() - y) / r.getHeight()); };

        if (e.mods.isShiftDown())                        // move whole curve
        {
            const float dy = (e.position.y - e.mouseDownPosition.y) / r.getHeight();
            for (int i = 0; i < N; ++i) t[(size_t) i] = jlimit (0.0f, 1.0f, startTable[(size_t) i] - dy);
        }
        else if (e.mods.isAltDown())                     // smoothing brush
        {
            const int c = toIndex (e.position.x);
            auto src = t;
            for (int i = jmax (0, c - 4); i <= jmin (N - 1, c + 4); ++i)
            {
                float sum = 0.0f; int n = 0;
                for (int k = jmax (0, i - 2); k <= jmin (N - 1, i + 2); ++k) { sum += src[(size_t) k]; ++n; }
                t[(size_t) i] = dsp::lerp (src[(size_t) i], sum / (float) n, 0.5f);
            }
        }
        else if ((int) raw (ids::mShape) == ModulationEngine::ShapeSteps)
        {
            const int step = jlimit (0, 15, (int) ((e.position.x - r.getX()) / r.getWidth() * 16.0f));
            const float v = std::round (toValue (e.position.y) * 24.0f) / 24.0f;
            for (int k = 0; k < 4; ++k) t[(size_t) (step * 4 + k)] = v;
        }
        else                                             // freehand, interpolated between events
        {
            const auto from = first ? e.position : lastPos;
            int i0 = toIndex (from.x), i1 = toIndex (e.position.x);
            float v0 = toValue (from.y), v1 = toValue (e.position.y);
            if (i0 > i1) { std::swap (i0, i1); std::swap (v0, v1); }
            for (int i = i0; i <= i1; ++i)
                t[(size_t) i] = i1 == i0 ? v1 : dsp::lerp (v0, v1, (float) (i - i0) / (float) (i1 - i0));
        }

        ctx.processor.setCurve (channel, t);
        repaint();
    }

    void showPresets()
    {
        PopupMenu m;
        m.setLookAndFeel (&getLookAndFeel());
        m.addSectionHeader ("MOTION " + String (channel + 1));
        m.addItem (1, "Flat");
        m.addItem (2, "Ramp Up");
        m.addItem (3, "Ramp Down");
        m.addItem (4, "Sine");
        m.addItem (5, "Triangle");
        m.addItem (6, "Random");
        m.addSeparator();
        m.addItem (7, "Invert");
        m.addItem (8, "Smooth");
        m.addItem (9, "Copy to all channels");
        m.addItem (10, "Reset to default");

        Component::SafePointer<Display> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe] (int result)
        {
            if (safe == nullptr || result == 0) return;
            safe->applyPreset (result);
        });
    }

    void applyPreset (int id)
    {
        constexpr int N = ModulationEngine::curveSize;
        auto t = ctx.processor.getCurve (channel);
        Random rng;
        if (id <= 6 || id == 10) ensureEditable();
        for (int i = 0; i < N; ++i)
        {
            const float x = (float) i / (float) (N - 1);
            switch (id)
            {
                case 1: t[(size_t) i] = 0.5f; break;
                case 2: t[(size_t) i] = x; break;
                case 3: t[(size_t) i] = 1.0f - x; break;
                case 4: t[(size_t) i] = 0.5f - 0.5f * std::cos (dsp::twoPi * x); break;
                case 5: t[(size_t) i] = x < 0.5f ? x * 2.0f : 2.0f - x * 2.0f; break;
                case 6: t[(size_t) i] = (i % 4 == 0) ? rng.nextFloat() : t[(size_t) (i - i % 4)]; break;
                case 7: t[(size_t) i] = 1.0f - t[(size_t) i]; break;
                default: break;
            }
        }
        if (id == 8)
        {
            auto src = t;
            for (int i = 0; i < N; ++i)
            {
                float sum = 0.0f; int n = 0;
                for (int k = jmax (0, i - 2); k <= jmin (N - 1, i + 2); ++k) { sum += src[(size_t) k]; ++n; }
                t[(size_t) i] = sum / (float) n;
            }
        }
        if (id == 10) t = ModulationEngine::defaultCurve (channel);
        if (id == 9)
        {
            for (int c = 0; c < ids::numMotionChannels; ++c) ctx.processor.setCurve (c, t);
        }
        else ctx.processor.setCurve (channel, t);
        repaint();
    }

    UiContext& ctx;
    int channel = 0;
    float phase = 0.0f, value = 0.0f;
    int64 lastSignature = 0;
    Curve startTable {};
    Point<float> lastPos;
};

// =============================================================================
MotionDesignerPanel::MotionDesignerPanel (UiContext& c) : ctx (c)
{
    display = std::make_unique<Display> (ctx);
    addAndMakeVisible (*display);

    for (int i = 0; i < ids::numMotionChannels; ++i)
    {
        auto* b = channelButtons.add (new IlluminatedButton (String (i + 1)));
        b->onClick = [this, i] (const MouseEvent&) { selectChannel (i); };
        b->setTooltip ("Motion channel " + String (i + 1));
        addAndMakeVisible (b);
    }

    shape.setFontHeight (9.5f);
    direction.setFontHeight (9.5f);
    addAndMakeVisible (shape);
    addAndMakeVisible (direction);
    addAndMakeVisible (sync);
    selectChannel (0);
}

MotionDesignerPanel::~MotionDesignerPanel() = default;

void MotionDesignerPanel::selectChannel (int ch)
{
    channel = ch;
    for (int i = 0; i < channelButtons.size(); ++i) channelButtons[i]->setLit (i == ch);
    display->setChannel (ch);
    rebuildControls();
}

void MotionDesignerPanel::rebuildControls()
{
    knobs.clear();
    struct K { const char* suffix; const char* label; };
    for (const auto& k : { K { ids::mRate, "RATE" }, K { ids::mDepth, "DEPTH" }, K { ids::mPhase, "PHASE" },
                           K { ids::mOffset, "OFFSET" }, K { ids::mCurve, "CURVE" }, K { ids::mSmooth, "SMOOTH" } })
    {
        auto* knob = knobs.add (new Knob (ctx, ids::motion (channel, k.suffix), k.label, KnobStyle::Metal));
        knob->setLabelColour (theme::cream.withAlpha (0.75f));
        addAndMakeVisible (knob);
    }

    // Rate shows a musical division while SYNC is on
    auto* syncRaw = ctx.state.getRawParameterValue (ids::motion (channel, ids::mSync));
    auto* rateParam = &ctx.param (ids::motion (channel, ids::mRate));
    knobs[0]->setValueFormatter ([syncRaw, rateParam] (float v)
    {
        if (syncRaw->load() > 0.5f)
            return String (syncDivisions()[(size_t) syncDivisionIndexFromNormalised (rateParam->convertTo0to1 (v))].name);
        return rateParam->getText (rateParam->convertTo0to1 (v), 16);
    });

    shape.attach (ctx.param (ids::motion (channel, ids::mShape)));
    direction.attach (ctx.param (ids::motion (channel, ids::mDirection)));
    sync.attach (ctx.state, ids::motion (channel, ids::mSync));
    resized();
}

void MotionDesignerPanel::refresh()
{
    display->refresh();
    for (auto* k : knobs) k->refresh();

    // channel buttons double as activity meters
    for (int i = 0; i < channelButtons.size(); ++i)
    {
        const float v = ctx.processor.getModulation().getChannelValue (i);
        channelButtons[i]->setSecondaryMark (std::abs (v) > 0.6f ? String::fromUTF8 ("\xc2\xb7") : String());
    }
}

void MotionDesignerPanel::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    auto header = r.removeFromTop (22);
    header.removeFromLeft (150);
    const int bw = 24;
    for (int i = channelButtons.size() - 1; i >= 0; --i)
    {
        channelButtons[i]->setBounds (header.removeFromRight (bw).withSizeKeepingCentre (bw, 22));
        header.removeFromRight (3);
    }

    auto controls = r.removeFromBottom (66);
    r.removeFromBottom (6);
    display->setBounds (r);

    auto right = controls.removeFromRight (190);
    const int kw = controls.getWidth() / juce::jmax (1, knobs.size());
    for (int i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (controls.getX() + i * kw, controls.getY(), kw, 64);

    auto shapeArea = right.removeFromLeft (78);
    shape.setBounds (shapeArea.withSizeKeepingCentre (74, 20).translated (0, -6));
    auto dirArea = right.removeFromLeft (70);
    direction.setBounds (dirArea.withSizeKeepingCentre (66, 20).translated (0, -6));
    sync.setBounds (right.withSizeKeepingCentre (22, 32).translated (0, -6));
}

void MotionDesignerPanel::paint (Graphics& g)
{
    g.setFont (theme::font (9.5f, true, 0.4f));
    theme::drawEngraved (g, "MOTION DESIGNER", { 12.0f, 14.0f, 200.0f, 14.0f }, Justification::left, theme::cream.withAlpha (0.7f), false);

    if (display == nullptr) return;
    const auto d = display->getBounds();
    g.setFont (theme::labelFont());
    const float y = (float) getHeight() - 24.0f;
    const float right = (float) getWidth() - 12.0f;
    theme::drawEngraved (g, "SHAPE", { right - 190.0f, y, 78.0f, 12.0f }, Justification::centred, theme::cream.withAlpha (0.75f), false);
    theme::drawEngraved (g, "DIRECTION", { right - 124.0f, y, 94.0f, 12.0f }, Justification::centred, theme::cream.withAlpha (0.75f), false);
    theme::drawEngraved (g, "SYNC", { right - 42.0f, y, 42.0f, 12.0f }, Justification::centred, theme::cream.withAlpha (0.75f), false);
    ignoreUnused (d);
}
}
