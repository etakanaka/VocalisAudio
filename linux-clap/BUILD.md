# VOCALIS corresponding build source

Engineering preview v0.2.0-preview.20261204. The history snapshots are listed by SHA-256 in each binary archive.

Select a project and build its native Linux x86-64 CLAP target from an extracted source directory. JUCE sources are included at commit 454fe891acc8204f99f4ef1e3a28c84b1a4da145. System build dependencies include CMake, Ninja, a C++20 compiler, pkg-config and the JUCE Linux X11, ALSA, Freetype and Fontconfig development packages.

From the source directory, configure using `cmake -S VocalisPlaylist -B build/Playlist -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="$PWD/JUCE"`. Then run `cmake --build build/Playlist --target VocalisPlaylist_CLAP`. For other projects substitute the corresponding project name and target. Rider uses `VocalisRiderLive_CLAP`. For Voice, configure with `-DVOCALIS_BUILD_TESTS=OFF` to build without the historical GUI-test executable.

This source package contains the application and dependency build source. Historical regression executables, private recordings, screenshots, generated binaries and unrelated checkpoints are kept outside the public-ready source archive.

Project terms are AGPL-3.0-or-later. The JUCE modules are used under AGPLv3 and carry their retained per-file notices and third-party SPDX inventory. The CLAP stack's original MIT notices and the fonts' original licences are included.
