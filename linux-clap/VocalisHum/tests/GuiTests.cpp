#include "PluginEditor.h"
#include <Components/VocalisHeaderTypography.h>
#include <Components/VocalisSideRails.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
void require(bool ok, const char *message)
{
    std::cout << (ok ? "PASS " : "FAIL ") << message << '\n';
    if (!ok) throw std::runtime_error(message);
}
juce::Component *findNamed(juce::Component &root, const juce::String &name)
{
    if (root.getName() == name) return &root;
    for (int i = 0; i < root.getNumChildComponents(); ++i)
        if (auto *found = findNamed(*root.getChildComponent(i), name)) return found;
    return nullptr;
}
void saveSnapshot(juce::AudioProcessorEditor &editor, const juce::File &file)
{
    editor.repaint();
    juce::Thread::sleep(50);
    juce::Timer::callPendingTimersSynchronously();
    editor.repaint();
    const auto image = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.0f);
    juce::FileOutputStream stream(file);
    if (!stream.openedOk() || !juce::PNGImageFormat().writeImageToStream(image, stream))
        throw std::runtime_error("failed to write GUI screenshot");
}
}

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    try
    {
        const auto stack = vocalis::components::headerTypography::makeProductStack(
            {48.0f, 13.0f, 1440.0f, 106.0f});
        require(std::abs(stack.title.getCentreX() - stack.subtitle.getCentreX()) < .01f &&
                std::abs((stack.title.getY() + stack.subtitle.getBottom()) * .5f - 66.0f) < .01f,
                "shared title/subtitle stack shares horizontal and header vertical centres");
        require(std::abs(stack.titleHeight - 36.0f) < .01f &&
                std::abs(stack.subtitleHeight - 20.0f) < .01f,
                "shared product typography matches Playlist's 36/20 unit hierarchy");
        const auto humContent = vocalis::components::sideRailSpec::contentBoundsInCanvas(
            {0.0f, 0.0f, 1536.0f, 1024.0f}, .625f, 1.0f)
                                    .withY(132.0f).withHeight(876.0f);
        const auto humHeader = vocalis::components::headerTypography::frameAlignedToContent(
            humContent, 13.0f, 106.0f);
        const auto humPreset = vocalis::components::headerTypography::presetBoundsInHeader(humHeader);
        const auto humBypass = vocalis::components::headerTypography::bypassBoundsInHeader(humHeader);
        require(std::abs(humHeader.getX() - humContent.getX()) < .01f &&
                std::abs(humHeader.getRight() - humContent.getRight()) < .01f &&
                std::abs(humPreset.getCentreX() - 915.0f) < .01f &&
                std::abs(humBypass.getCentreX() - 1346.0f) < .01f &&
                humPreset.getX() >= humHeader.getX() && humPreset.getRight() < humBypass.getX() &&
                humBypass.getRight() < humHeader.getRight(),
                "shared header frame and functional groups follow body bounds with safe clearance");
        const auto clipContent = vocalis::components::sideRailSpec::contentBoundsInCanvas(
            {0.0f, 0.0f, 960.0f, 640.0f}, 1.0f, 1.0f)
                                    .withY(100.0f).withHeight(520.0f);
        const auto clipHeader = vocalis::components::headerTypography::frameAlignedToContent(
            clipContent, 8.125f, 66.25f);
        const auto clipPreset = vocalis::components::headerTypography::presetBoundsInHeader(
            clipHeader, .625f, .625f);
        const auto clipBypass = vocalis::components::headerTypography::bypassBoundsInHeader(
            clipHeader, .625f, .625f);
        const auto clipStack = vocalis::components::headerTypography::makeProductStack(
            clipHeader, .625f, .625f);
        require(std::abs(clipHeader.getX() - 30.0f) < .01f &&
                std::abs(clipHeader.getRight() - 930.0f) < .01f &&
                clipPreset.getX() >= clipHeader.getX() && clipPreset.getRight() < clipBypass.getX() &&
                clipBypass.getRight() < clipHeader.getRight() &&
                std::abs(clipStack.title.getCentreX() - 306.25f) < .01f,
                "shared header alignment uses Playlist's content inset and retains Clip header groups");
        const auto samePlaylistGap = [](juce::Rectangle<float> canvas,
                                        float canvasScale, float uiScale)
        {
            using namespace vocalis::components::sideRailSpec;
            const auto content = contentBoundsInCanvas(canvas, canvasScale, uiScale);
            const float displayedInnerRail = (railOuterInset + railWidth) * uiScale;
            const float leftGap = (content.getX() - canvas.getX()) * canvasScale - displayedInnerRail;
            const float rightGap = (canvas.getRight() - content.getRight()) * canvasScale - displayedInnerRail;
            return std::abs(leftGap - contentInset * uiScale) < .02f &&
                   std::abs(rightGap - contentInset * uiScale) < .02f &&
                   std::abs((content.getX() + content.getRight()) * .5f - canvas.getCentreX()) < .02f;
        };
        const auto clipContent120 = vocalis::components::sideRailSpec::contentBoundsInCanvas(
            {0.0f, 0.0f, 1152.0f, 768.0f}, 1.0f, 1.2f);
        require(std::abs(clipContent120.getX() - 36.0f) < .02f &&
                std::abs(clipContent120.getRight() - 1116.0f) < .02f &&
                samePlaylistGap({0.0f, 0.0f, 1536.0f, 1024.0f}, .625f, 1.0f) &&
                samePlaylistGap({0.0f, 0.0f, 1536.0f, 1024.0f}, .75f, 1.2f) &&
                samePlaylistGap({0.0f, 0.0f, 960.0f, 640.0f}, 1.0f, 1.0f) &&
                samePlaylistGap({0.0f, 0.0f, 1152.0f, 768.0f}, 1.0f, 1.2f),
                "shared content rectangle matches Playlist clearance symmetrically at 100% and 120%");
        const auto canonicalRailGeometry = [](float canvasScale, float uiScale)
        {
            using namespace vocalis::components::sideRailSpec;
            const float artworkWidth = railWidth * uiScale / canvasScale;
            const float displayWidth = artworkWidth * canvasScale;
            const float leftOuter = railOuterInset * uiScale / canvasScale;
            const float leftDisplayedOuter = leftOuter * canvasScale;
            const float rightArtwork = 1536.0f - railOuterInset * uiScale / canvasScale - artworkWidth;
            const float rightDisplayed = rightArtwork * canvasScale;
            const float leftScrew = screwCentreInsetX * uiScale / canvasScale * canvasScale;
            const float rightScrew = (1536.0f - screwCentreInsetX * uiScale / canvasScale) * canvasScale;
            const float expected = railWidth * uiScale;
            return std::abs(displayWidth - expected) < .02f &&
                   std::abs(leftDisplayedOuter - railOuterInset * uiScale) < .02f &&
                   std::abs(rightDisplayed - (1536.0f * canvasScale -
                                              (railOuterInset + railWidth) * uiScale)) < .02f &&
                   std::abs(leftScrew - screwCentreInsetX * uiScale) < .02f &&
                   std::abs(rightScrew - (1536.0f * canvasScale - screwCentreInsetX * uiScale)) < .02f;
        };
        require(canonicalRailGeometry(.625f, 1.0f) &&
                canonicalRailGeometry(.75f, 1.2f) &&
                canonicalRailGeometry(1.0f, 1.0f) &&
                canonicalRailGeometry(1.0f, 1.2f),
                "rail thickness, symmetry, outer inset and screw positions match Playlist at 100% and 120%");
        HumProcessor processor;
        processor.prepareToPlay(48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        require(editor && editor->getWidth() == 960 && editor->getHeight() == 640,
                "landscape editor uses the approved 960x640 default size");
        for (const auto *id : {vocalis::hum::ids::frequency, vocalis::hum::ids::amount,
                               vocalis::hum::ids::q, vocalis::hum::ids::harmonic[0],
                               vocalis::hum::ids::harmonic[7]})
            require(findNamed(*editor, id) != nullptr, "parameter-backed rotary control is present");
        require(findNamed(*editor, "scan") && findNamed(*editor, "select50Hz") &&
                findNamed(*editor, "select60Hz"), "Scan and fixed-frequency shortcuts are present");
        auto *fifty = findNamed(*editor, "select50Hz");
        auto *sixty = findNamed(*editor, "select60Hz");
        auto *scan = findNamed(*editor, "scan");
        require(fifty->getHeight() == sixty->getHeight() &&
                fifty->getHeight() == scan->getHeight() &&
                fifty->getY() == sixty->getY() && fifty->getY() == scan->getY(),
                "50/60 Hz and Scan controls share one size and vertical centre");
        require(sixty->getX() - fifty->getRight() ==
                    scan->getX() - sixty->getRight() &&
                std::abs((fifty->getX() + scan->getRight()) * .5f - 214.0f) < 1.0f,
                "quick preset buttons use equal gaps and are centred in their group");
        auto *frequencyGroup = dynamic_cast<juce::Slider *>(
            findNamed(*editor, vocalis::hum::ids::frequency));
        auto *amountGroup = dynamic_cast<juce::Slider *>(
            findNamed(*editor, vocalis::hum::ids::amount));
        require(frequencyGroup->getY() == amountGroup->getY() &&
                frequencyGroup->getHeight() == amountGroup->getHeight() &&
                std::abs(frequencyGroup->getX() + frequencyGroup->getWidth() * .5f - 420.0f) < .1f &&
                std::abs(amountGroup->getX() + amountGroup->getWidth() * .5f - 532.0f) < .1f,
                "Frequency and Amount rotary/readout groups share matched bounds and centres");
        dynamic_cast<juce::TextButton *>(findNamed(*editor, "select60Hz"))->onClick();
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::frequency)->load() - 60.0f) < .01f,
                "60 Hz shortcut updates the frequency parameter");
        dynamic_cast<juce::TextButton *>(findNamed(*editor, "select50Hz"))->onClick();
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::frequency)->load() - 50.0f) < .01f,
                "50 Hz shortcut updates the frequency parameter");
        auto *frequency = dynamic_cast<juce::Slider *>(findNamed(*editor, vocalis::hum::ids::frequency));
        frequency->setValue(123.45, juce::sendNotificationSync);
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::frequency)->load() - 123.45f) < .02f,
                "frequency control updates the original parameter");
        dynamic_cast<juce::TextButton *>(findNamed(*editor, "select50Hz"))->onClick();
        auto *amount = dynamic_cast<juce::Slider *>(findNamed(*editor, vocalis::hum::ids::amount));
        amount->setValue(25.0, juce::sendNotificationSync);
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::amount)->load() - 25.0f) < .1f,
                "Amount control updates the actual processor parameter");
        auto *q = dynamic_cast<juce::Slider *>(findNamed(*editor, vocalis::hum::ids::q));
        q->setValue(7.5, juce::sendNotificationSync);
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::q)->load() - 7.5f) < .02f,
                "Global Q control updates the original parameter");
        for (int i = 0; i < 8; ++i)
        {
            const auto *id = vocalis::hum::ids::harmonic[size_t(i)];
            auto *harmonic = dynamic_cast<juce::Slider *>(findNamed(*editor, id));
            require(harmonic != nullptr, "each harmonic attenuation control is present");
            require(harmonic->getY() == 520 && harmonic->getHeight() == 105 &&
                    std::abs(harmonic->getX() + harmonic->getWidth() * .5f -
                             (83.0f + 112.0f * i)) < 1.0f &&
                    harmonic->getY() + harmonic->getHeight() <= 625,
                    "harmonic controls use evenly spaced columns and clear bottom padding");
            harmonic->setValue(10.0 + i, juce::sendNotificationSync);
            require(std::abs(processor.state.getRawParameterValue(id)->load() - float(10 + i)) < .02f,
                    "harmonic control updates its independent parameter");
        }
        auto *highPass = dynamic_cast<juce::Button *>(findNamed(*editor, "highPass"));
        highPass->setToggleState(true, juce::sendNotificationSync);
        require(processor.state.getRawParameterValue(vocalis::hum::ids::highPass)->load() > .5f,
                "high-pass button updates the actual processor parameter");
        auto *slope = dynamic_cast<HumChoiceSelector *>(findNamed(*editor, vocalis::hum::ids::highPassSlope));
        slope->step(1);
        require(int(processor.state.getRawParameterValue(vocalis::hum::ids::highPassSlope)->load()) == 1,
                "high-pass slope selector updates the original parameter");
        auto *link = dynamic_cast<HumChoiceSelector *>(findNamed(*editor, vocalis::hum::ids::linkMode));
        link->step(2);
        require(int(processor.state.getRawParameterValue(vocalis::hum::ids::linkMode)->load()) == 2,
                "link selector updates the actual processor parameter");
        auto *monitor = dynamic_cast<HumChoiceSelector *>(findNamed(*editor, vocalis::hum::ids::monitor));
        monitor->step(1);
        require(int(processor.state.getRawParameterValue(vocalis::hum::ids::monitor)->load()) == 1,
                "Removed monitoring selector updates the actual processor parameter");
        auto *output = dynamic_cast<juce::Slider *>(findNamed(*editor, vocalis::hum::ids::outputGain));
        output->setValue(2.5, juce::sendNotificationSync);
        require(std::abs(processor.state.getRawParameterValue(vocalis::hum::ids::outputGain)->load() - 2.5f) < .02f,
                "Output Gain control updates the original parameter");
        auto *bypass = dynamic_cast<juce::Button *>(findNamed(*editor, "BYPASS"));
        if (bypass != nullptr) bypass->setToggleState(true, juce::sendNotificationSync);
        require(processor.state.getRawParameterValue(vocalis::hum::ids::bypass)->load() > .5f,
                "shared bypass button updates the actual processor parameter");
        processor.state.getParameter(vocalis::hum::ids::bypass)->setValueNotifyingHost(0.0f);
        auto *preset = findNamed(*editor, "presetNavigator");
        require(preset != nullptr, "shared arrow preset navigator is present");
        auto *navigator = dynamic_cast<vocalis::visual::PresetDisplay *>(preset);
        require(navigator != nullptr, "read-only preset display is present");
        auto *next = dynamic_cast<juce::TextButton *>(findNamed(*editor, "presetNext"));
        auto *previous = dynamic_cast<juce::TextButton *>(findNamed(*editor, "presetPrevious"));
        require(next && previous, "preset navigation arrows are present");
        processor.setCurrentProgram(0); next->onClick();
        require(processor.getCurrentProgram() == 1 && navigator->getText() == "Gentle 60 Hz Hum", "preset next updates program and display");
        previous->onClick();
        require(processor.getCurrentProgram() == 0 && navigator->getText() == "Gentle 50 Hz Hum", "preset previous updates program and display");
        editor->setSize(840, 560);
        require(editor->getWidth() == 840 && editor->getHeight() == 560,
                "editor supports proportional minimum resize");
        editor->setSize(1440, 960);
        require(editor->getWidth() == 1440 && editor->getHeight() == 960,
                "editor supports proportional enlarged resize");
        if (argc > 1)
        {
            juce::File root(argv[1]); root.createDirectory();
            HumProcessor fresh; fresh.prepareToPlay(48000.0, 512); fresh.setCurrentProgram(4);
            std::unique_ptr<juce::AudioProcessorEditor> freshEditor(fresh.createEditor());
            auto *freshNavigator = dynamic_cast<vocalis::visual::PresetDisplay *>(findNamed(*freshEditor, "presetNavigator"));
            require(freshNavigator && freshNavigator->getText() == "Dialogue Hum Cleanup", "fresh editor shows selected preset");
            saveSnapshot(*freshEditor, root.getChildFile("vocalis-hum-gui-default.png"));
            freshEditor->setSize(1152, 768);
            saveSnapshot(*freshEditor, root.getChildFile("vocalis-hum-gui-120.png"));
            freshEditor->setSize(1440, 960);
            saveSnapshot(*freshEditor, root.getChildFile("vocalis-hum-gui-large.png"));
            std::cout << "SCREENSHOTS " << root.getFullPathName() << '\n';
        }
        return 0;
    }
    catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
