#include "PluginProcessor.h"
#include <iostream>

int main()
{
    int failed = 0;
    auto check = [&](bool ok, const char *name)
    { std::cout << (ok ? "PASS " : "FAIL ") << name << '\n'; failed += !ok; };
    auto source = std::make_unique<HumProcessor>();
    source->prepareToPlay(48000.0, 512);
    check(source->getLatencySamples() == 0, "processor reports zero algorithmic latency");
    check(source->getParameters().size() == 18, "stable CLAP parameter set exposes 18 controls");
    check(source->getNumPrograms() == 9 && source->getProgramName(0) == "Gentle 50 Hz Hum",
          "factory programs are available through the processor API");
    check(source->getPresetDisplayName() == "Custom", "startup values have no factory label");
    for (int index = 0; index < source->getNumPrograms(); ++index)
    {
        source->setCurrentProgram(index);
        check(source->getPresetDisplayName() == source->getProgramName(index),
              "recalled factory values match their display label");
    }
    source->setCurrentProgram(7);
    check(source->state.getRawParameterValue(vocalis::hum::ids::amount)->load() == 0.0f &&
          source->state.getRawParameterValue(vocalis::hum::ids::highPass)->load() == 1.0f,
          "DC offset preset selects transparent notches and enables high-pass");
    auto *frequency = source->state.getParameter(vocalis::hum::ids::frequency);
    frequency->setValueNotifyingHost(frequency->convertTo0to1(123.45f));
    source->state.getParameter(vocalis::hum::ids::harmonic[3])->setValueNotifyingHost(
        source->state.getParameter(vocalis::hum::ids::harmonic[3])->convertTo0to1(37.0f));
    juce::MemoryBlock saved;
    source->getStateInformation(saved);
    auto restored = std::make_unique<HumProcessor>();
    restored->setStateInformation(saved.getData(), int(saved.getSize()));
    check(std::abs(restored->state.getRawParameterValue(vocalis::hum::ids::frequency)->load() - 123.45f) < .02f,
          "state restoration preserves fractional frequency");
    check(std::abs(restored->state.getRawParameterValue(vocalis::hum::ids::harmonic[3])->load() - 37.0f) < .02f,
          "state restoration preserves individual harmonic cuts");
    check(restored->getPresetDisplayName() == "Custom",
          "restored factory index does not overwrite the label for edited values");
    std::cout << "SUMMARY failures=" << failed << '\n';
    return failed == 0 ? 0 : 1;
}
