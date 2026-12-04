// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
// Hardware face and ticks adapted from VocalisRider/src/Editor.cpp.
#pragma once

#include "../Branding/VocalisTypography.h"
#include "VocalisMetalKnob.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace vocalis::components
{
struct AnalogueDialMark
{
    double value;
    const char *label;
};

// Precision entry is deliberately opened by right-click or Return; the owning
// control supplies the permanent value box. JUCE retains drag and attachment behaviour.
class VocalisAnalogueSlider : public juce::Slider
{
public:
    VocalisAnalogueSlider()
    {
        setTextBoxStyle(NoTextBox, false, 0, 0);
        setWantsKeyboardFocus(true);
        addChildComponent(valueEditor);
        valueEditor.setMultiLine(false);
        valueEditor.setSelectAllWhenFocused(true);
        valueEditor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff101e29));
        valueEditor.setColour(juce::TextEditor::textColourId, juce::Colour(0xffd5deed));
        valueEditor.setColour(juce::TextEditor::outlineColourId, juce::Colour(0xff8196a6));
        valueEditor.setFont(juce::Font(vocalis::branding::options(14.f)));
        valueEditor.onReturnKey = [this] { commitEditor(); };
        valueEditor.onEscapeKey = [this] { valueEditor.setVisible(false); grabKeyboardFocus(); };
        valueEditor.onFocusLost = [this] { valueEditor.setVisible(false); };
        setPopupDisplayEnabled(false, false, nullptr);
    }

    void mouseDown(const juce::MouseEvent &event) override
    {
        if (event.mods.isPopupMenu()) { showValueEditor(); return; }
        juce::Slider::mouseDown(event);
    }

    bool keyPressed(const juce::KeyPress &key) override
    {
        if (key == juce::KeyPress::returnKey || key == juce::KeyPress::F2Key)
        { showValueEditor(); return true; }
        return juce::Slider::keyPressed(key);
    }

    void valueChanged() override
    {
        setTooltip(getTitle() + ": " + getTextFromValue(getValue()) +
                   ". Right-click or press Return to enter an exact value.");
        juce::Slider::valueChanged();
    }

private:
    void showValueEditor()
    {
        const int width = juce::jmin(getWidth() - 8, 110);
        valueEditor.setBounds((getWidth() - width) / 2,
                              juce::jmax(2, (getHeight() - 26) / 2), width, 26);
        valueEditor.setText(getTextFromValue(getValue()), false);
        valueEditor.setVisible(true);
        valueEditor.toFront(true);
        valueEditor.grabKeyboardFocus();
        valueEditor.selectAll();
    }

    void commitEditor()
    {
        const auto parsed = getValueFromText(valueEditor.getText());
        setValue(parsed, juce::sendNotificationSync);
        valueEditor.setVisible(false);
        grabKeyboardFocus();
    }

    juce::TextEditor valueEditor;
};

inline void drawVoiceDialGraduations(juce::Graphics &g, juce::Rectangle<float> bounds,
                                     float start, float end, juce::Slider &slider,
                                     std::initializer_list<AnalogueDialMark> marks)
{
    using namespace juce;
    const auto c = bounds.getCentre();
    const float outer = jmin(bounds.getWidth(), bounds.getHeight()) * .5f - 11.f;
    if (outer <= 12.f) return;
    const float unit = jlimit(.55f, 1.f, jmin(bounds.getWidth(), bounds.getHeight()) / 96.f);
    const Colour tickColour(0xffd5deed);
    for (int i = 0; i <= 20; ++i)
    {
        const float a = start + (end - start) * float(i) / 20.f;
        const auto v = Point<float>(std::sin(a), -std::cos(a));
        const bool major = i % 10 == 0;
        g.setColour(tickColour.withAlpha(major ? .94f : .65f));
        g.drawLine({c + v * (outer - 1.f * unit),
                    c + v * (outer + (major ? 9.f : 6.f) * unit)},
                   (major ? 2.2f : 1.35f) * unit);
    }
    Path scale;
    scale.addCentredArc(c.x, c.y, outer - 2.f, outer - 2.f, 0, start, end, true);
    g.setColour(tickColour);
    g.strokePath(scale, PathStrokeType(2.4f * unit));

    // Keep the legacy arguments for source compatibility; marks are decorative.
    juce::ignoreUnused(slider, marks);
}

inline void drawVoiceGraduatedDial(juce::Graphics &g, juce::Rectangle<float> bounds,
                                  float position, float start, float end,
                                  juce::Slider &slider,
                                  std::initializer_list<AnalogueDialMark> marks)
{
    // Voice supplies the face and pointer. The inset is reduced only for the
    // compact label/dial/readout stacks; the original shared default is intact.
    drawCanonicalMetalKnob(g, bounds, position, start, end,
                           slider.hasKeyboardFocus(true), 0.f);
    drawVoiceDialGraduations(g, bounds, start, end, slider, marks);
}
} // namespace vocalis::components
