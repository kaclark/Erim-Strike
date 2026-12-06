# syntax=docker/dockerfile:1
ARG EMSCRIPTEN_VERSION=7.0.1
FROM emscripten/emsdk:${EMSCRIPTEN_VERSION} AS build

WORKDIR /src
COPY scripts/build.sh scripts/c-sources.sh ./scripts/
COPY src/ ./src/
COPY vendor/lua/ ./vendor/lua/
COPY gameplay/ ./gameplay/
COPY web/ ./web/
RUN bash scripts/build.sh

FROM python:3.13-alpine AS game
WORKDIR /app
COPY --from=build /src/dist/ ./dist/
USER 65534:65534
EXPOSE 8080
HEALTHCHECK --interval=5s --timeout=3s --start-period=5s --retries=3 \
  CMD ["python", "-c", "import urllib.request; urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8080/engine.wasm', method='HEAD'), timeout=2).close()"]
CMD ["python", "-m", "http.server", "8080", "--bind", "0.0.0.0", "--directory", "/app/dist"]
