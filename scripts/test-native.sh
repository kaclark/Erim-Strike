#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
source scripts/c-sources.sh
mkdir -p .build
for test in engine zombies rules; do
  "${CC:-cc}" -std=c11 -pedantic-errors -Wall -Wextra -Werror -O2 -Ivendor/lua -DLUA_USE_JUMPTABLE=0 \
    "tests/$test.c" "${engine_sources[@]}" $(pkg-config --cflags --libs sdl2) -lm -o ".build/$test-tests"
  if [[ "$test" == rules ]]; then
    python3 scripts/test-rules.py
  else
    ".build/$test-tests"
  fi
done
