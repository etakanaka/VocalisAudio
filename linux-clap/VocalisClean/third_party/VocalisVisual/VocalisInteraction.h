// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include <cstdlib>

namespace vocalis::interaction {
// JUCE reports wheel deltas in units where a conventional notch is 0.1.
// Keep fractional motion rather than rounding each event up to a full step.
class WheelSteps {
public:
 int consume(float delta) noexcept {
  if (!std::isfinite(delta)) return 0;
  remainder += juce::jlimit(-1.0, 1.0, double(delta));
  const int steps = int(remainder / 0.1);
  remainder -= double(steps) * 0.1;
  return steps;
 }
private: double remainder = 0.0;
};

// SliderAttachment remains the sole bridge to the parameter. ScopedDragNotification
// ensures a discrete wheel update has the same balanced host gesture as a drag.
class NumericSlider : public juce::Slider {
public:
 void mouseDoubleClick(const juce::MouseEvent&) override { if (isEnabled()) showTextBox(); }
 void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override {
  if (!isEnabled() || e.mods.isAnyMouseButtonDown()) return;
  const float delta = wheel.deltaY * (wheel.isReversed ? -1.0f : 1.0f);
  const int steps = wheelSteps.consume(delta);
  if (steps == 0) return;
  const double increment = getInterval() > 0 ? getInterval() : (getMaximum()-getMinimum()) / 100.0;
  const auto next = juce::jlimit(getMinimum(),getMaximum(),getValue() + increment * steps);
  if (next == getValue()) return;
  ScopedDragNotification gesture(*this);
  setValue(next, juce::sendNotificationSync);
 }
 double getValueFromText(const juce::String& value) override {
  const auto bytes = value.trim().toStdString(); char* end = nullptr;
  const double result = std::strtod(bytes.c_str(), &end);
  if (end == bytes.c_str() || !std::isfinite(result)) return getValue();
  const auto suffix = juce::String(end).trim();
  if (suffix.isNotEmpty() && !suffix.equalsIgnoreCase(getTextValueSuffix().trim())) return getValue();
  return result;
 }
private: WheelSteps wheelSteps;
};
}
