#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
if ! command -v emcc >/dev/null; then
  echo 'Emscripten is required. On macOS: brew install emscripten' >&2
  exit 1
fi
mkdir -p dist
cp -R web/. dist/
source scripts/c-sources.sh
emcc src/game.c "${engine_sources[@]}" -Ivendor/lua -DLUA_USE_JUMPTABLE=0 -O3 -std=c11 -Wall -Wextra --embed-file gameplay@/gameplay --use-port=sdl2 -sWASM=1 -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web -sASSERTIONS=0 -sEXPORTED_FUNCTIONS='["_main","_game_start","_game_pause","_game_restart","_game_look","_game_move","_game_action","_game_sensitivity","_game_stat","_game_mode","_game_buy_ammo"]' -sEXPORTED_RUNTIME_METHODS='[]' -o dist/engine.js
printf 'Built dist/engine.js and dist/engine.wasm\n'
python3 - <<'PY'
from pathlib import Path
import hashlib
root=Path('dist')
h=hashlib.sha256()
for p in sorted(root.rglob('*')):
    if p.is_file() and p.name!='sw.js':
        h.update(p.relative_to(root).as_posix().encode());h.update(p.read_bytes())
sw=root/'sw.js'
sw.write_text(sw.read_text().replace('erim-strike-v1','erim-strike-'+h.hexdigest()[:12]))
PY
