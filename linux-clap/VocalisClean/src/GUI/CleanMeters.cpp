// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "CleanMeters.h"
#include "Branding/VocalisColours.h"
#include "Branding/VocalisTypography.h"
#include "Components/VocalisHardwareScrew.h"

#include <algorithm>
#include <cmath>

namespace
{
using namespace juce;
constexpr float scaleFloorDb = 60.0f;
const Colour meterGreen{0xff5afb1f};

void label(Graphics &g, const String &text, Rectangle<float> area, float height,
           vocalis::branding::TextRole role, Colour colour,
           Justification justification = Justification::centred,
           bool bold = false)
{
    g.setColour(colour);
    g.setFont(vocalis::branding::font(role, height, bold));
    g.drawText(text, area, justification, false);
}

void drawReadout(Graphics &g, Rectangle<float> bounds, const String &value)
{
    g.setColour(Colours::black.withAlpha(.6f));
    g.fillRoundedRectangle(bounds.translated(2.0f, 3.0f), 8.0f);
    g.setColour(Colour(0xff091725));
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(vocalis::branding::riderBlueAccent);
    g.drawRoundedRectangle(bounds, 8.0f, 2.0f);
    g.setColour(vocalis::branding::panelBorder.withAlpha(.65f));
    g.drawRoundedRectangle(bounds.reduced(3.0f), 6.0f, 1.0f);
    label(g, value, bounds.reduced(7.0f, 2.0f), 42.0f,
          vocalis::branding::TextRole::NumericDisplay,
          vocalis::branding::primaryText, Justification::centred, false);
}
}

void GainReductionMeter::setGainReductionDb(float signedDb) noexcept
{
    if (std::isfinite(signedDb))
        db = std::clamp(signedDb, -48.0f, 0.0f);
    repaint();
}

void GainReductionMeter::paint(juce::Graphics &g)
{
    using namespace juce;
    const auto bounds = getLocalBounds().toFloat();

    // The reference's dedicated recessed panel, with a fine blue-metallic rim.
    g.setColour(Colours::black.withAlpha(.44f));
    g.fillRoundedRectangle(bounds.expanded(4.0f).translated(0.0f, 5.0f), 27.0f);
    {
        Graphics::ScopedSaveState save(g);
        Path clip;
        clip.addRoundedRectangle(bounds, 24.0f);
        g.reduceClipRegion(clip);
        g.setGradientFill(vocalis::branding::smoothBlueGradient(bounds));
        g.fillRect(bounds);
    }
    g.setColour(vocalis::branding::riderBlueAccent);
    g.drawRoundedRectangle(bounds, 24.0f, 2.2f);
    g.setColour(vocalis::branding::panelBorder.withAlpha(.55f));
    g.drawRoundedRectangle(bounds.reduced(4.0f), 20.0f, 1.1f);
    g.setColour(Colour(0xff07121c).withAlpha(.72f));
    g.drawRoundedRectangle(bounds.reduced(8.0f), 17.0f, 1.0f);

    const float screwInsetX = 34.0f;
    const float screwInsetY = 38.0f;
    for (const auto centre : {Point<float>{screwInsetX, screwInsetY},
                              {bounds.getRight() - screwInsetX, screwInsetY},
                              {screwInsetX, bounds.getBottom() - screwInsetY},
                              {bounds.getRight() - screwInsetX,
                               bounds.getBottom() - screwInsetY}})
        vocalis::components::drawHardwareScrew(
            g, centre, vocalis::components::ScrewSize::Medium, screwScale);

    // Reference geometry: one left-hand dB scale, a segmented vertical meter,
    // and a single numerical readout below. The processor itself remains
    // measured/clamped at -48 dB; the drawing provides 12 dB of visual headroom.
    constexpr float trackTop = 118.0f;
    constexpr float trackBottom = 904.0f;
    constexpr float trackWidth = 84.0f;
    const float trackX = bounds.getWidth() * .56f - trackWidth * .5f;
    const Rectangle<float> track{trackX, trackTop, trackWidth, trackBottom - trackTop};
    g.setColour(Colour(0xff020911));
    g.fillRoundedRectangle(track, 7.0f);
    g.setColour(Colour(0xff496a83));
    g.drawRoundedRectangle(track, 7.0f, 2.0f);
    g.setColour(Colour(0xff0a1520));
    g.fillRoundedRectangle(track.reduced(6.0f), 4.0f);

    for (int tick = 0; tick <= 60; tick += 6)
    {
        const float y = trackTop + float(tick) / scaleFloorDb * (trackBottom - trackTop);
        const bool major = tick % 12 == 0;
        const float length = major ? 21.0f : 11.0f;
        g.setColour(major ? vocalis::branding::secondaryText
                          : vocalis::branding::border.withAlpha(.8f));
        g.drawLine(track.getX() - 15.0f - length, y, track.getX() - 15.0f, y,
                   major ? 2.0f : 1.5f);
        if (major)
        {
            const int dbLabel = -tick;
            label(g, String(dbLabel), {13.0f, y - 22.0f, track.getX() - 57.0f, 44.0f},
                  31.0f, vocalis::branding::TextRole::MeterScale,
                  vocalis::branding::secondaryText, Justification::centredRight);
        }
    }

    constexpr int segmentCount = 30;
    constexpr float segmentGap = 6.0f;
    const float segmentHeight = (track.getHeight() - 22.0f -
                                 float(segmentCount - 1) * segmentGap) /
                                float(segmentCount);
    const float measured = std::clamp(-db, 0.0f, 48.0f);
    const float activeHeight = measured / scaleFloorDb * (track.getHeight() - 16.0f);
    for (int segment = 0; segment < segmentCount; ++segment)
    {
        const float y = track.getY() + 8.0f + float(segment) * (segmentHeight + segmentGap);
        const bool active = y - track.getY() < activeHeight;
        g.setColour(active ? meterGreen : meterGreen.darker(3.4f));
        g.fillRoundedRectangle(track.getX() + 12.0f, y, track.getWidth() - 24.0f,
                               segmentHeight, 2.2f);
    }

    const Rectangle<float> readout{(bounds.getWidth() - 204.0f) * .5f,
                                   964.0f, 204.0f, 64.0f};
    drawReadout(g, readout, String(db, 1) + " dB");
}
