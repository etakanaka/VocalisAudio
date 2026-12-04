// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <VocalisBrandData.h>
namespace vocalis::branding {
inline juce::Typeface::Ptr primary(bool bold = false) {
    static auto regular = juce::Typeface::createSystemTypefaceFor(VocalisBrandData::DejaVuSans_ttf, VocalisBrandData::DejaVuSans_ttfSize);
    static auto heavy = juce::Typeface::createSystemTypefaceFor(VocalisBrandData::DejaVuSansBold_ttf, VocalisBrandData::DejaVuSansBold_ttfSize);
    return bold ? heavy : regular;
}
inline juce::Typeface::Ptr wordmarkTypeface() {
    static auto face = juce::Typeface::createSystemTypefaceFor(VocalisBrandData::DejaVuSerif_ttf, VocalisBrandData::DejaVuSerif_ttfSize);
    return face;
}
inline juce::FontOptions options(float height, int flags = juce::Font::plain) {
    return juce::FontOptions(primary((flags & juce::Font::bold) != 0)).withHeight(height);
}
// Compatibility overload for existing named-sans definitions; no system lookup.
inline juce::FontOptions options(const juce::String&, float height, int flags) { return options(height, flags); }
enum class TextRole { Wordmark, ProductTitle, Subtitle, PanelHeading, PresetName, SettingsButtonLabel, ControlLabel, Button,
                      Dropdown, ParameterValue, NumericDisplay, MeterScale, Secondary };
inline constexpr float settingsButtonLogicalHeight = 22.0f;
inline juce::Font font(TextRole role, float logicalHeight, bool bold = false) {
    return juce::Font(role == TextRole::Wordmark
        ? juce::FontOptions(wordmarkTypeface()).withHeight(logicalHeight)
        : options(logicalHeight, bold ? juce::Font::bold : juce::Font::plain));
}
}
