// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Shared visual fixture: six parameter scales and compact/standard/large sizes.
#include "../Components/VocalisAnalogueDial.h"
#include "../Components/VocalisVoiceValueBox.h"
#include "../Components/VocalisRiderFader.h"
#include "../Components/VocalisCleanGraduatedMeter.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::Image image(juce::Image::ARGB, 1200, 600, true);
    juce::Graphics g(image);
    g.fillAll(juce::Colour(0xff152431));
    using vocalis::components::VocalisAnalogueSlider;
    using vocalis::components::drawVoiceGraduatedDial;
    auto paint = [&](int x, int y, int size, const char *title,
                     double lo, double hi, double value,
                     std::initializer_list<vocalis::components::AnalogueDialMark> marks)
    {
        VocalisAnalogueSlider slider;
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRange(lo, hi, 0.0);
        slider.setValue(value);
        slider.setTitle(title);
        g.setColour(juce::Colour(0xffd5deed));
        g.setFont(vocalis::branding::font(vocalis::branding::TextRole::ControlLabel, 17.f, true));
        g.drawText(title, x - 12, y - 26, size + 24, 22, juce::Justification::centred);
        drawVoiceGraduatedDial(g, {float(x),float(y),float(size),float(size)},
                              float(slider.valueToProportionOfLength(value)),
                              juce::MathConstants<float>::pi * 1.25f,
                              juce::MathConstants<float>::pi * 2.75f,
                              slider, marks);
        if (std::abs(slider.valueToProportionOfLength(lo)) > 1e-9 ||
            std::abs(slider.valueToProportionOfLength(hi) - 1.0) > 1e-9 ||
            std::abs(slider.proportionOfLengthToValue(
                         slider.valueToProportionOfLength(value)) - value) > 1e-6)
            throw std::runtime_error("Dial parameter mapping mismatch");
    };
    paint(36, 75, 108, "Percentage", 0, 100, 72,
          {{0,"0"},{50,"50"},{100,"100"}});
    paint(205, 75, 108, "Gain dB", -24, 24, 0,
          {{-24,"-24"},{0,"0"},{24,"+24"}});
    paint(374, 75, 108, "Threshold dBFS", -26, 6, -1.5,
          {{-26,"-26"},{-10,"-10"},{6,"+6"}});
    paint(552, 62, 136, "Frequency Hz", 20, 500, 50,
          {{20,"20"},{200,"200"},{500,"500"}});
    paint(753, 78, 100, "Q", 3, 60, 24,
          {{3,"3"},{30,"30"},{60,"60"}});
    paint(421, 294, 122, "Harmonic dB", 0, 60, 30,
          {{0,"0"},{30,"30"},{60,"60"}});
    vocalis::components::drawVoiceRotaryValueBox(g,{40.f,414.f,130.f,26.f},"-12.50 dBFS");
    vocalis::components::drawVoiceRotaryValueBox(g,{190.f,414.f,120.f,26.f},"0.00 dB");
    vocalis::components::drawVoiceRotaryValueBox(g,{330.f,414.f,120.f,26.f},"-inf dBFS");
    vocalis::components::drawVoiceRotaryValueBox(g,{600.f,414.f,130.f,26.f},"50.00 Hz");
    auto fader = [&](int x, int y, vocalis::components::RiderFaderSize size)
    {
        VocalisAnalogueSlider slider;
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setBounds(0,0,150,230);
        juce::Graphics::ScopedSaveState saved(g);
        g.addTransform(juce::AffineTransform::translation(float(x),float(y)));
        vocalis::components::drawRiderFader(g,slider,115.f,size,.7f);
    };
    fader(755,300,vocalis::components::RiderFaderSize::Compact);
    fader(945,300,vocalis::components::RiderFaderSize::Standard);
    vocalis::components::drawCleanGraduatedLevelMeter(g,{1102.f,55.f,40.f,260.f},.25f);
    g.setColour(juce::Colour(0xffd5deed));
    g.setFont(vocalis::branding::font(vocalis::branding::TextRole::PanelHeading,18.f,true));
    g.drawText("RIDER FADERS",760,267,310,25,juce::Justification::centred);
    g.drawText("CLEAN LEVEL",1050,20,145,25,juce::Justification::centred);
    VocalisAnalogueSlider skewed;
    juce::NormalisableRange<double> nonlinear(20., 20000., 0., .5);
    skewed.setNormalisableRange(nonlinear);
    if (std::abs(skewed.valueToProportionOfLength(1000.) -
                 nonlinear.convertTo0to1(1000.)) > 1e-6)
        throw std::runtime_error("Nonlinear graduation mapping mismatch");
    VocalisAnalogueSlider precise;
    precise.setTitle("Exact gain");
    precise.setRange(-24., 12., .01);
    precise.setValue(0.);
    precise.setBounds(0, 0, 136, 104);
    if (!precise.keyPressed(juce::KeyPress(juce::KeyPress::returnKey)))
        throw std::runtime_error("Exact value editor keyboard shortcut failed");
    auto *editor = dynamic_cast<juce::TextEditor *>(precise.getChildComponent(0));
    if (editor == nullptr || !editor->isVisible())
        throw std::runtime_error("Exact value editor did not open");
    editor->setText("6.25", false);
    editor->onReturnKey();
    if (std::abs(precise.getValue() - 6.25) > 1e-6 || editor->isVisible())
        throw std::runtime_error("Exact value editor did not commit and close");
    if (argc > 1)
    {
        juce::File file(argv[1]);
        file.getParentDirectory().createDirectory();
        juce::FileOutputStream stream(file);
        if (!stream.openedOk() || !juce::PNGImageFormat().writeImageToStream(image, stream))
            return 2;
        std::cout << file.getFullPathName() << '\n';
    }
    std::cout << "PASS six dial scales, linear/nonlinear mappings, digital readouts, and exact-value entry\n";
    return 0;
}
