// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Vertical fader hardware adapted from VocalisRider/src/Editor.cpp's
// Suite::track, Suite::cap and Suite::ticks. Drawing only: JUCE owns dragging.
#pragma once
#include "../Branding/VocalisColours.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace vocalis::components
{
enum class RiderFaderSize { Compact, Standard };

inline float riderFaderCapHeight(RiderFaderSize size, float scale) noexcept
{ return (size == RiderFaderSize::Standard ? 138.f : 57.f) * scale; }

inline void drawRiderFader(juce::Graphics &g, juce::Slider &slider,
                           float sliderPosition, RiderFaderSize size,
                           float hardwareScale = 1.f)
{
    using namespace juce;
    const float s = hardwareScale;
    const bool main = size == RiderFaderSize::Standard;
    const auto bounds = slider.getLocalBounds().toFloat();
    const float cx = bounds.getCentreX();
    const float top = 3.f, bottom = bounds.getBottom() - 3.f;
    auto well = Rectangle<float>(cx-(main?30.5f:26.f)*s,top,
                                 (main?61.f:52.f)*s,bottom-top);
    g.setGradientFill(ColourGradient(branding::recessedBlueStart,well.getTopLeft(),
                                     branding::recessedBlueEnd,well.getTopRight(),false));
    g.fillRoundedRectangle(well,4.f*s);
    g.setColour(Colour(0xff536671)); g.drawRoundedRectangle(well,4.f*s,.8f*s);
    auto slot = Rectangle<float>(cx-8.f*s,top+8.f*s,16.f*s,bottom-top-16.f*s);
    g.setColour(Colour(0xff020405)); g.fillRoundedRectangle(slot,8.f*s);
    g.setColour(Colour(0xff7f8174)); g.drawRoundedRectangle(slot,8.f*s,1.2f*s);
    g.setColour(Colours::black.withAlpha(.8f));
    g.drawLine(cx-6.f*s,slot.getY()+8.f*s,cx-6.f*s,slot.getBottom()-8.f*s,2.f*s);
    const float activeTop = jlimit(slot.getY(),slot.getBottom(),sliderPosition);
    const auto active = Rectangle<float>(cx-3.f*s,activeTop,6.f*s,
                                         jmax(0.f,slot.getBottom()-activeTop));
    g.setGradientFill(ColourGradient(Colour(0xff57b8ff),active.getTopLeft(),
                                     Colour(0xff087bff),active.getBottomLeft(),false));
    g.fillRoundedRectangle(active,2.f*s);
    // Rider's minor/major graduation language. Existing external numeric
    // labels remain the parameter's authoritative calibrated scale.
    for (int i=0;i<=20;++i)
    {
        const float y=slot.getY()+float(i)/20.f*slot.getHeight();
        const bool major=i%5==0;
        g.setColour(branding::primaryText.withAlpha(major?.85f:.5f));
        g.drawLine(well.getRight()+3.f*s,y,
                   well.getRight()+(major?13.f:8.f)*s,y,
                   (major?1.3f:.8f)*s);
    }

    const float width=(main?98.f:77.f)*s;
    const float height=riderFaderCapHeight(size,s);
    const auto cap=Rectangle<float>(cx-width*.5f,sliderPosition-height*.5f,width,height);
    for (int i=6;i>0;--i)
    { g.setColour(Colours::black.withAlpha(.065f));
      g.fillRoundedRectangle(cap.expanded(float(i)*s).translated(2.f*s,4.f*s),3.f*s); }
    ColourGradient casing(Colour(0xffe4e7e1),cap.getTopLeft(),
                           Colour(0xff424846),cap.getBottomRight(),false);
    casing.addColour(.15,Colour(0xffe9ece7));
    casing.addColour(.7,Colour(0xff9b9f99));
    g.setGradientFill(casing); g.fillRoundedRectangle(cap,3.f*s);
    g.setColour(Colour(0xff292f2e)); g.drawRoundedRectangle(cap,3.f*s,1.f*s);
    auto bevel=Rectangle<float>(cap.getX()+2.f*s,
        cap.getBottom()-(main?22.f:15.f)*s,width-4.f*s,(main?20.f:13.f)*s);
    g.setGradientFill(ColourGradient(Colour(0xffb8bbb5),bevel.getTopLeft(),
                                     Colour(0xff5b605d),bevel.getBottomLeft(),false));
    g.fillRoundedRectangle(bevel,2.f*s);
    if (main)
    {
        auto face=cap.reduced(5.f*s,5.f*s).withBottom(cap.getBottom()-18.f*s);
        ColourGradient metal(Colour(0xfffafbf6),face.getTopLeft(),
                              Colour(0xffd5d8d1),face.getBottomLeft(),false);
        metal.addColour(.09,Colour(0xffeef0e9));
        metal.addColour(.16,Colour(0xffaeb3ad));
        metal.addColour(.58,Colour(0xffd5d8d0));
        metal.addColour(.87,Colour(0xffe2e5dc));
        g.setGradientFill(metal); g.fillRoundedRectangle(face,2.f*s);
        for(float y=face.getY()+24.f*s;y<face.getBottom()-5.f*s;y+=12.5f*s)
        { g.setColour(Colour(0xff757c74).withAlpha(.75f));
          g.drawLine(face.getX()+1.f*s,y,face.getRight()-1.f*s,y,1.f*s);
          g.setColour(Colours::white.withAlpha(.9f));
          g.drawLine(face.getX()+1.f*s,y+2.f*s,face.getRight()-1.f*s,y+2.f*s,1.1f*s); }
        g.setColour(Colour(0xfff4f6ef)); g.drawRoundedRectangle(face,2.f*s,1.f*s);
        g.setColour(Colours::black.withAlpha(.23f));
        g.drawLine(face.getX()-1.f*s,face.getY()+2.f*s,
                   face.getX()-1.f*s,face.getBottom(),1.f*s);
    }
    else
    {
        auto upper=Rectangle<float>(cap.getX()+3.f*s,cap.getY()+3.f*s,width-6.f*s,15.f*s);
        g.setGradientFill(ColourGradient(Colour(0xfff9fbf5),upper.getTopLeft(),
                                         Colour(0xffd9ddd5),upper.getBottomLeft(),false));
        g.fillRect(upper);
        auto inset=Rectangle<float>(cap.getX()+3.f*s,cap.getY()+19.f*s,width-6.f*s,3.5f*s);
        g.setColour(Colour(0xff222926)); g.fillRect(inset);
        g.setColour(Colour(0xffeef0e9));
        g.drawLine(inset.getX(),inset.getBottom()+1.f*s,
                   inset.getRight(),inset.getBottom()+1.f*s,1.2f*s);
        Path face;
        face.startNewSubPath(cap.getX()+4.f*s,cap.getY()+25.f*s);
        face.lineTo(cap.getRight()-4.f*s,cap.getY()+25.f*s);
        face.lineTo(cap.getRight()-3.f*s,cap.getBottom()-14.f*s);
        face.lineTo(cap.getX()+3.f*s,cap.getBottom()-14.f*s); face.closeSubPath();
        g.setGradientFill(ColourGradient(Colour(0xffebeee6),cx,cap.getY()+25.f*s,
                                         Colour(0xffaeb4ab),cx,cap.getBottom()-14.f*s,false));
        g.fillPath(face);
        for(float y=cap.getY()+26.f*s;y<cap.getBottom()-14.f*s;y+=1.5f*s)
        { g.setColour(Colours::white.withAlpha(.22f));
          g.drawLine(cap.getX()+4.f*s,y,cap.getRight()-4.f*s,y,.5f*s); }
        g.setColour(Colours::white.withAlpha(.8f));
        g.drawLine(cap.getX()+3.f*s,cap.getBottom()-13.f*s,
                   cap.getRight()-3.f*s,cap.getBottom()-13.f*s,.9f*s);
    }
    g.setColour(Colour(0xffe3e7df)); g.drawRoundedRectangle(cap.reduced(1.f*s),2.f*s,.85f*s);
    g.setColour(Colours::white.withAlpha(.65f));
    g.drawLine(cap.getX()+2.f*s,cap.getY()+2.f*s,
               cap.getX()+2.f*s,cap.getBottom()-4.f*s,.7f*s);
    if (slider.hasKeyboardFocus(true))
    { g.setColour(branding::secondaryText.withAlpha(.8f));
      g.drawLine(cx-8.f*s,cap.getY()+4.f*s,cx+8.f*s,cap.getY()+4.f*s,1.1f*s); }
}
} // namespace vocalis::components
