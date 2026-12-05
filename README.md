# Erim Strike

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

## Play

- WASD: move. Mouse: aim. Left mouse: automatic fire.
- Right mouse: aim down sights. Shift: sprint. Space: jump.
- R: reload. Escape: pause. Enter: play/resume.
- Arrow keys also aim; drag the canvas if pointer lock is unavailable.
- Touch: left stick moves; drag the right side to aim; use Fire, Jump, and R.

A round lasts three minutes against five local bots. Headshots do more damage. Ammo reserves are unlimited. Death triggers a two-second respawn. Your best elimination count and sensitivity are saved on the device. This is a single-player prototype, without online multiplayer.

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
- `web/`: browser shell, manifest, service worker, local fonts, icons.
- `scripts/build.sh`: optimized Emscripten build.
- `tests/`: engine mechanics and browser integration tests.
- `dist/`: deployable static output.

Each build gives the service-worker cache a content-derived version so updates replace older cached assets. The build requires Emscripten; it does not substitute a JavaScript engine.
