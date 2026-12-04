// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

namespace vocalis::claprt
{
inline float read(const juce::RangedAudioParameter& parameter)
{
    return parameter.convertFrom0to1(parameter.getValue());
}

inline juce::ValueTree snapshot(juce::AudioProcessorValueTreeState& state)
{
    auto tree = state.copyState();
    for (auto child : tree)
        if (auto* parameter = state.getParameter(child.getProperty("id").toString()))
            child.setProperty("value", read(*parameter), nullptr);
    return tree;
}

inline void restore(juce::AudioProcessorValueTreeState& state, const juce::ValueTree& tree)
{
    // APVTS has a listener cache. A correct restore must also apply when that
    // cache already matches the saved value but the live parameter does not.
    for (auto child : tree)
        if (auto* parameter = state.getParameter(child.getProperty("id").toString()))
        {
            const auto normalised = child.hasProperty("value")
                ? parameter->convertTo0to1(float(child.getProperty("value")))
                : parameter->getDefaultValue();
            parameter->setValueNotifyingHost(normalised);
        }
    state.replaceState(tree);
}

inline bool refresh(juce::Slider& slider, float value)
{
    if (slider.isMouseButtonDown(true))
        return false;
    for (auto* child : slider.getChildren())
        if (const auto* label = dynamic_cast<juce::Label*>(child); label && label->isBeingEdited())
            return false;
    slider.setValue(value, juce::dontSendNotification);
    return true;
}
}
