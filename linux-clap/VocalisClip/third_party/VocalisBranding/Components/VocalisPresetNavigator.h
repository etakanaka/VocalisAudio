// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "../Branding/VocalisColours.h"
#include "../Branding/VocalisTypography.h"
#include <functional>

namespace vocalis::components
{
inline int wrappedPresetIndex(int current, int delta, int count) noexcept
{
    if (count <= 0)
        return 0;
    const auto n = static_cast<long long>(count);
    auto index = static_cast<long long>(current) % n;
    if (index < 0)
        index += n;
    auto step = static_cast<long long>(delta) % n;
    index = (index + step + n) % n;
    return static_cast<int>(index);
}

class PresetNavigatorLook final : public juce::LookAndFeel_V4
{
  public:
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override
    {
        return branding::primary(true);
    }

    void drawButtonBackground(juce::Graphics &g, juce::Button &button,
                              const juce::Colour &, bool highlighted, bool down) override
    {
        auto r = button.getLocalBounds().toFloat().reduced(1.5f);
        const auto top = down ? juce::Colour(0xffaab1b4)
                              : highlighted ? juce::Colour(0xfff0f0ee)
                                            : juce::Colour(0xffe6e8e5);
        const auto bottom = down ? juce::Colour(0xff6e7983)
                                 : juce::Colour(0xff90999f);
        g.setColour(juce::Colours::black.withAlpha(.5f));
        g.fillRoundedRectangle(r.translated(0, 1.5f), 4);
        g.setGradientFill({top, r.getTopLeft(), bottom, r.getBottomRight(), false});
        g.fillRoundedRectangle(r, 4);
        g.setColour(juce::Colour(0xff14232c));
        g.drawRoundedRectangle(r, 4, 1);
        g.setColour(juce::Colours::white.withAlpha(highlighted ? .7f : .42f));
        g.drawLine(r.getX() + 3, r.getY() + 1.5f, r.getRight() - 3, r.getY() + 1.5f, .8f);
    }

    void drawButtonText(juce::Graphics &g, juce::TextButton &button, bool, bool) override
    {
        auto r = button.getLocalBounds().toFloat().reduced(1);
        const auto centre = r.getCentre();
        const bool isPrevious = button.getName() == "presetPrevious";
        const float direction = isPrevious ? -1.0f : 1.0f;
        juce::Path arrow;
        arrow.startNewSubPath(centre.x - direction * 3.5f, centre.y - 6.0f);
        arrow.lineTo(centre.x + direction * 3.5f, centre.y);
        arrow.lineTo(centre.x - direction * 3.5f, centre.y + 6.0f);
        const auto stroke = juce::PathStrokeType(2.1f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded);
        g.setColour(juce::Colour(0xff53616a).withAlpha(.75f));
        g.strokePath(arrow, stroke, juce::AffineTransform::translation(0.6f, 0.8f));
        g.setColour(juce::Colour(0xff14212b));
        g.strokePath(arrow, stroke);
    }
};

class VocalisPresetNavigator final : public juce::Component
{
  public:
    VocalisPresetNavigator()
    {
        addAndMakeVisible(previous);
        addAndMakeVisible(name);
        addAndMakeVisible(next);
        // The chevrons are drawn as vector paths so they stay legible across
        // embedded-font versions, host scaling and Linux font backends.
        previous.setButtonText({});
        next.setButtonText({});
        previous.setName("presetPrevious");
        next.setName("presetNext");
        previous.setTitle("Previous preset");
        next.setTitle("Next preset");
        previous.setTooltip("Previous preset");
        next.setTooltip("Next preset");
        previous.setWantsKeyboardFocus(true);
        next.setWantsKeyboardFocus(true);
        previous.setLookAndFeel(&look);
        next.setLookAndFeel(&look);
        name.setName("presetName");
        name.setJustificationType(juce::Justification::centred);
        name.setColour(juce::Label::textColourId, branding::primaryText);
        name.setMinimumHorizontalScale(1.0f);
        name.setInterceptsMouseClicks(false, false);
        setPresetFontHeight(22.0f);
        setName("presetNavigator");
    }

    ~VocalisPresetNavigator() override
    {
        previous.setLookAndFeel(nullptr);
        next.setLookAndFeel(nullptr);
    }

    void setPresetName(const juce::String &text)
    {
        fullPresetName = text;
        updatePresetLabel();
    }

    void setAccessibleName(const juce::String &text)
    {
        previous.setTitle("Previous preset: " + text);
        next.setTitle("Next preset: " + text);
    }

    void setPresetFontHeight(float height)
    {
        name.setFont(branding::font(branding::TextRole::PresetName, height, true));
        updatePresetLabel();
    }

    void onPrevious(std::function<void()> callback) { previous.onClick = std::move(callback); }
    void onNext(std::function<void()> callback) { next.onClick = std::move(callback); }

    juce::Button &previousButton() noexcept { return previous; }
    juce::Button &nextButton() noexcept { return next; }
    const juce::Label &presetLabel() const noexcept { return name; }
    const juce::String &getFullPresetName() const noexcept { return fullPresetName; }

    void resized() override
    {
        auto area = getLocalBounds();
        const int arrowWidth = juce::jmin(area.getHeight(), juce::roundToInt(area.getWidth() * .17f));
        previous.setBounds(area.removeFromLeft(arrowWidth));
        next.setBounds(area.removeFromRight(arrowWidth));
        name.setBounds(area.reduced(5, 0));
        updatePresetLabel();
    }

  private:
    juce::String fullPresetName;
    PresetNavigatorLook look;
    juce::TextButton previous, next;
    juce::Label name;

    void updatePresetLabel()
    {
        name.setTooltip(fullPresetName);
        auto visible = fullPresetName;
        const auto font = name.getFont();
        const float available = juce::jmax(0, name.getWidth() - 8);
        if (available > 0.0f && juce::GlyphArrangement::getStringWidth(font, visible) > available)
        {
            const juce::String ellipsis = juce::String::charToString(0x2026);
            while (visible.isNotEmpty() &&
                   juce::GlyphArrangement::getStringWidth(font, visible + ellipsis) > available)
                visible = visible.dropLastCharacters(1);
            visible = visible.isEmpty() ? ellipsis : visible + ellipsis;
        }
        name.setText(visible, juce::dontSendNotification);
    }
};
} // namespace vocalis::components
