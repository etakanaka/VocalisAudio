/* Copyright (C) 2026 Enos Takanaka; AI-assisted using OpenAI Codex. AGPL-3.0-or-later. */
#include "PluginEditor.h"
#include "ui/PlaylistLayout.h"
#include "Components/VocalisSideRails.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace juce;
namespace l = playlistui;
void require(bool ok, const String &message)
{
    if (!ok)
        throw std::runtime_error(message.toStdString());
}
namespace juce::detail { bool dispatchNextMessageOnSystemQueue(bool); }
void pump(int ms)
{
    const auto end = Time::getMillisecondCounter() + uint32(ms);
    while (Time::getMillisecondCounter() < end)
    {
        detail::dispatchNextMessageOnSystemQueue(true);
        Thread::sleep(1);
    }
}
float textWidth(const String &text, float size)
{
    return GlyphArrangement::getStringWidth(Font(FontOptions(size)), text);
}
void disjoint(Rectangle<float> a, Rectangle<float> b, const String &name)
{
    require(!a.intersects(b), "collision: " + name);
}
Component *named(Component &root, const String &name)
{
    if (root.getName() == name)
        return &root;
    for (auto *c : root.getChildren())
        if (auto *r = named(*c, name))
            return r;
    return nullptr;
}
TextButton *button(Component &root, const String &text)
{
    if (auto *b = dynamic_cast<TextButton *>(&root))
        if (b->getButtonText() == text)
            return b;
    for (auto *c : root.getChildren())
        if (auto *b = button(*c, text))
            return b;
    return nullptr;
}
void snapshot(Component &editor, const File &folder, const String &name)
{
    auto file = folder.getChildFile(name);
    file.deleteFile();
    auto stream = file.createOutputStream();
    require(stream != nullptr, "snapshot stream");
    PNGImageFormat png;
    require(
        png.writeImageToStream(editor.createComponentSnapshot(editor.getLocalBounds()), *stream),
        "snapshot encode");
}
int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI init;
    try
    {
        require(String(l::text("inputSubtitle").text) == "SAMPLE PEAK" &&
                    String(l::text("outputSubtitle").text) == "SAMPLE PEAK",
                "sample peak meters mislabeled");
        // Fractional gain limits must not generate auto-precision float strings that clip.
        require(l::scaleCaption(-5.866666f) == "-6" && l::scaleCaption(3.966666f) == "+4" &&
                    l::scaleCaption(-.01f) == "0", "whole-dB ring captions");
        for (float down : {0.f,.1f,17.6f,24.f})
            for (float up : {0.f,.1f,11.9f,18.f})
                for (int tick=-3;tick<=3;++tick) {
                    const auto text=l::scaleCaption(tick<0?tick*down/3:tick*up/3);
                    require(juce::GlyphArrangement::getStringWidth(
                        juce::Font(vocalis::branding::options(22)),text)<=l::scaleLabel(tick).getWidth(),
                        "fractional-limit ring caption clips");
                }
        // Check the actual regions used by paint, not a separate set of assumed coordinates.
        for (size_t i = 0; i < l::textRegions.size(); ++i)
        {
            const auto &r = l::textRegions[i];
            require(l::canvas.toFloat().contains(r.bounds), String(r.id) + " outside canvas");
            require(textWidth(r.text, r.size) <= r.bounds.getWidth(),
                    String(r.id) + " text too wide: " + String(textWidth(r.text, r.size)) + " > " +
                        String(r.bounds.getWidth()));
            require(r.bounds.getHeight() >= r.size, String(r.id) + " height too small");
            for (size_t j = i + 1; j < l::textRegions.size(); ++j)
                disjoint(r.bounds, l::textRegions[j].bounds,
                         String(r.id) + " / " + l::textRegions[j].id);
        }
        const std::array<l::Rect, 6> headerControls{
            {l::previous, l::preset, l::next, l::loadUserPreset, l::save, l::bypass}};
        for (size_t i = 0; i < headerControls.size(); ++i)
        {
            require(l::header.contains(headerControls[i]), "header control bounds");
            for (size_t j = i + 1; j < headerControls.size(); ++j)
                disjoint(headerControls[i].toFloat(), headerControls[j].toFloat(),
                         "header controls");
            for (auto id : {"wordmark", "product", "subtitle"})
                disjoint(headerControls[i].toFloat(), l::text(id).bounds,
                         "branding/header controls");
        }
        constexpr float defaultCanvasScale = 0.625f;
        const float railX = vocalis::components::sideRailSpec::railOuterInset / defaultCanvasScale;
        const float railWidth = vocalis::components::sideRailSpec::railWidth / defaultCanvasScale;
        const std::array<Rectangle<float>, 2> canonicalRails{{
            {railX, 0, railWidth, float(l::canvas.getHeight())},
            {float(l::canvas.getRight()) - railX - railWidth, 0, railWidth,
             float(l::canvas.getHeight())}}};
        require(std::abs(canonicalRails[0].getWidth() - canonicalRails[1].getWidth()) < .001f,
                "canonical shared rail width symmetry");
        const float referenceInset = vocalis::components::sideRailSpec::contentInset;
        const float leftGap = l::outerContentEdge * defaultCanvasScale -
                              (railX + railWidth) * defaultCanvasScale;
        const float rightGap = (float(l::canvas.getRight()) - railX - railWidth) * defaultCanvasScale -
                               l::header.getRight() * defaultCanvasScale;
        require(std::abs(leftGap - referenceInset) < .01f &&
                    std::abs(rightGap - referenceInset) < .01f,
                "chassis content insets match Meter's canonical spacing");
        require(l::input.getWidth() == l::output.getWidth() &&
                    l::output.getX() == 1536 - l::input.getRight(),
                "side-panel symmetry");
        for (const auto &panel : {l::header, l::input, l::centre, l::output, l::lower})
        {
            require(l::canvas.toFloat().contains(panel.toFloat().expanded(3)),
                    "panel frame clipped");
            for (auto rail : canonicalRails)
                disjoint(panel.toFloat().expanded(3), rail.toFloat(), "rail/panel overlap");
        }
        for (const auto &s : l::screws)
        {
            const float radius = vocalis::components::screwNominalDiameter(s.size) * .5f / .625f;
            Rectangle<float> ink{s.x - radius - 2, s.y - radius - 2, 2 * radius + 5,
                                 2 * radius + 5};
            require(l::canvas.toFloat().contains(ink), "screw clipped");
            bool contained = false;
            for (auto panel : {l::header, l::input, l::output, l::lower})
                contained |= panel.toFloat().contains(ink);
            require(contained, "screw crosses panel/rail edge");
        }
        for (int i = -3; i <= 3; ++i)
        {
            auto bounds = l::scaleLabel(i);
            require(l::centre.toFloat().contains(bounds), "scale outside panel");
            for (const auto &r : l::textRegions)
                disjoint(bounds, r.bounds, String("scale/") + r.id);
            disjoint(bounds, l::increase.toFloat(), "zero/dial");
            for (int j = i + 1; j <= 3; ++j)
                disjoint(bounds, l::scaleLabel(j), "scale values");
            auto a = l::polar(float(i) * 1.48f / 3, l::tickInner),
                 b = l::polar(float(i) * 1.48f / 3, l::tickOuter);
            require(!bounds.intersects(Line<float>{a, b}), "scale label/tick collision");
        }
        for (auto id : {"applied", "gainValue", "gainUnit", "target", "detector", "detectorValue"})
        {
            auto r = l::text(id).bounds;
            for (auto p : {r.getTopLeft(), r.getTopRight(), r.getBottomLeft(), r.getBottomRight()})
                require(p.getDistanceFrom({l::circleX, l::circleY}) < l::innerRadius - 1,
                        String(id) + " touches inner bezel");
        }
        require(l::text("explanation").bounds.getY() > l::circleY + l::outerRadius + 4,
                "footer/ring overlap");
        for (int side = 0; side < 2; ++side)
        {
            auto panel = side == 0 ? l::input : l::output;
            for (int c = 0; c < 2; ++c)
            {
                auto well = l::meterWell(side, c);
                require(panel.contains(well), "meter outside panel");
                require(l::meterWell(0, c).translated(1100, 0) == l::meterWell(1, c),
                        "meter offsets asymmetric");
                for (int d : {0, -6, -12, -24, -36, -48, -60})
                    disjoint(well.toFloat(), l::meterTick(side, d), "meter/scale label");
            }
        }
        PlaylistProcessor processor;
        std::unique_ptr<AudioProcessorEditor> editor(processor.createEditor());
        editor->setVisible(true); // Match host attachment visibility without a native peer.
        const auto presetBounds = l::previous.getUnion(l::preset).getUnion(l::next);
        const std::array<std::pair<Component *, l::Rect>, 15> actualBounds{
            {{named(*editor, "presetNavigator"), presetBounds},
             {button(*editor, "SAVE"), l::save},
             {button(*editor, "LOAD"), l::loadUserPreset},
             {button(*editor, "BYPASS"), l::bypass},
             {named(*editor, "vp_max_up"), l::increase},
             {button(*editor, "-"), l::minus},
             {button(*editor, "+"), l::plus},
             {button(*editor, "-24"), l::targets[0]},
             {button(*editor, "-18"), l::targets[1]},
             {button(*editor, "-14"), l::targets[2]},
             {named(*editor, "response"), l::response},
             {named(*editor, "vp_tone"), l::tone},
             {named(*editor, "vp_threshold"), l::threshold},
             {named(*editor, "vp_output"), l::outputTrim},
             {named(*editor, "vp_max_down"), l::maximumReductionSlider}}};
        for (auto [component, expected] : actualBounds)
        {
            require(component, "missing layout control");
            require(component->getBounds() == expected,
                    "control differs from shared layout: " + component->getName());
        }
        for (auto control : {l::increase, l::minus, l::plus, l::targets[0], l::targets[1],
                             l::targets[2], l::response, l::tone, l::tonalEnable, l::threshold})
            for (const auto &r : l::textRegions)
                disjoint(control.toFloat(), r.bounds, "text/control: " + String(r.id));
        auto *preset = dynamic_cast<vocalis::components::VocalisPresetNavigator *>(
            named(*editor, "presetNavigator"));
        auto *response = dynamic_cast<ComboBox *>(named(*editor, "response"));
        require(preset && response, "arrow-only preset navigation and response selector");
        auto &look = dynamic_cast<PlaylistLook &>(editor->getLookAndFeel());
        for (int n = 1; n <= 8; ++n)
        {
            preset->nextButton().triggerClick();
            pump(10);
            const int index = n % 8;
            require(processor.getCurrentProgram() == index && processor.matchesCurrentProgram(),
                    "next-arrow preset application");
            require(preset->presetLabel().getText() == processor.getProgramName(index),
                    "preset name follows arrow selection");
            require(textWidth(processor.getProgramName(index), 24) <=
                        preset->presetLabel().getWidth() /
                            preset->presetLabel().getMinimumHorizontalScale(),
                    "long preset clipped: " + processor.getProgramName(index));
        }
        processor.setCurrentProgram(7);
        preset->nextButton().triggerClick();
        pump(10);
        require(processor.getCurrentProgram() == 0, "next preset wrap");
        preset->previousButton().triggerClick();
        pump(10);
        require(processor.getCurrentProgram() == 7, "previous preset wrap");
        response->setSelectedId(2, sendNotificationSync);
        require(processor.state.getRawParameterValue("vp_response")->load() == 1,
                "response attachment");
        for (auto id : {"vp_threshold", "vp_max_down"})
        {
            auto *s = dynamic_cast<Slider *>(named(*editor, id));
            require(s, "slider missing");
            for (auto *child : s->getChildren())
                if (auto *label = dynamic_cast<Label *>(child))
                    require(look.getLabelFont(*label).getHeight() == 25,
                            "numeric editing font differs from readout");
            auto bounds = look.getSliderLayout(*s);
            require(s->getLocalBounds().contains(bounds.sliderBounds) &&
                        s->getLocalBounds().contains(bounds.textBoxBounds),
                    "slider subcomponent clipped");
            int radius = String(id) == "vp_threshold" ? 42 : 11;
            for (int end : {bounds.sliderBounds.getX(), bounds.sliderBounds.getRight()})
            {
                Rectangle<int> paint{end - radius, bounds.sliderBounds.getCentreY() - radius,
                                     radius * 2, radius * 2};
                require(s->getLocalBounds().contains(paint), "slider endpoint thumb clipped");
                disjoint(paint.toFloat(), bounds.textBoxBounds.toFloat(), "thumb/readout overlap");
            }
        }
        auto *down = dynamic_cast<Slider *>(named(*editor, "vp_max_down"));
        require(down && down->isVisible() && down->getParentComponent() == preset->getParentComponent(),
                "maximum reduction control is not on the main surface");
        require(button(*editor, "SETTINGS") == nullptr && button(*editor, "LOAD") &&
                    button(*editor, "LOAD")->isVisible(),
                "Settings removed while user-preset loading remains accessible");
        down->setValue(8.4, sendNotificationSync);
        require(std::abs(processor.state.getRawParameterValue("vp_max_down")->load() - 8.4f) < .06f,
                "main-view maximum reduction slider binding");
        processor.state.getParameter("vp_max_down")->setValueNotifyingHost(
            processor.state.getParameter("vp_max_down")->convertTo0to1(13.7f));
        pump(10);
        require(std::abs(float(down->getValue()) - 13.7f) < .06f,
                "host maximum reduction update reaches slider");
        require(down->getTextFromValue(down->getValue()).contains("dB"),
                "maximum reduction displays parameter units");
        File folder = argc > 1 ? File(argv[1]) : File::getSpecialLocation(File::tempDirectory);
        for (int width : {840, 960, 1200, 1536})
        {
            editor->setSize(width, width * 2 / 3);
            auto &surface = *preset->getParentComponent();
            require(surface.getBounds() == l::canvas, "logical surface changed");
            for (auto *c : surface.getChildren())
            {
                require(l::canvas.contains(c->getBounds()), "child outside canvas");
                auto region = editor->getLocalArea(&surface, c->getBounds());
                require(editor->getLocalBounds().contains(region), "transformed child clipped");
                if (c->isVisible())
                {
                    auto mapped = editor->getLocalPoint(c, c->getLocalBounds().getCentre());
                    auto *hit = editor->getComponentAt(mapped);
                    require(hit && (hit == c || c->isParentOf(hit)),
                            "scaled hit-test mismatch: " + c->getName());
                }
            }
            for (auto *arrow : {&preset->previousButton(), &preset->nextButton()})
            {
                auto mapped = editor->getLocalPoint(arrow, arrow->getLocalBounds().getCentre());
                require(editor->getComponentAt(mapped) == arrow,
                        "preset arrow hit target after fractional scaling");
            }
            require(named(*editor, "preset") == nullptr, "preset dropdown remains absent");
            if (width == 960 || width == 1200)
                snapshot(*editor, folder, "layout-no-settings-" + String(width) + ".png");
        }
        processor.setCurrentProgram(0);
        for (int width : {840, 960, 1200, 1536})
        {
            editor->setSize(width, width * 2 / 3);
            for (auto *b : {button(*editor, "LOAD"), button(*editor, "SAVE"),
                            button(*editor, "BYPASS"), button(*editor, "-18")})
            {
                require(b, "button missing");
                auto mapped = editor->getLocalPoint(b, b->getLocalBounds().getCentre());
                require(editor->getComponentAt(mapped) == b, "button hit-test after scaling");
            }
            snapshot(*editor, folder, "layout-corrected-" + String(width) + ".png");
        }
        button(*editor, "-14")->onClick();
        require(processor.state.getRawParameterValue("vp_target")->load() == 2, "target callback");
        auto *toneEnable = button(*editor, "OFF");
        require(toneEnable, "tonal enable missing");
        toneEnable->setToggleState(true, sendNotificationSync);
        require(processor.state.getRawParameterValue("vp_tone_enable")->load() == 1,
                "tonal enable binding");
        processor.state.getParameter("vp_tone_enable")->setValueNotifyingHost(0);
        require(!toneEnable->getToggleState(), "tonal enable host update");
        auto *bypass = button(*editor, "BYPASS");
        bypass->setToggleState(true, sendNotificationSync);
        require(processor.state.getRawParameterValue("vp_bypass")->load() == 1, "bypass binding");
        std::cout << "PASS text widths/heights/collisions; Settings removal; relocated max-reduction "
                     "binding/host updates; preserved user-preset loading; header controls; circle "
                     "scale/zero/bezel spacing; rail/panel/meter/screw symmetry and containment; "
                     "slider endpoint ink; preset/response/target/bypass callbacks; "
                     "840/960/1200/1536 transforms, hit testing and screenshots\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
