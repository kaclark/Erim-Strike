# Erim Strike

Local hosting only. Do not publish or upload this project to ChatGPT Sites.

A browser-playable block arena shooter. The C++ game runs entirely in WebAssembly: software 3D rendering, collision, movement, jumping, bot AI, hitscan combat, reloads, sound synthesis, respawns, and round timing. SDL2 supplies the window, input, texture presentation, and audio. JavaScript supplies menus, HUD presentation, pointer lock, touch input, and PWA installation.

## Build and play

```sh
# macOS
brew install emscripten
npm install
npm run build
npm start
```

Open **http://localhost:8080**. The build downloads Emscripten's official SDL2 port the first time. Other platforms can install the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html), activate it, then run the same npm commands. Python 3 is used for the development server.

`dist/` contains the complete static game, including `engine.js` and `engine.wasm`. Serve it with HTTPS (or localhost) so the service worker can install. No backend, CDN, cross-origin isolation, or runtime dependency downloads are required. Fonts and icons are bundled. After the first successful load and service-worker activation, the complete game works offline. Supported browsers expose an Install button; Safari users can use Add to Home Screen.

## Map

The current arena is a block-style Rust-inspired desert oil yard with a central twin-stack tower, two accessible decks, walkable chutes, W/S ladder climbing, elevated pipes, an open container tunnel, an oil-pump platform, and tanker cover. Geometry, lighting, haze, sand patches, and the tactical preview are generated locally. Reference images are not required at runtime.

Visual/layout references: [official Rust map guide](https://www.callofduty.com/guides/multiplayer-maps/call-of-duty-modern-warfare-iii-play-maps-core-multiplayer-map-guide-rust) and its [tower screenshot](https://imgs.callofduty.com/content/dam/atvi/callofduty/cod-touchui/blog/guides/mwiii/maps/rust/environment/COD-PLAY-MAPS-CORE-RUST-001E.jpg). This is an approximate block-style reconstruction, not an imported Call of Duty map.

## Play

- WASD: move. Mouse: aim. Left mouse: automatic fire.
- Right mouse: aim down sights. Shift: sprint. Space: jump.
- R: reload. Escape: pause. Enter: play/resume.
- Walk into a ladder and hold W to climb; S to descend.
- Arrow keys also aim; drag the canvas if pointer lock is unavailable.
- Touch: left stick moves; drag the right side to aim; use Fire, Jump, and R.

A round lasts three minutes against five local bots. Headshots do more damage. Ammo reserves are unlimited. Death triggers a two-second respawn. Your best elimination count and sensitivity are saved on the device. This is a single-player prototype, without online multiplayer.

## Zombies mode

Select **Zombies** before entering the arena. Survival has no time limit and one life. Clear the horde to advance to a larger, tougher, faster round, with a nine-second preparation break. Zombies use melee attacks and can follow you up the tower's ramps and ladders.

Start with a 30-round AK magazine, 150 reserve rounds, and 500 points. Hits award 10 points; eliminations award 60, or 100 for a headshot, in addition to hit points. At the green ammo cache near spawn, press **E** (or tap the on-screen prompt) to refill for 500 points. Green drops grant Max Ammo, 20 seconds of Insta-Kill, or 25 seconds of Double Points. Health regenerates after five seconds without damage. Your highest round is saved separately from Free for All's best elimination score.

## Validation

```sh
npm run check
npm test                 # browser integration; builds dist first
```

Browser tests use Playwright Chromium. If needed, install it with `npx playwright install chromium`.

Optional native SDL2 tests on macOS:

```sh
brew install sdl2 pkg-config
bash scripts/test-native.sh
```

For the native game, compile `src/game.cpp` with C++17 and `pkg-config --cflags --libs sdl2`. Press Enter to start.

## Layout

- `src/game.cpp`: engine and SDL2 entry point.
- `src/rust_map.h`: procedural oil-yard geometry and traversal routes.
- `src/ak47.h`: AK-47 view model.
- `src/zombies.h`: survival rounds, horde navigation, points, ammo, and pickups.
- `src/zombie_render.h`: undead characters and interactive props.
- `web/`: browser shell, manifest, service worker, local fonts, icons.
- `scripts/build.sh`: optimized Emscripten build.
- `tests/`: engine mechanics and browser integration tests.
- `dist/`: deployable static output.

Each build gives the service-worker cache a content-derived version so updates replace older cached assets. The build requires Emscripten; it does not substitute a JavaScript engine.
