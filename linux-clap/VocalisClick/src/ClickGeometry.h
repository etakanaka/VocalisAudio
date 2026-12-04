#pragma once
// Coordinates are logical pixels at 840 x 440. Footprints include the widest
// value box, scale gutter, graph axis labels and lower values, respectively.
namespace click_geometry {
constexpr int faceLeft=12, faceRight=828, gutter=14, margin=28;
constexpr int faderWidth=95, historyWidth=354, meterWidth=80;
// Scale glyph ink ends about two pixels before its reserved text gutter.
constexpr int scaleInkAllowance=2, faderGap=gutter-scaleInkAllowance;
constexpr int regionA=faceLeft+margin;
constexpr int regionB=regionA+faderWidth+faderGap;
constexpr int history=regionB+faderWidth+faderGap;
constexpr int input=history+historyWidth+gutter;
constexpr int output=input+meterWidth+gutter;
constexpr int faderCentreA=regionA+44, faderCentreB=regionB+44;
constexpr int historyCentre=history+historyWidth/2;
constexpr int inputCentre=input+meterWidth/2, outputCentre=output+meterWidth/2;
constexpr int graphX=history+13, graphWidth=historyWidth-26;
constexpr int headingY=113, valueY=365;
constexpr int buttonWidth=86, buttonHeight=32, buttonY=72;
constexpr int buttonLeft(int centre) { return centre-buttonWidth/2; }
static_assert(outputCentre-inputCentre-buttonWidth>=8);
static_assert(output+meterWidth<=faceRight-margin);
}
