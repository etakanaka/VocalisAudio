/* Copyright (C) 2026 Enos Takanaka, Vocalis Audio. AI-assisted using OpenAI Codex.
   SPDX-License-Identifier: AGPL-3.0-or-later */
#include "Engine.h"
#include <complex>
#include <iostream>
#include <stdexcept>
// Independent digital response of ITU-R BS.1770-5 Annex 1 tables 1 and 2 (48 kHz).
// https://www.itu.int/rec/R-REC-BS.1770-5-202311-I
std::complex<double> response(double frequency, const std::array<double, 3> &b,
                              const std::array<double, 3> &a)
{
    auto z = std::polar(1.0, -2 * 3.141592653589793 * frequency / 48000);
    return (b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z);
}
int main()
{
    try
    {
        double largest = 0;
        for (double frequency : {40., 100., 500., 997., 1500., 2000., 5000., 10000., 16000.})
        {
            const auto h =
                response(frequency, {1.53512485958697, -2.69169618940638, 1.19839281085285},
                         {1, -1.69065929318241, .73248077421585}) *
                response(frequency, {1, -2, 1}, {1, -1.99004745483398, .99007225036621});
            const double expected = -.691 + 10 * std::log10(.1 * .1 * .5 * std::norm(h));
            playlist::Engine engine;
            engine.prepare(48000);
            playlist::Controls p;
            p.up = p.down = 0;
            float a[256];
            float *ptr[] = {a};
            playlist::Reading r;
            for (int n = 0; n < 480000; n += 256)
            {
                int size = std::min(256, 480000 - n);
                for (int i = 0; i < size; ++i)
                    a[i] =
                        float(.1 * std::sin(2 * 3.141592653589793 * frequency * (n + i) / 48000));
                r = engine.process(ptr, 1, size, p);
            }
            const double error = std::abs(r.level - expected);
            largest = std::max(error, largest);
            std::cout << frequency << " Hz expected=" << expected << " measured=" << r.level
                      << " error=" << error << "\n";
            if (error > .02)
                throw std::runtime_error("published 48 kHz reference response mismatch");
        }
        std::cout << "PASS nine-frequency 48 kHz K-weight response; maximum error " << largest
                  << " units. Exponential estimate, not integrated-conformance certification.\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
