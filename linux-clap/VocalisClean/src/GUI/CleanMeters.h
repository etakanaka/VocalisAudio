// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class GainReductionMeter final : public juce::Component
{
  public:
    void setGainReductionDb(float signedDb) noexcept;
    void setScrewScale(float scale) noexcept { screwScale = juce::jmax(1.0f, scale); }
    float getGainReductionDb() const noexcept { return db; }
    void paint(juce::Graphics &) override;

  private:
    float db = 0.0f;
    float screwScale = 1.0f;
};
