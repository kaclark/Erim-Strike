# Project instructions

- Host and preview this project locally only.
- Never create, upload, synchronize source to, deploy to, or host this project on ChatGPT Sites.
- Do not publish to any external hosting service unless the user explicitly requests that service.
- Use `docker compose up -d --build --wait` to build and serve the game, with the published port bound to loopback only. The default URL is http://localhost:8080; `.env` can set `ERIM_PORT` to another local port.
- `npm start` is an alternative for serving a host-built `dist/` on port 8080; avoid port conflicts with existing services.
