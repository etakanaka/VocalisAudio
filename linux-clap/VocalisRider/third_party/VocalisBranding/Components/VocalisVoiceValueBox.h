// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Voice's black rectangular rotary readout; Rider's existing seven-segment
// vector digits supply dB/dBFS numerals without a system font dependency.
#pragma once
#include "../Branding/VocalisTypography.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalis::components
{
inline void drawRiderDigits(juce::Graphics &g, const juce::String &value,
                            juce::Rectangle<float> r, float height)
{
    using namespace juce;
    const float digitWidth = height * .52f, gap = height * .15f, thick = height * .045f;
    float total = 0.f;
    for (auto c : value) total += c == '.' ? height * .18f : digitWidth + gap;
    float x = r.getCentreX() - total * .5f, y = r.getCentreY() - height * .5f;
    const unsigned masks[]{0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    auto segment = [&](float sx, float sy, float length, bool vertical, bool on)
    {
        Path shape;
        if (vertical)
        {
            shape.startNewSubPath(sx,sy+thick); shape.lineTo(sx+thick,sy);
            shape.lineTo(sx+thick*2,sy+thick);
            shape.lineTo(sx+thick*2,sy+length-thick);
            shape.lineTo(sx+thick,sy+length); shape.lineTo(sx,sy+length-thick);
        }
        else
        {
            shape.startNewSubPath(sx+thick,sy); shape.lineTo(sx+length-thick,sy);
            shape.lineTo(sx+length,sy+thick); shape.lineTo(sx+length-thick,sy+thick*2);
            shape.lineTo(sx+thick,sy+thick*2); shape.lineTo(sx,sy+thick);
        }
        shape.closeSubPath();
        g.setColour(Colour(0xfff1f5ef).withAlpha(on ? .95f : .025f));
        g.fillPath(shape, AffineTransform(1.f,-.065f,.065f*(y+height),0.f,1.f,0.f));
    };
    for (auto c : value)
    {
        if (c == '.')
        {
            g.setColour(Colour(0xfff1f5ef));
            g.fillEllipse(x,y+height-thick*2,thick*2,thick*2);
            x += height*.18f; continue;
        }
        const unsigned mask = c >= '0' && c <= '9' ? masks[c-'0'] : (c == '-' || c == '+') ? 0x40 : 0;
        segment(x+thick,y,digitWidth-thick*2,false,(mask&1)!=0);
        segment(x+digitWidth-thick*2,y+thick,height/2-thick,true,(mask&2)!=0);
        segment(x+digitWidth-thick*2,y+height/2,height/2-thick,true,(mask&4)!=0);
        segment(x+thick,y+height-thick*2,digitWidth-thick*2,false,(mask&8)!=0);
        segment(x,y+height/2,height/2-thick,true,(mask&16)!=0);
        segment(x,y+thick,height/2-thick,true,(mask&32)!=0);
        segment(x+thick,y+height/2-thick,digitWidth-thick*2,false,(mask&64)!=0);
        if (c == '+')
        {
            g.setColour(Colour(0xfff1f5ef).withAlpha(.95f));
            g.fillRect(x + digitWidth * .5f - thick, y + height * .34f, thick * 2.f, height * .32f);
        }
        x += digitWidth + gap;
    }
}

inline void drawVoiceRotaryValueBox(juce::Graphics &g, juce::Rectangle<float> r,
                                    const juce::String &value, bool editing = false)
{
    using namespace juce;
    g.setColour(Colour(0xff050c17)); g.fillRect(r);
    g.setColour(Colour(0xff8a9eac)); g.drawRect(r, 1.1f);
    g.setColour(Colours::white.withAlpha(.30f));
    g.drawLine(r.getX()+1.f,r.getY()+1.f,r.getRight()-1.f,r.getY()+1.f,.7f);
    if (editing || value.isEmpty()) return;
    const bool digital = value.endsWithIgnoreCase(" dB") || value.endsWithIgnoreCase(" dBFS")
                         || value.endsWith(" %") || value.endsWith("%");
    const auto space = value.indexOfChar(' ');
    const auto number = space < 0 && value.endsWith("%") ? value.dropLastCharacters(1)
                        : space < 0 ? value : value.substring(0,space);
    const auto unit = space < 0 ? (value.endsWith("%") ? String("%") : String()) : value.substring(space+1);
    if (digital && number.isNotEmpty() && number.containsOnly("+-0123456789."))
    {
        const float unitFont = jlimit(7.f, 22.f, r.getHeight() * .48f);
        const float unitW = unitFont * (unit == "dBFS" ? 2.35f : unit == "%" ? 1.0f : 1.45f);
        float digitUnits = 0.f;
        for (auto c : number) digitUnits += c == '.' ? .18f : .67f;
        const float availableWidth = jmax(1.f, r.getWidth() - unitW - 9.f);
        const float digitH = jmax(1.f, jmin(r.getHeight() - 6.f, availableWidth / digitUnits));
        auto numberArea = r.withTrimmedLeft(4.f).withTrimmedRight(unitW+5.f);
        drawRiderDigits(g, number, numberArea, digitH);
        g.setColour(Colour(0xffd5deed));
        g.setFont(vocalis::branding::font(vocalis::branding::TextRole::ParameterValue,
                                         unitFont));
        g.drawFittedText(unit, r.withTrimmedLeft(r.getWidth()-unitW-4.f).toNearestInt(),
                         Justification::centred,1);
    }
    else
    {
        g.setColour(Colour(0xffd5deed));
        g.setFont(vocalis::branding::font(vocalis::branding::TextRole::ParameterValue,
                                         jmin(18.f,r.getHeight()*.72f)));
        g.drawFittedText(value,r.reduced(3.f,1.f).toNearestInt(),Justification::centred,1);
    }
}
} // namespace vocalis::components
