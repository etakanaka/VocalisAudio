/* Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex. AGPL-3.0-or-later. */
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <iostream>
#include <stdexcept>
void check(bool b, const char *m)
{
    if (!b)
        throw std::runtime_error(m);
}
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    try
    {
        PlaylistProcessor a, b;
        check(a.getParameters().size() == 9, "parameter discovery");
        for (int preset = 0; preset < 8; ++preset)
        {
            a.setCurrentProgram(preset);
            juce::MemoryBlock data;
            a.getStateInformation(data);
            b.setStateInformation(data.getData(), int(data.getSize()));
            check(b.getCurrentProgram() == preset, "preset metadata");
            for (int i = 0; i < 9; ++i)
                check(a.getParameters()[i]->getValue() == b.getParameters()[i]->getValue(),
                      "state roundtrip");
        }
        for (int i = 0; i < 9; ++i)
        {
            auto *q = a.getParameters()[i];
            q->beginChangeGesture();
            q->setValueNotifyingHost(q->isDiscrete() ? (q->getNumSteps() == 2 ? 1.f : .5f) : .75f);
            q->endChangeGesture();
            juce::MemoryBlock data;
            a.getStateInformation(data);
            b.setStateInformation(data.getData(), int(data.getSize()));
            if (std::abs(q->getValue() - b.getParameters()[i]->getValue()) > 1.e-6)
            {
                std::cerr << "parameter " << i << " " << q->getValue() << " vs "
                          << b.getParameters()[i]->getValue() << "\n";
                throw std::runtime_error("automation state");
            }
        }
        auto saved = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("playlist-test.vplaylist");
        check(a.savePreset(saved), "save preset");
        check(b.loadPreset(saved), "load preset");
        saved.deleteFile();
        a.prepareToPlay(48000, 256);
        juce::AudioBuffer<float> audio(2, 256);
        juce::MidiBuffer midi;
        audio.clear();
        a.processBlock(audio, midi);
        std::unique_ptr<juce::AudioProcessorEditor> editor(a.createEditor());
        check(editor->getWidth() == 780 && editor->getHeight() == 430, "default size");
        int sliders = 0, buttons = 0;
        std::function<void(juce::Component &)> walk = [&](juce::Component &c)
        {
            if (auto *s = dynamic_cast<juce::Slider *>(&c))
            {
                ++sliders;
                auto *p = a.state.getParameter(s->getName());
                check(p != nullptr, "slider id binding");
                s->setValue(s->getMaximum(), juce::sendNotificationSync);
                check(std::abs(p->getValue() - 1) < .001, "slider writes parameter");
            }
            if (auto *b = dynamic_cast<juce::Button *>(&c))
                if (b->getClickingTogglesState())
                    ++buttons;
            for (auto *child : c.getChildren())
                walk(*child);
        };
        walk(*editor);
        check(sliders == 5 && buttons == 2, "control count");
        a.setCurrentProgram(0);
        a.prepareToPlay(48000, 256);
        for (int k = 0; k < 900; ++k)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < 256; ++i)
                    audio.setSample(c, i, float(.045 * std::sin((k * 256 + i) * .13)));
            a.processBlock(audio, midi);
        }
        editor.reset();
        editor.reset(a.createEditor());
        if (argc > 1)
            for (int width : {780, 936, 1092, 1170})
            {
                editor->setSize(width, width * 43 / 78);
                auto image = editor->createComponentSnapshot(editor->getLocalBounds());
                auto imageFile =
                    juce::File(argv[1]).getChildFile("gui-" + juce::String(width) + ".png");
                imageFile.deleteFile();
                auto stream = imageFile.createOutputStream();
                check(stream != nullptr, "image stream");
                juce::PNGImageFormat png;
                check(png.writeImageToStream(image, *stream), "GUI render");
            }
        std::cout << "PASS parameters, eight factory states, automation roundtrip, user preset "
                     "file, multiple instances, GUI slider bindings, control counts, default size "
                     "and three renders\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
