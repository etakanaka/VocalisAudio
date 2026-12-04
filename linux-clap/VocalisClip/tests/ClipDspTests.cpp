// Copyright (C) 2026 Enos Takanaka. SPDX-License-Identifier: AGPL-3.0-or-later
#include "DSP/ClipDetector.h"
#include "DSP/ClipEngine.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace { void require(bool ok, const char* msg) { if (!ok) { std::cerr << "FAIL: " << msg << '\n'; std::exit(1); } } }
int main() {
    constexpr int n = 16384;
    constexpr float pi = 3.14159265358979323846f;
    std::vector<float> clean(n), clipped(n);
    for (int i=0;i<n;++i) {
        clean[static_cast<std::size_t>(i)] = .95f*std::sin(2*pi*440*i/44100.0f) + .12f*std::sin(2*pi*900*i/44100.0f);
        clipped[static_cast<std::size_t>(i)] = std::min(.72f, clean[static_cast<std::size_t>(i)]);
    }
    const float* posOnly[]{clipped.data()};
    const auto detected = vocalis::clip::analyse(posOnly, 1, clipped.size());
    require(detected.reliable, "positive-only clipping detected");
    require(std::abs(detected.positive - .72f) < .02f, "positive threshold estimate");
    require(detected.negativeRuns == 0, "undamaged negative polarity remains independent");
    const float* cleanOnly[]{clean.data()};
    const auto cleanResult = vocalis::clip::analyse(cleanOnly, 1, clean.size());
    require(!cleanResult.reliable, "loud unclipped negative control refused");
    std::vector<float> transient(n,0.0f); transient[2048]=1.2f; transient[8180]=-1.1f;
    const float* transientInput[]{transient.data()};
    require(!vocalis::clip::analyse(transientInput,1,transient.size()).reliable,"isolated over-full-scale transients refused");
    std::vector<float> symmetric(n);
    for (int i=0;i<n;++i) symmetric[static_cast<std::size_t>(i)] = std::clamp(clean[static_cast<std::size_t>(i)], -.65f, .65f);
    const float* symmetricInput[]{symmetric.data()};
    const auto symmetricResult = vocalis::clip::analyse(symmetricInput, 1, symmetric.size());
    require(symmetricResult.reliable && symmetricResult.negativeRuns > 0, "symmetric clipping detected");
    const double before= [&]{double e=0;for(int i=0;i<n;++i){auto d=symmetric[i]-clean[i];e+=d*d;}return e;}();
    auto error=[&](const std::vector<float>& v){double e=0;for(int i=0;i<n;++i){auto d=v[i]-clean[i];e+=d*d;}return e;};
    std::vector<float> low=symmetric, medium=symmetric, high=symmetric;
    vocalis::clip::repair(low.data(),low.size(),.63f,.63f,vocalis::clip::Quality::low);
    vocalis::clip::repair(medium.data(),medium.size(),.63f,.63f,vocalis::clip::Quality::medium);
    vocalis::clip::repair(high.data(),high.size(),.63f,.63f,vocalis::clip::Quality::high);
    const double lowError=error(low), mediumError=error(medium), after=error(high);
    require(std::isfinite(after), "reconstruction remains finite");
    require(after < before, "repair lowers fixture RMSE");
    require(lowError<before && mediumError<before && after<before,"each quality mode lowers fixture RMSE");
    require(std::abs(lowError-mediumError)>1.0e-8 && std::abs(mediumError-after)>1.0e-8,"quality modes use measurably different reconstruction");
    std::vector<float> silence(512, 0.0f); const float* silent[]{silence.data()};
    const auto noAudio=vocalis::clip::analyse(silent,1,silence.size());
    require(!noAudio.reliable, "silence refused");
    std::vector<float> negative(n);
    for(int i=0;i<n;++i) negative[static_cast<std::size_t>(i)]=std::max(-.58f,clean[static_cast<std::size_t>(i)]);
    const float* negativeInput[]{negative.data()};
    const auto negativeResult=vocalis::clip::analyse(negativeInput,1,negative.size());
    require(negativeResult.reliable && negativeResult.negativeRuns>=3 && negativeResult.positiveRuns==0,"negative-only clipping detected");
    require(std::abs(negativeResult.negative-.58f)<.02f,"negative threshold estimate");
    std::vector<float> asymmetric(n);
    for(int i=0;i<n;++i) asymmetric[static_cast<std::size_t>(i)]=std::clamp(clean[static_cast<std::size_t>(i)],-.58f,.72f);
    const float* asymmetricInput[]{asymmetric.data()};
    const auto asymmetricResult=vocalis::clip::analyse(asymmetricInput,1,asymmetric.size());
    require(asymmetricResult.reliable && asymmetricResult.positiveRuns>0 && asymmetricResult.negativeRuns>0,"asymmetric clipping detected independently");
    require(std::abs(asymmetricResult.positive-.72f)<.02f && std::abs(asymmetricResult.negative-.58f)<.02f,"asymmetric threshold values");
    std::vector<float> soft(n);
    for(int i=0;i<n;++i) soft[static_cast<std::size_t>(i)]=std::tanh(2.0f*clean[static_cast<std::size_t>(i)])/std::tanh(2.0f);
    const float* softInput[]{soft.data()};
    require(!vocalis::clip::analyse(softInput,1,soft.size()).reliable,"soft saturation without plateaus refused");
    for(const float rate:{44100.0f,48000.0f,96000.0f}) {
        std::vector<float> rateClip(n);
        for(int i=0;i<n;++i) {
            const float s=.92f*std::sin(2*pi*731.0f*i/rate)+.08f*std::sin(2*pi*1703.0f*i/rate);
            rateClip[static_cast<std::size_t>(i)]=std::min(.72f,s);
        }
        const float* rateInput[]{rateClip.data()};
        const auto rateResult=vocalis::clip::analyse(rateInput,1,rateClip.size());
        require(rateResult.reliable && std::abs(rateResult.positive-.72f)<.02f,"threshold detection across sample rates");
    }
    std::cout << "positive-only threshold=" << detected.positive << " evidence=" << detected.confidence
              << " runs=" << detected.positiveRuns << " abs error=" << std::abs(detected.positive-.72f)
              << " dB error=" << std::abs(20.0f*std::log10(detected.positive/.72f))
              << "; negative-only threshold=" << negativeResult.negative << " runs=" << negativeResult.negativeRuns
              << " abs error=" << std::abs(negativeResult.negative-.58f)
              << "; clean/soft/silence/transient false accepts=0/4"
              << " RMSE ratio low/medium/high=" << std::sqrt(lowError/before) << "/" << std::sqrt(mediumError/before)
              << "/" << std::sqrt(after/before) << "; RMSE before/LOW/MEDIUM/HIGH="
              << std::sqrt(before/n) << "/" << std::sqrt(lowError/n) << "/"
              << std::sqrt(mediumError/n) << "/" << std::sqrt(after/n) << '\n';
}
