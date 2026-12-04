/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#include "PluginProcessor.h"
#include <functional>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>
#include <sys/resource.h>
using namespace juce;
void expect(bool ok, const char *what)
{
    if (!ok)
        throw std::runtime_error(what);
}
MemoryBlock encode(const ValueTree &tree)
{
    MemoryBlock data;
    auto xml = tree.createXml();
    AudioProcessor::copyXmlToBinary(*xml, data);
    return data;
}
void process(PlaylistProcessor &p, int blocks = 400, float amplitude = .03f)
{
    AudioBuffer<float> b(2, 256);
    MidiBuffer midi;
    for (int k = 0; k < blocks; ++k)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 256; ++i)
                b.setSample(c, i, amplitude * std::sin(float(k * 256 + i) * .130506f));
        p.processBlock(b, midi);
    }
}
std::array<float, 9> snapshot(PlaylistProcessor &p)
{
    std::array<float, 9> a{};
    for (int i = 0; i < 9; ++i)
        a[i] = p.getParameters()[i]->getValue();
    return a;
}
int main(int argc, char **argv)
{
    ScopedJuceInitialiser_GUI init;
    File out = argc > 1 ? File(argv[1]) : File::getSpecialLocation(File::tempDirectory);
    out.createDirectory();
    if (argc > 2 && String(argv[2]) == "--record-contract")
    {
        PlaylistProcessor p;
        String contract =
            "Product=Vocalis "
            "Playlist\nManufacturer=Vcls\nPlugin=Vply\nBundle=audio.vocalis.playlist\nAudioCID="
            "ABCDEF019182FAEB56636C7356706C79\nControllerCID=ABCDEF011234ABCD56636C7356706C79\nGUI="
            "960x640; logical1536x1024; minimum840x560; max1536x1024; aspect3:2\n";
        for (auto *parameter : p.getParameters())
        {
            auto *r = dynamic_cast<RangedAudioParameter *>(parameter);
            expect(r, "ranged parameter");
            const auto &range = r->getNormalisableRange();
            contract += r->paramID + " | " + r->getName(80) + " | " + String(range.start, 8) +
                        " .. " + String(range.end, 8) + " step=" + String(range.interval, 8) +
                        " defaultRaw=" + String(r->convertFrom0to1(r->getDefaultValue()), 8) +
                        " defaultNormalized=" + String(r->getDefaultValue(), 8) + "\n";
        }
        for (int i = 0; i < 8; ++i)
        {
            p.setCurrentProgram(i);
            MemoryBlock data;
            p.getStateInformation(data);
            expect(out.getChildFile("factory-before-" + String(i) + ".vplaylist")
                       .replaceWithData(data.getData(), data.getSize()),
                   "fixture save");
            contract += "Factory " + String(i) + " " + p.getProgramName(i) + " ";
            for (auto id : paramIds)
                contract += String(p.state.getRawParameterValue(id)->load(), 8) + " ";
            contract += "\n";
        }
        expect(out.getChildFile("compatibility-contract.txt").replaceWithText(contract),
               "contract save");
        std::cout << contract;
        return 0;
    }
    int failures = 0;
    auto test = [&](const char *name, const std::function<void()> &fn)
    {
        try
        {
            fn();
            std::cout << "PASS " << name << '\n';
        }
        catch (const std::exception &e)
        {
            ++failures;
            std::cout << "FAIL " << name << ": " << e.what() << '\n';
        }
    };
    test("parameter contract and original factory values", [&] {
        PlaylistProcessor p;
        const float defaults[]={1,9,12,0,-45,0,0,0,0};
        const float lo[]={0,0,0,0,-72,-1,0,-12,0}, hi[]={2,18,24,1,-24,1,1,6,1};
        for(int i=0;i<9;++i) {
            auto* q=p.state.getParameter(paramIds[i]);
            expect(q && q->paramID==paramIds[i] && q->getVersionHint()==1,"parameter identity/version");
            expect(std::abs(p.state.getRawParameterValue(paramIds[i])->load()-defaults[i])<.001,"default");
            expect(q->convertFrom0to1(0)==lo[i] && q->convertFrom0to1(1)==hi[i],"range");
        }
        const float expected[8][9]={{1,9,12,0,-45,0,0,0,0},{1,9,12,0,-42,-.1f,1,0,0},
          {1,12,12,0,-45,0,0,0,0},{1,6,9,0,-42,.1f,1,0,0},{1,9,15,1,-42,0,0,-1,0},
          {2,6,9,0,-48,0,0,-1,0},{1,9,12,0,-45,0,0,-1,0},{0,3,6,0,-42,0,0,0,0}};
        for(int n=0;n<8;++n) {
            expect(p.loadPreset(out.getChildFile("factory-before-"+String(n)+".vplaylist")),"pre-edit fixture");
            for(int i=0;i<9;++i) expect(std::abs(p.state.getRawParameterValue(paramIds[i])->load()-expected[n][i])<.001,"factory contract");
        }
    });
    test("200 instance lifecycles and sample-peak telemetry", [] {
        rusage usage{};getrusage(RUSAGE_SELF,&usage);auto before=usage.ru_maxrss;
        for(int n=0;n<200;++n) {
            PlaylistProcessor p;p.prepareToPlay(n%2?44100:96000,256);
            p.state.getParameter("vp_max_up")->setValueNotifyingHost(0);
            p.state.getParameter("vp_max_down")->setValueNotifyingHost(0);
            AudioBuffer<float> b(2,256);MidiBuffer m;
            for(int c=0;c<2;++c) for(int i=0;i<256;++i) b.setSample(c,i,.1f);
            p.processBlock(b,m);
            expect(std::abs(p.inputPeak[0].load()-.1f)<1e-6 && p.outputPeak[0].load()==0,
                   "input telemetry and silent priming");
            for (int start=256; start<=p.getLatencySamples(); start+=256) {
                for(int c=0;c<2;++c) for(int i=0;i<256;++i) b.setSample(c,i,.1f);
                p.processBlock(b,m);
            }
            expect(std::abs(p.outputPeak[0].load()-.1f)<1e-6,"sample peak telemetry after latency");
            p.releaseResources();
        }
        getrusage(RUSAGE_SELF,&usage);std::cout<<"  lifecycle RSS high-water before/after="<<before<<"/"<<usage.ru_maxrss<<" KiB\n";
    });
    test("prepare resets all published telemetry",
         []
         {
             PlaylistProcessor p;
             p.prepareToPlay(48000, 256);
             process(p, 1000);
             expect(p.activity && p.applied > 1, "setup not active");
             p.prepareToPlay(96000, 256);
             expect(p.applied == 0 && p.detector == -120 && !p.activity,
                    "stale gain/detector/activity after prepare");
             expect(!p.clipped && p.inputPeak[0] == 0 && p.outputPeak[0] == 0, "stale peak latch");
         });
    test("silence recovery reaches unity rather than deadband residue",
         []
         {
             playlist::Engine e;
             e.prepare(48000);
             playlist::Controls c;
             float buffer[256];
             float *ptr[] = {buffer};
             for (int k = 0; k < 2000; ++k)
             {
                 for (int i = 0; i < 256; ++i)
                     buffer[i] = .03f * std::sin(float(k * 256 + i) * .130506f);
                 e.process(ptr, 1, 256, c);
             }
             double before = e.applied();
             for (int k = 0; k < 4000; ++k)
             {
                 std::fill(std::begin(buffer), std::end(buffer), 0);
                 e.process(ptr, 1, 256, c);
             }
             std::cout << "  idle correction before=" << before << " after=" << e.applied()
                       << " dB\n";
             expect(e.applied() < .001, "silence leaves positive correction indefinitely");
         });
    test("nonfinite prepare rate cannot poison detector",
         []
         {
             for (double sr : {std::numeric_limits<double>::quiet_NaN(),
                               std::numeric_limits<double>::infinity(), 0.})
             {
                 playlist::Engine e;
                 e.prepare(sr);
                 float a[64];
                 std::fill(std::begin(a), std::end(a), .1f);
                 float *ptr[] = {a};
                 auto r = e.process(ptr, 1, 64, {});
                 expect(std::isfinite(r.level) && std::isfinite(r.gain),
                        "invalid rate poisons published detector/gain");
             }
         });
    test("empty/wrong/duplicate state leaves current controls intact",
         []
         {
             for (int mode = 0; mode < 4; ++mode)
             {
                 PlaylistProcessor p;
                 p.setCurrentProgram(5);
                 auto before = snapshot(p);
                 ValueTree tree("VocalisPlaylistState");
                 tree.setProperty("schemaVersion", 1, nullptr);
                 if (mode > 0)
                 {
                     tree = p.state.copyState();
                     tree.setProperty("schemaVersion", 1, nullptr);
                     if (mode == 1)
                         tree.getChild(0).removeProperty("value", nullptr);
                     if (mode == 2)
                         tree.addChild(tree.getChild(0).createCopy(), -1, nullptr);
                     if (mode == 3)
                         tree.getChild(0).setProperty("value", "not-a-number", nullptr);
                 }
                 auto data = encode(tree);
                 p.setStateInformation(data.getData(), int(data.getSize()));
                 expect(snapshot(p) == before && p.getCurrentProgram() == 5,
                        "malformed state changed parameters/preset metadata");
             }
         });
    test("user load reports rejected payloads",
         [&]
         {
             for (const char *value : {"nan", "inf", "not-a-number"})
             {
                 PlaylistProcessor p;
                 p.setCurrentProgram(3);
                 auto before = snapshot(p);
                 auto tree = p.state.copyState();
                 tree.setProperty("schemaVersion", 1, nullptr);
                 tree.getChild(0).setProperty("value", value, nullptr);
                 auto data = encode(tree);
                 auto file = File::getSpecialLocation(File::tempDirectory).getNonexistentChildFile("playlist-invalid", ".vplaylist");
                 expect(file.replaceWithData(data.getData(), data.getSize()),
                        "write invalid fixture");
                 expect(!p.loadPreset(file), "loadPreset returned success for invalid data");
                 expect(snapshot(p) == before && p.getCurrentProgram() == 3,
                        "failed load mutated controls");
                 file.deleteFile();
             }
         });
    test("golden factory state and repeated saves",
         [&]
         {
             PlaylistProcessor p;
             for (int i = 0; i < 8; ++i)
             {
                 auto file = out.getChildFile("factory-before-" + String(i) + ".vplaylist");
                 expect(file.existsAsFile(), "missing pre-edit factory fixture");
                 expect(p.loadPreset(file), "pre-edit factory fixture rejected");
                 auto expected = snapshot(p);
                 for (int repeat = 0; repeat < 20; ++repeat)
                 {
                     MemoryBlock data;
                     p.getStateInformation(data);
                     PlaylistProcessor other;
                     other.setStateInformation(data.getData(), int(data.getSize()));
                     expect(snapshot(other) == expected && other.getCurrentProgram() == i,
                            "state drift");
                     p.setStateInformation(data.getData(), int(data.getSize()));
                 }
             }
         });
    test("foreign/future/truncated state is ignored",
         []
         {
             PlaylistProcessor p;
             p.setCurrentProgram(4);
             auto before = snapshot(p);
             auto tree = p.state.copyState();
             tree.setProperty("schemaVersion", 999, nullptr);
             auto data = encode(tree);
             p.setStateInformation(data.getData(), int(data.getSize()));
             expect(snapshot(p) == before, "future schema loaded");
             p.setStateInformation(data.getData(), 3);
             expect(snapshot(p) == before, "truncated state loaded");
             ValueTree foreign("OtherPlugin");
             data = encode(foreign);
             p.setStateInformation(data.getData(), int(data.getSize()));
             expect(snapshot(p) == before, "foreign state loaded");
         });
    return failures ? 1 : 0;
}
