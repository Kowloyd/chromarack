#include "ModulePanel.h"
#include "../Theme.h"

namespace chroma
{
using namespace juce;

// =============================================================================
//  Face — the static panel artwork, cached as an image (re-rendered only on
//  resize or scale change, so knob repaints never redraw the metal).
// =============================================================================
class ModulePanel::Face : public Component
{
public:
    Face (const ModuleDef& d, const ModulePanel& p) : def (d), owner (p)
    {
        setInterceptsMouseClicks (false, false);
        setBufferedToImage (true);
    }

    void paint (Graphics& g) override
    {
        const auto panel = theme::moduleColour (def.index);
        const bool light = theme::isLight (panel);
        const auto b = getLocalBounds().toFloat();
        const auto faceLayout = owner.getLayout();

        // drop shadow into the rack
        g.setColour (Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (b.translated (1.5f, 2.5f), 2.5f);

        // anodised / powder-coated face
        ColourGradient body (panel.brighter (light ? 0.05f : 0.12f), b.getX(), b.getY(),
                             panel.darker (light ? 0.12f : 0.25f), b.getX(), b.getBottom(), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (b, 2.5f);
        theme::drawBrushed (g, b.reduced (1.0f), light ? 0.025f : 0.018f, 77 + def.index);

        // bevel
        g.setColour (Colours::white.withAlpha (light ? 0.35f : 0.12f));
        g.drawLine (b.getX() + 2.0f, b.getY() + 0.6f, b.getRight() - 2.0f, b.getY() + 0.6f, 1.0f);
        g.drawLine (b.getX() + 0.6f, b.getY() + 2.0f, b.getX() + 0.6f, b.getBottom() - 2.0f, 0.8f);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.drawLine (b.getX() + 2.0f, b.getBottom() - 0.6f, b.getRight() - 2.0f, b.getBottom() - 0.6f, 1.0f);
        g.drawLine (b.getRight() - 0.6f, b.getY() + 2.0f, b.getRight() - 0.6f, b.getBottom() - 2.0f, 0.8f);

        // mounting holes + screws (Eurorack rail positions)
        const float sx = 11.0f;
        for (const auto& p : { Point<float> (sx, 8.0f), Point<float> (b.getRight() - sx, 8.0f),
                               Point<float> (sx, b.getBottom() - 8.0f), Point<float> (b.getRight() - sx, b.getBottom() - 8.0f) })
            theme::drawScrew (g, p, 3.6f);

        const auto text = theme::textOn (panel);
        const auto subtle = theme::subtleOn (panel);

        if (faceLayout == Layout::Strip)
        {
            g.setFont (theme::font (9.0f, true, 0.2f));
            theme::drawEngraved (g, def.number + "  " + def.family, { 14.0f, 18.0f, b.getWidth() - 50.0f, 12.0f }, Justification::left, subtle, light);
            g.setFont (theme::font (15.0f, true, 0.12f));
            theme::drawEngraved (g, def.name, { 14.0f, 30.0f, b.getWidth() - 40.0f, 20.0f }, Justification::left, text, light);
            g.setFont (theme::font (8.0f, false, 0.15f));
            theme::drawEngraved (g, "CLICK TO EXPAND", { 0.0f, b.getBottom() - 32.0f, b.getWidth(), 10.0f }, Justification::centred, subtle, light);
            drawMotif (g, { 14.0f, 58.0f, b.getWidth() - 28.0f, 12.0f }, subtle);
            return;
        }

        const bool expanded = faceLayout == Layout::Expanded;
        g.setFont (theme::font (9.0f, true, 0.25f));
        theme::drawEngraved (g, def.number, { 16.0f, 16.0f, 40.0f, 12.0f }, Justification::left, subtle, light);
        g.setFont (theme::font (9.5f, true, 0.45f));
        theme::drawEngraved (g, def.family, { 16.0f, 30.0f, 160.0f, 12.0f }, Justification::left, subtle, light);
        g.setFont (theme::font (expanded ? 24.0f : 19.0f, true, 0.14f));
        theme::drawEngraved (g, def.name, { 15.0f, 42.0f, b.getWidth() - 80.0f, expanded ? 28.0f : 22.0f }, Justification::left, text, light);

        // hairline under the header
        g.setColour (subtle.withMultipliedAlpha (0.5f));
        g.drawLine (16.0f, 74.0f, b.getRight() - 16.0f, 74.0f, 0.6f);

        drawMotif (g, { 16.0f, 78.0f, b.getWidth() - 32.0f, 10.0f }, subtle);

        g.setFont (theme::font (7.5f, false, 0.3f));
        theme::drawEngraved (g, def.tagline.toUpperCase(), { 0.0f, b.getBottom() - 24.0f, b.getWidth(), 10.0f }, Justification::centred, subtle, light);
    }

private:
    void drawMotif (Graphics& g, Rectangle<float> r, Colour c) const
    {
        Random rng (def.index * 31 + 7);
        g.setColour (c.withMultipliedAlpha (0.6f));
        switch (def.motif)
        {
            case Motif::Grain:     // scattered grains
                for (int i = 0; i < (int) (r.getWidth() / 3.0f); ++i)
                {
                    const float d = 0.6f + rng.nextFloat() * 1.6f;
                    g.fillEllipse (r.getX() + rng.nextFloat() * r.getWidth(), r.getY() + rng.nextFloat() * r.getHeight(), d, d);
                }
                break;
            case Motif::Capture:   // rising envelope
            {
                Path p;
                p.startNewSubPath (r.getX(), r.getBottom());
                p.quadraticTo (r.getX() + r.getWidth() * 0.12f, r.getY(), r.getX() + r.getWidth() * 0.25f, r.getY() + 1.0f);
                p.lineTo (r.getX() + r.getWidth() * 0.7f, r.getY() + 1.0f);
                p.quadraticTo (r.getX() + r.getWidth() * 0.82f, r.getY() + 2.0f, r.getRight(), r.getBottom());
                g.strokePath (p, PathStrokeType (0.8f));
                break;
            }
            case Motif::Loss:      // decaying bit blocks
            {
                float x = r.getX();
                for (int i = 0; x < r.getRight() - 4.0f; ++i)
                {
                    const float h = r.getHeight() * (1.0f - (float) i * 0.045f);
                    if (rng.nextFloat() > 0.15f) g.fillRect (x, r.getBottom() - jmax (1.0f, h), 3.0f, jmax (1.0f, h));
                    x += 5.0f;
                }
                break;
            }
            case Motif::Media:     // two reels joined by tape
            {
                const float rr = r.getHeight() * 0.5f;
                const Point<float> a (r.getX() + rr, r.getCentreY()), b (r.getRight() - rr, r.getCentreY());
                for (auto p : { a, b })
                {
                    g.drawEllipse (p.x - rr, p.y - rr, rr * 2.0f, rr * 2.0f, 0.7f);
                    g.fillEllipse (p.x - 1.2f, p.y - 1.2f, 2.4f, 2.4f);
                }
                g.drawLine (a.x, r.getBottom(), b.x, r.getBottom(), 0.7f);
                break;
            }
            case Motif::Loop:      // closed loop arrow
            {
                Path p;
                p.addRoundedRectangle (r.reduced (r.getWidth() * 0.3f, 1.0f), r.getHeight() * 0.4f);
                g.strokePath (p, PathStrokeType (0.8f));
                break;
            }
            case Motif::Time:      // ruler
                for (int i = 0; (float) i * 4.0f < r.getWidth(); ++i)
                {
                    const float h = (i % 8 == 0) ? r.getHeight() : (i % 4 == 0 ? r.getHeight() * 0.6f : r.getHeight() * 0.3f);
                    g.fillRect (r.getX() + (float) i * 4.0f, r.getBottom() - h, 0.7f, h);
                }
                break;
        }
    }

    const ModuleDef& def;
    const ModulePanel& owner;
};

// =============================================================================
//  Loop status window
// =============================================================================
class ModulePanel::LoopStatus : public Component
{
public:
    explicit LoopStatus (const ChromaRackAudioProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }

    void refresh()
    {
        const auto& loop = proc.getLoop();
        const auto s = loop.getState();
        const float pos = loop.getPositionNorm();
        const float len = loop.getLengthSeconds();
        const bool blink = (Time::getMillisecondCounter() / 400) % 2 == 0;
        if (s != state || std::abs (pos - position) > 0.003f || std::abs (len - length) > 0.05f || blink != blinkOn)
        {
            state = s; position = pos; length = len; blinkOn = blink;
            repaint();
        }
    }

    void paint (Graphics& g) override
    {
        using S = LoopModule::State;
        auto r = getLocalBounds().toFloat();
        theme::drawRecess (g, r, 3.0f);
        r = r.reduced (8.0f, 5.0f);

        String label = "EMPTY";
        Colour colour = theme::cream.withAlpha (0.35f);
        switch (state)
        {
            case S::Recording:   label = "REC";  colour = theme::recRed; break;
            case S::Playing:     label = "PLAY"; colour = theme::creamGlow; break;
            case S::Overdubbing: label = "DUB";  colour = Colour (0xffe0a96d); break;
            case S::Stopped:     label = "STOP"; colour = theme::cream.withAlpha (0.55f); break;
            case S::Empty:       break;
        }

        if (state == S::Recording && blinkOn)
        {
            g.setColour (theme::recRed);
            g.fillEllipse (r.getX(), r.getCentreY() - 3.0f, 6.0f, 6.0f);
        }
        g.setFont (theme::font (9.5f, true, 0.15f));
        g.setColour (colour);
        g.drawText (label, r.withTrimmedLeft (10.0f).withWidth (40.0f), Justification::centredLeft, false);

        g.setFont (theme::font (9.0f));
        g.setColour (theme::cream.withAlpha (0.6f));
        g.drawText (state == S::Empty ? String ("--") : String (length, 1) + " s", r.removeFromRight (40.0f), Justification::centredRight, false);

        auto bar = r.withTrimmedLeft (52.0f).withSizeKeepingCentre (r.getWidth() - 56.0f, 3.0f);
        g.setColour (theme::cream.withAlpha (0.1f));
        g.fillRoundedRectangle (bar, 1.5f);
        if (state != S::Empty)
        {
            g.setColour (colour.withAlpha (0.85f));
            g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * jlimit (0.0f, 1.0f, position)), 1.5f);
        }
    }

private:
    const ChromaRackAudioProcessor& proc;
    LoopModule::State state = LoopModule::State::Empty;
    float position = 0.0f, length = 0.0f;
    bool blinkOn = false;
};

// =============================================================================
//  Read-out display for the expanded view
// =============================================================================
class ModulePanel::Readout : public Component
{
public:
    Readout (UiContext& c, const ModuleDef& d) : ctx (c), def (d) { setInterceptsMouseClicks (false, false); }

    void paint (Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        theme::drawRecess (g, r, 4.0f);
        r = r.reduced (12.0f, 10.0f);

        g.setFont (theme::font (8.5f, true, 0.3f));
        g.setColour (theme::cream.withAlpha (0.4f));
        g.drawText ("PARAMETERS", r.removeFromTop (14.0f), Justification::left, false);
        r.removeFromTop (4.0f);

        const auto& mod = ctx.processor.getModulation();
        auto row = [&] (const String& id, const String& label)
        {
            auto* p = ctx.state.getParameter (id);
            if (p == nullptr) return;
            auto line = r.removeFromTop (15.0f);
            g.setFont (theme::font (9.5f, false, 0.08f));
            g.setColour (theme::cream.withAlpha (0.5f));
            g.drawText (label, line, Justification::left, false);

            const auto target = modTargetForParam (id);
            const float off = target == ModTarget::None ? 0.0f : mod.getTargetOffsetUi ((int) target);
            if (std::abs (off) > 0.005f)
            {
                g.setColour (theme::seaPine);
                g.drawText ((off > 0 ? "+" : "") + String (roundToInt (off * 100.0f)) + "%",
                            line.withTrimmedRight (70.0f), Justification::right, false);
            }
            g.setColour (theme::creamGlow.withAlpha (0.9f));
            g.drawText (p->getCurrentValueAsText(), line, Justification::right, false);
        };

        for (const auto& rowDefs : def.rows)
            for (const auto& c : rowDefs) row (c.paramId, c.label);
        for (const auto& c : def.buttons)
        {
            auto line = r.removeFromTop (15.0f);
            const bool on = ctx.state.getRawParameterValue (c.paramId)->load() > 0.5f;
            g.setFont (theme::font (9.5f, false, 0.08f));
            g.setColour (theme::cream.withAlpha (0.5f));
            g.drawText (c.label, line, Justification::left, false);
            g.setColour (on ? theme::creamGlow : theme::cream.withAlpha (0.3f));
            g.drawText (on ? "ON" : "OFF", line, Justification::right, false);
        }

        // matrix assignments that touch this module
        r.removeFromTop (8.0f);
        g.setFont (theme::font (8.5f, true, 0.3f));
        g.setColour (theme::cream.withAlpha (0.4f));
        g.drawText ("MODULATION", r.removeFromTop (14.0f), Justification::left, false);

        const auto sources = modSourceNames();
        int shown = 0;
        for (int s = 0; s < ids::numModSlots && r.getHeight() > 14.0f; ++s)
        {
            const int src = (int) ctx.state.getRawParameterValue (ids::modSource (s))->load();
            const int dst = (int) ctx.state.getRawParameterValue (ids::modDest (s))->load();
            const float amt = ctx.state.getRawParameterValue (ids::modAmount (s))->load();
            if (src <= 0 || dst <= 0 || ctx.state.getRawParameterValue (ids::modEnabled (s))->load() < 0.5f) continue;
            bool mine = false;
            for (const auto& rowDefs : def.rows)
                for (const auto& c : rowDefs)
                    if (modTargetInfo (dst).paramId != nullptr && c.paramId == modTargetInfo (dst).paramId) mine = true;
            if (! mine) continue;

            auto line = r.removeFromTop (15.0f);
            g.setFont (theme::font (9.5f));
            g.setColour (theme::cream.withAlpha (0.6f));
            g.drawText (sources[src] + "  >  " + String (modTargetInfo (dst).name), line, Justification::left, true);
            g.setColour (amt >= 0 ? theme::creamGlow : theme::seaPine);
            g.drawText ((amt > 0 ? "+" : "") + String (roundToInt (amt * 100.0f)) + "%", line, Justification::right, false);
            ++shown;
        }
        if (shown == 0)
        {
            g.setFont (theme::font (9.0f));
            g.setColour (theme::cream.withAlpha (0.25f));
            g.drawText ("no assignments", r.removeFromTop (15.0f), Justification::left, false);
        }
    }

private:
    UiContext& ctx;
    const ModuleDef& def;
};

// =============================================================================
//  Toggle switch with engraved caption
// =============================================================================
namespace
{
    class CaptionedToggle : public Component
    {
    public:
        CaptionedToggle (AudioProcessorValueTreeState& s, const String& id, const String& caption, Colour textColour)
            : text (caption), colour (textColour)
        {
            toggle.attach (s, id);
            addAndMakeVisible (toggle);
        }
        void resized() override
        {
            auto r = getLocalBounds();
            r.removeFromBottom (14);
            toggle.setBounds (r.withSizeKeepingCentre (24, jmin (34, r.getHeight())));
        }
        void paint (Graphics& g) override
        {
            g.setFont (theme::labelFont());
            const bool light = colour.getPerceivedBrightness() < 0.5f;
            theme::drawEngraved (g, text, getLocalBounds().removeFromBottom (13).toFloat(), Justification::centred, colour, light);
        }
    private:
        ToggleSwitch toggle;
        String text;
        Colour colour;
    };
}

// =============================================================================
ModulePanel::ModulePanel (UiContext& c, const ModuleDef& d) : ctx (c), def (d)
{
    face = std::make_unique<Face> (def, *this);
    addAndMakeVisible (*face);

    const auto panel = theme::moduleColour (def.index);
    const auto text = theme::textOn (panel);

    power.attach (ctx.state, def.onParam);
    addAndMakeVisible (power);
    led.setLedColour (theme::creamGlow);
    addAndMakeVisible (led);

    for (const auto& rowDefs : def.rows)
    {
        std::vector<Knob*> row;
        for (const auto& cd : rowDefs)
        {
            auto* k = knobs.add (new Knob (ctx, cd.paramId, cd.label, cd.style));
            k->setLabelColour (text);
            addAndMakeVisible (k);
            row.push_back (k);
        }
        knobRows.push_back (row);
    }

    for (const auto& cd : def.buttons)
    {
        if (cd.type == ControlType::Toggle)
        {
            buttonControls.add (new CaptionedToggle (ctx.state, cd.paramId, cd.label, text));
        }
        else
        {
            auto* b = new IlluminatedButton (cd.label, false);
            b->setColour (Label::textColourId, text);
            b->attach (ctx.param (cd.paramId), cd.type == ControlType::MomentaryButton ? IlluminatedButton::Mode::Momentary
                                                                                        : IlluminatedButton::Mode::TapOrHold);
            if (cd.paramId == ids::loopRecord) b->setAccent (Colour (0xffffc9a8));
            buttonControls.add (b);
        }
        addAndMakeVisible (buttonControls.getLast());
    }

    stripMix = std::make_unique<Knob> (ctx, def.mixParam, "MIX", KnobStyle::Cream);
    stripMix->setLabelColour (text);
    addChildComponent (*stripMix);

    if (def.index == Loop)
    {
        loopStatus = std::make_unique<LoopStatus> (ctx.processor);
        addAndMakeVisible (*loopStatus);
    }

    readout = std::make_unique<Readout> (ctx, def);
    addChildComponent (*readout);
    setTooltip ("Drag the header to move this module in the signal chain (left = first)");
}

ModulePanel::~ModulePanel() = default;

void ModulePanel::setLayout (Layout l)
{
    if (layout == l) return;
    layout = l;
    resized();
    face->repaint();
    repaint();
}

void ModulePanel::setSelected (bool s)
{
    if (selected != s) { selected = s; repaint(); }
}

float ModulePanel::rowHeight (ControlType t)
{
    switch (t)
    {
        case ControlType::KnobLarge:  return 86.0f;
        case ControlType::KnobMedium: return 70.0f;
        case ControlType::KnobSmall:
        case ControlType::Button:
        case ControlType::MomentaryButton:
        case ControlType::Toggle:
        default:                      return 58.0f;
    }
}

float ModulePanel::placeRows (Rectangle<float> area, int firstRow, int lastRow, float scale)
{
    float total = 0.0f;
    for (int r = firstRow; r < lastRow; ++r)
        total += rowHeight (def.rows[(size_t) r].front().type) * scale;

    const int count = lastRow - firstRow;
    const float gap = count > 0 ? jmax (0.0f, (area.getHeight() - total) / (float) (count + 1)) : 0.0f;
    float y = area.getY() + gap * 0.6f;

    for (int r = firstRow; r < lastRow; ++r)
    {
        const auto& row = knobRows[(size_t) r];
        const float h = rowHeight (def.rows[(size_t) r].front().type) * scale;
        const float cellW = area.getWidth() / (float) row.size();
        for (size_t i = 0; i < row.size(); ++i)
        {
            const float w = jmin (cellW, h + 8.0f);
            row[i]->setBounds (Rectangle<float> (area.getX() + cellW * (float) i + (cellW - w) * 0.5f, y, w, h).toNearestInt());
            row[i]->setVisible (true);
        }
        y += h + gap;
    }
    return y;
}

void ModulePanel::placeButtons (Rectangle<float> area)
{
    if (buttonControls.isEmpty()) return;
    const float cellW = area.getWidth() / (float) buttonControls.size();
    for (int i = 0; i < buttonControls.size(); ++i)
    {
        auto cell = Rectangle<float> (area.getX() + cellW * (float) i, area.getY(), cellW, area.getHeight());
        buttonControls[i]->setBounds (cell.withSizeKeepingCentre (jmin (cellW - 2.0f, 90.0f), area.getHeight()).toNearestInt());
        buttonControls[i]->setVisible (true);
    }
}

void ModulePanel::resized()
{
    face->setBounds (getLocalBounds());
    switch (layout)
    {
        case Layout::Compact:  layoutCompact();  break;
        case Layout::Expanded: layoutExpanded(); break;
        case Layout::Strip:    layoutStrip();    break;
    }
}

void ModulePanel::layoutCompact()
{
    const auto b = getLocalBounds().toFloat();
    power.setBounds ((int) b.getRight() - 40, 14, 24, 34);
    led.setBounds ((int) b.getRight() - 58, 24, 14, 14);
    stripMix->setVisible (false);
    readout->setVisible (false);

    auto area = b.withTrimmedTop (92.0f).withTrimmedBottom (30.0f).reduced (8.0f, 0.0f);
    const float buttonsH = buttonControls.isEmpty() ? 0.0f : 50.0f;
    auto buttonArea = area.removeFromBottom (buttonsH);
    if (loopStatus != nullptr)
    {
        loopStatus->setBounds (area.removeFromBottom (30.0f).reduced (6.0f, 3.0f).toNearestInt());
        loopStatus->setVisible (true);
        area.removeFromBottom (6.0f);
    }
    placeRows (area, 0, (int) knobRows.size(), 1.0f);
    placeButtons (buttonArea);
}

void ModulePanel::layoutExpanded()
{
    const auto b = getLocalBounds().toFloat();
    power.setBounds ((int) b.getRight() - 44, 16, 26, 38);
    led.setBounds ((int) b.getRight() - 64, 28, 14, 14);
    stripMix->setVisible (false);

    auto area = b.withTrimmedTop (94.0f).withTrimmedBottom (32.0f).reduced (14.0f, 0.0f);
    auto readArea = area.removeFromRight (area.getWidth() * 0.32f);
    readout->setBounds (readArea.reduced (6.0f, 4.0f).toNearestInt());
    readout->setVisible (true);

    auto left  = area.removeFromLeft (area.getWidth() * 0.52f);
    auto right = area;

    const int rows = (int) knobRows.size();
    const int split = jmin (2, rows);
    placeRows (left, 0, split, 1.25f);

    const float buttonsH = buttonControls.isEmpty() ? 0.0f : 58.0f;
    auto buttonArea = right.removeFromBottom (buttonsH);
    if (loopStatus != nullptr)
    {
        loopStatus->setBounds (right.removeFromBottom (34.0f).reduced (6.0f, 3.0f).toNearestInt());
        loopStatus->setVisible (true);
    }
    placeRows (right, split, rows, 1.2f);
    placeButtons (buttonArea);
}

void ModulePanel::layoutStrip()
{
    const auto b = getLocalBounds().toFloat();
    power.setBounds ((int) b.getRight() - 36, 14, 22, 32);
    led.setBounds ((int) b.getRight() - 36, 52, 22, 14);

    for (auto* k : knobs) k->setVisible (false);
    for (auto* c : buttonControls) c->setVisible (false);
    readout->setVisible (false);
    if (loopStatus != nullptr) loopStatus->setVisible (false);

    stripMix->setBounds (Rectangle<float> (jmin (b.getWidth() - 20.0f, 96.0f), 110.0f).withCentre (b.getCentre()).toNearestInt());
    stripMix->setVisible (true);
}

void ModulePanel::paintOverChildren (Graphics& g)
{
    // engraved hairlines separating the parameter groups (rows) of the panel
    if (layout != Layout::Strip)
    {
        std::vector<Rectangle<int>> groups;
        for (const auto& row : knobRows)
        {
            Rectangle<int> r;
            for (auto* k : row) r = r.isEmpty() ? k->getBounds() : r.getUnion (k->getBounds());
            groups.push_back (r);
        }
        Rectangle<int> buttonsBounds;
        for (auto* b : buttonControls) buttonsBounds = buttonsBounds.isEmpty() ? b->getBounds() : buttonsBounds.getUnion (b->getBounds());
        if (! buttonsBounds.isEmpty()) groups.push_back (buttonsBounds);

        const auto panel = theme::moduleColour (def.index);
        const bool light = theme::isLight (panel);
        for (size_t i = 0; i + 1 < groups.size(); ++i)
        {
            const auto& a = groups[i];
            const auto& b = groups[i + 1];
            if (b.getY() <= a.getBottom() || b.getX() > a.getRight() || b.getRight() < a.getX()) continue;  // different column
            const float y = (float) (a.getBottom() + b.getY()) * 0.5f;
            const float x0 = (float) jmin (a.getX(), b.getX()) + 6.0f;
            const float x1 = (float) jmax (a.getRight(), b.getRight()) - 6.0f;
            g.setColour (Colours::black.withAlpha (light ? 0.16f : 0.32f));
            g.fillRect (x0, y, x1 - x0, 0.8f);
            g.setColour (Colours::white.withAlpha (light ? 0.30f : 0.05f));
            g.fillRect (x0, y + 0.8f, x1 - x0, 0.8f);
        }
    }

    if (selected && layout == Layout::Compact)
    {
        g.setColour (theme::creamGlow.withAlpha (0.55f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 2.5f, 1.2f);
    }
}

void ModulePanel::mouseMove (const MouseEvent& e)
{
    setMouseCursor (e.y < headerHeight ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor);
}

void ModulePanel::mouseDown (const MouseEvent& e)
{
    headerPress = e.y < headerHeight && e.mods.isLeftButtonDown();
    draggingHeader = false;
}

void ModulePanel::mouseDrag (const MouseEvent& e)
{
    if (! headerPress || onHeaderDrag == nullptr) return;
    if (! draggingHeader)
    {
        if (e.getDistanceFromDragStart() < 5) return;
        draggingHeader = true;
        onHeaderDrag (def.index, e, DragPhase::Start);
    }
    onHeaderDrag (def.index, e, DragPhase::Move);
}

void ModulePanel::mouseUp (const MouseEvent& e)
{
    if (draggingHeader)
    {
        draggingHeader = false;
        if (onHeaderDrag) onHeaderDrag (def.index, e, DragPhase::End);
        return;
    }
    if (e.mouseWasClicked() && onSelect) onSelect (def.index);
}

void ModulePanel::refresh()
{
    const auto& module = ctx.processor.getModule (def.index);
    const bool on = module.isEnabled();
    led.setLevel (on ? 0.35f + 0.65f * jlimit (0.0f, 1.0f, module.getActivity() * 2.5f) : 0.0f);

    for (auto* k : knobs) if (k->isVisible()) k->refresh();
    if (stripMix->isVisible()) stripMix->refresh();
    if (loopStatus != nullptr && loopStatus->isVisible()) loopStatus->refresh();
    if (readout->isVisible() && ++refreshCounter % 3 == 0) readout->repaint();
}
}
