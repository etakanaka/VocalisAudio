// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginEditor.h"
using namespace juce;
using namespace vocalis::visual;

CleanEditor::CleanEditor(CleanProcessor &p)
    : AudioProcessorEditor(p), processor(p), gainReduction(p.meters.gainReductionDb)
{
    setLookAndFeel(&look);setOpaque(true);setResizable(true,true);
    gridConstrainer.setSizeLimits(326,420,629,780);setConstrainer(&gridConstrainer);setSize(326,440);
    auto label=[this](Label& item,const String& text,float size,bool bold){
        item.setText(text,dontSendNotification);item.setFont(Theme::font(size,bold));
        item.setColour(Label::textColourId,Theme::ink());item.setJustificationType(Justification::centred);addAndMakeVisible(item);
    };
    label(title,"VOCALIS / CLEAN",Theme::title,true);title.setName("cleanTitle");title.setJustificationType(Justification::centredLeft);title.setColour(Label::textColourId,Colours::white);
    label(subtitle,"AUTOMATIC NOISE SUPPRESSION",12.0f,false);subtitle.setName("cleanSubtitle");subtitle.setColour(Label::textColourId,Colour(0xffd4dddf));subtitle.setJustificationType(Justification::centredLeft);
    reduction.setName("noiseReduction");reduction.setTitle("Noise Reduction");reduction.setTooltip("Adjust the strength of automatic noise suppression; Shift for fine adjustment.");
    reduction.setColour(Slider::textBoxTextColourId,Theme::ink());reduction.setColour(Slider::textBoxBackgroundColourId,Colour(0xffe5e8e6));
    reduction.setSliderStyle(Slider::LinearVertical);reduction.setVelocityModeParameters(.25,1,0.,true,ModifierKeys::shiftModifier);
    reduction.setTextBoxStyle(Slider::TextBoxBelow,false,Theme::readoutWidth,25);reduction.setTextValueSuffix(" %");reduction.setNumDecimalPlacesToDisplay(1);
    reduction.setDoubleClickReturnValue(true,41.0);reduction.setWantsKeyboardFocus(true);addAndMakeVisible(reduction);
    reductionAttachment=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(processor.state,clean::params::noiseReduction,reduction);
    bypass.setName("clean_bypass");bypass.setTitle("Bypass");bypass.setTooltip("Audition the latency-aligned, unprocessed input.");bypass.setClickingTogglesState(true);bypass.setWantsKeyboardFocus(true);addAndMakeVisible(bypass);
    bypassAttachment=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(processor.state,clean::params::bypass,bypass);
    gainReduction.setName("gainReductionMeter");gainReduction.setTitle("Gain Reduction");gainReduction.setDescription("Signed attenuation in dB, measured from the noise suppressor; 0 dB means no attenuation.");addAndMakeVisible(gainReduction);
    gainValue.setName("gainReductionValue");gainValue.setTitle("Gain Reduction in decibels");addAndMakeVisible(gainValue);
    reduction.resized(); // The first editor layout ran before the slider received its name.
    startTimerHz(30);timerCallback();
}
CleanEditor::~CleanEditor(){stopTimer();setConstrainer(nullptr);setLookAndFeel(nullptr);}
void CleanEditor::timerCallback(){
 vocalis::claprt::refresh(reduction, vocalis::claprt::read(*processor.state.getParameter(clean::params::noiseReduction)));
 bypass.setToggleState(vocalis::claprt::read(*processor.state.getParameter(clean::params::bypass)) > .5f, dontSendNotification);
 const auto db=processor.meters.gainReductionDb.load(std::memory_order_relaxed);gainValue.setText(String(db,1)+" dB");gainReduction.repaint();}
void CleanEditor::paint(Graphics& g){
    Material::paintFaceplate(g,getLocalBounds());g.setColour(Theme::dark());g.fillRect(0,0,getWidth(),HeaderGeometry::height);
    g.setColour(Colour(0xff50392d));g.fillRect(0,HeaderGeometry::height,12,getHeight()-HeaderGeometry::height);g.fillRect(getWidth()-12,HeaderGeometry::height,12,getHeight()-HeaderGeometry::height);

}
void CleanEditor::resized(){
    auto header=Rectangle<int>(20,8,getWidth()-40,44);bypass.setBounds(header.removeFromRight(86).withSizeKeepingCentre(86,32));title.setBounds(header.withY(8).withHeight(24));subtitle.setBounds(header.withY(32).withHeight(14));
    constexpr int rail=12, box=Theme::readoutWidth, valueHeight=25, controlTop=90, sliderWidth=152;
    const int gap=(getWidth()-2*rail-2*box)/3;
    const int leftBox=rail+gap, rightBox=leftBox+box+gap;
    const int valueTop=getHeight()-20-valueHeight;
    gainValue.setBounds(leftBox,valueTop,box,valueHeight);
    // The shared meter's measured scale extends left of its track. Shift its
    // complete painted footprint toward the centre of the fixed readout.
    gainReduction.setBounds(leftBox+10,controlTop,box,valueTop-controlTop-8);
    reduction.setBounds(rightBox+(box-sliderWidth)/2,controlTop,sliderWidth,getHeight()-20-controlTop);
}
