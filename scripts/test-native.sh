#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .build
c++ -std=c++17 -O2 tests/engine.cpp $(pkg-config --cflags --libs sdl2) -o .build/engine-tests
.build/engine-tests
c++ -std=c++17 -O2 tests/zombies.cpp $(pkg-config --cflags --libs sdl2) -o .build/zombies-tests
.build/zombies-tests
