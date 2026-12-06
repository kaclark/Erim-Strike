#include "rules.h"
#include <lauxlib.h>
#include <lualib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

GameRules rules;
static lua_State *script;
static int module;

static void scriptError(const char *context) {
  fprintf(stderr, "Lua %s: %s\n", context, lua_tostring(script, -1));
  rulesShutdown();
  exit(EXIT_FAILURE);
}
static void invalidField(const char *key) {
  fprintf(stderr, "Lua rules: invalid numeric field '%s'\n", key);
  rulesShutdown();
  exit(EXIT_FAILURE);
}
static double field(const char *key, double minimum, double maximum,
                    bool integer) {
  lua_getfield(script, -1, key);
  int numeric;
  double n = lua_tonumberx(script, -1, &numeric);
  lua_pop(script, 1);
  if (!numeric || !isfinite(n) || n < minimum || n > maximum ||
      (integer && floor(n) != n))
    invalidField(key);
  return n;
}
static int intField(const char *key, int minimum, int maximum) {
  return (int)field(key, minimum, maximum, true);
}
static float floatField(const char *key, float minimum, float maximum) {
  return (float)field(key, minimum, maximum, false);
}
static void function(const char *name) {
  lua_rawgeti(script, LUA_REGISTRYINDEX, module);
  lua_getfield(script, -1, name);
  lua_remove(script, -2);
  if (!lua_isfunction(script, -1)) {
    fprintf(stderr, "Lua rules: missing function '%s'\n", name);
    rulesShutdown();
    exit(EXIT_FAILURE);
  }
}
static void call(int arguments, const char *name, int resultType) {
  if (lua_pcall(script, arguments, 1, 0) != LUA_OK)
    scriptError(name);
  if (lua_type(script, -1) != resultType) {
    fprintf(stderr, "Lua rules: unexpected result from '%s'\n", name);
    rulesShutdown();
    exit(EXIT_FAILURE);
  }
}
void rulesInit(void) {
  if (script)
    return;
  script = luaL_newstate();
  if (!script) {
    fputs("Cannot allocate Lua state\n", stderr);
    exit(EXIT_FAILURE);
  }
  // The gameplay module needs the base and math libraries only.
  luaL_requiref(script, "_G", luaopen_base, 1);
  lua_pop(script, 1);
  luaL_requiref(script, LUA_MATHLIBNAME, luaopen_math, 1);
  lua_pop(script, 1);
  if (luaL_loadfile(script, "gameplay/rules.lua") != LUA_OK ||
      lua_pcall(script, 0, 1, 0) != LUA_OK)
    scriptError("loading gameplay/rules.lua");
  if (!lua_istable(script, -1)) {
    fputs("gameplay/rules.lua must return a table\n", stderr);
    rulesShutdown();
    exit(EXIT_FAILURE);
  }
#define LOAD_INT(name, low, high) rules.name = intField(#name, low, high)
#define LOAD_FLOAT(name, low, high) rules.name = floatField(#name, low, high)
  LOAD_INT(max_health, 1, 10000);
  LOAD_INT(magazine, 1, 1000);
  LOAD_INT(initial_points, 0, 1000000);
  LOAD_INT(initial_reserve, 0, 100000);
  LOAD_INT(max_reserve, 1, 100000);
  LOAD_INT(ammo_price, 0, 1000000);
  LOAD_INT(active_limit, 1, 200);
  LOAD_INT(max_drops, 0, 100);
  LOAD_INT(melee_damage, 1, 10000);
  LOAD_FLOAT(match_seconds, 1, 86400);
  LOAD_FLOAT(reload_seconds, .01f, 60);
  LOAD_FLOAT(shot_seconds, .01f, 60);
  LOAD_FLOAT(prep_seconds, 0, 600);
  LOAD_FLOAT(between_seconds, 0, 600);
  LOAD_FLOAT(drop_chance, 0, 1);
  LOAD_FLOAT(drop_lifetime, .01f, 600);
  LOAD_FLOAT(instant_seconds, .01f, 600);
  LOAD_FLOAT(double_seconds, .01f, 600);
  LOAD_FLOAT(notice_seconds, .01f, 60);
  LOAD_FLOAT(melee_seconds, .01f, 60);
  LOAD_FLOAT(regen_delay, 0, 600);
  LOAD_FLOAT(regen_rate, 0, 10000);
#undef LOAD_INT
#undef LOAD_FLOAT
  module = luaL_ref(script, LUA_REGISTRYINDEX);
  atexit(rulesShutdown);
}
void rulesShutdown(void) {
  if (script) {
    lua_close(script);
    script = NULL;
  }
}
WaveRules rulesWave(int round) {
  function("wave");
  lua_pushinteger(script, round);
  call(1, "wave", LUA_TTABLE);
  WaveRules wave = {intField("count", 1, 10000), intField("health", 1, 1000000),
                    floatField("speed", 0, 100),
                    floatField("spawn_interval", .01f, 60)};
  lua_pop(script, 1);
  return wave;
}
int rulesDamage(int mode, bool headshot, bool instant) {
  function("damage");
  lua_pushinteger(script, mode);
  lua_pushboolean(script, headshot);
  lua_pushboolean(script, instant);
  call(3, "damage", LUA_TNUMBER);
  int valid;
  lua_Integer n = lua_tointegerx(script, -1, &valid);
  if (!valid || n < 0 || n > 1000000)
    invalidField("damage result");
  lua_pop(script, 1);
  return (int)n;
}
int rulesHitPoints(bool headshot, bool killed, bool twice) {
  function("hit_points");
  lua_pushboolean(script, headshot);
  lua_pushboolean(script, killed);
  lua_pushboolean(script, twice);
  call(3, "hit_points", LUA_TNUMBER);
  int valid;
  lua_Integer n = lua_tointegerx(script, -1, &valid);
  if (!valid || n < 0 || n > 1000000)
    invalidField("hit_points result");
  lua_pop(script, 1);
  return (int)n;
}
PickupRules rulesPickup(int kind) {
  function("pickup");
  lua_pushinteger(script, kind);
  call(1, "pickup", LUA_TTABLE);
  PickupRules pickup = {
      intField("ammo", 0, 1000),     intField("reserve", 0, 100000),
      floatField("instant", 0, 600), floatField("double", 0, 600),
      floatField("sound", 0, 20000), floatField("duration", 0, 60)};
  lua_pop(script, 1);
  return pickup;
}
bool rulesCanBuyAmmo(int points, int reserve, bool nearby, bool playing) {
  function("can_buy_ammo");
  lua_pushinteger(script, points);
  lua_pushinteger(script, reserve);
  lua_pushboolean(script, nearby);
  lua_pushboolean(script, playing);
  call(4, "can_buy_ammo", LUA_TBOOLEAN);
  bool allowed = lua_toboolean(script, -1);
  lua_pop(script, 1);
  return allowed;
}
