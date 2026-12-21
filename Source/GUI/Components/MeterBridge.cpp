#include "MeterBridge.h"
#include "../Theme.h"

namespace chroma
{
MeterBridge::MeterBridge() { setInterceptsMouseClicks (false, false); }

float MeterBridge::toNorm (float gain)
{
    const float db = 20.0f * std::log10 (std::max (gain, 1.0e-5f));
    return juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 51.0f);       // -48 … +3 dB
}

void MeterBridge::setLevels (const std::array<float, 4>& peaks)
{
    bool changed = false;
    for (size_t i = 0; i < 4; ++i)
    {
        const float n = toNorm (peaks[i]);
        const float next = n > display[i] ? n : std::max (n, display[i] - 0.025f);   // smooth fall
        if (std::abs (next - display[i]) > 0.001f) changed = true;
        display[i] = next;
        if (n >= hold[i]) { hold[i] = n; holdTimer[i] = 30; }
        else if (--holdTimer[i] <= 0) hold[i] = std::max (0.0f, hold[i] - 0.02f);
    }
    if (changed) repaint();
}

void MeterBridge::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    theme::drawRecess (g, r, 4.0f);
    r = r.reduced (10.0f, 8.0f);

    static const char* labels[4] = { "IN L", "IN R", "OUT L", "OUT R" };
    const float rowH = r.getHeight() / 4.0f;
    const float labelW = 38.0f;
    const float barX = r.getX() + labelW;
    const float barW = r.getWidth() - labelW;
    const float segW = barW / (float) segments;

    for (int ch = 0; ch < 4; ++ch)
    {
        const float y = r.getY() + rowH * (float) ch + (ch >= 2 ? 2.0f : -1.0f);
        g.setFont (theme::font (8.5f, true, 0.12f));
        g.setColour (theme::cream.withAlpha (0.45f));
        g.drawText (labels[ch], juce::Rectangle<float> (r.getX(), y, labelW, rowH), juce::Justification::centredLeft, false);

        const int lit = juce::roundToInt (display[(size_t) ch] * segments);
        const int peakSeg = juce::jlimit (0, segments - 1, juce::roundToInt (hold[(size_t) ch] * segments) - 1);
        for (int s = 0; s < segments; ++s)
        {
            const float frac = (float) s / (float) segments;
            const auto colour = frac > 0.93f ? theme::recRed : (frac > 0.78f ? theme::creamGlow : theme::meterGreen);
            const bool on = s < lit || (s == peakSeg && hold[(size_t) ch] > 0.02f);
            const auto seg = juce::Rectangle<float> (barX + segW * (float) s + 0.8f, y + rowH * 0.3f, segW - 1.6f, rowH * 0.42f);
            g.setColour (on ? colour.withAlpha (0.92f) : colour.withAlpha (0.08f));
            g.fillRoundedRectangle (seg, 0.8f);
        }
    }

    // dB scale under the bridge
    g.setFont (theme::font (7.5f));
    g.setColour (theme::cream.withAlpha (0.3f));
    for (const int db : { -48, -24, -12, -6, 0 })
    {
        const float x = barX + barW * ((float) db + 48.0f) / 51.0f;
        g.drawText (juce::String (db), juce::Rectangle<float> (x - 12.0f, r.getBottom() - 1.0f, 24.0f, 9.0f), juce::Justification::centred, false);
    }
}
}
