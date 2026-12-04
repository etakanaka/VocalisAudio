#!/usr/bin/env bash
set -euo pipefail
root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cmake -S "$root" -B "$root/build-clap" -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH="${JUCE_PATH:-$root/../JUCE}"
cmake --build "$root/build-clap" --parallel "${BUILD_JOBS:-2}"
