# Shared source list. The Lua command-line programs are not part of the engine.
lua_sources=()
for source in vendor/lua/*.c; do
  case "$source" in */lua.c|*/luac.c) continue ;; esac
  lua_sources+=("$source")
done
engine_sources=(src/rules.c "${lua_sources[@]}")
