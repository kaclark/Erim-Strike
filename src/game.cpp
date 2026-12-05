#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API EMSCRIPTEN_KEEPALIVE
EM_JS(void, publish,
      (int hp, int ammo, int kills, int deaths, int secs, int reload, int hit,
       int active, int fps, int mode, int round, int left, int score,
       int reserve, int prep, int ended, int instant, int twice, int notice,
       int shop, int damage),
      {
        if (window.gameState)
          window.gameState({
            hp,
            ammo,
            kills,
            deaths,
            secs,
            reload,
            hit,
            active,
            fps,
            mode,
            round,
            left,
            points : score,
            reserve,
            prep,
            ended,
            instant,
            twice,
            notice,
            shop,
            damage
          });
      });
#else
#define API
void publish(int, ...) {}
#endif
constexpr int W = 800, H = 450;
constexpr float PI = 3.14159265f;
struct V {
  float x, y, z;
  V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
  V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
  V operator*(float a) const { return {x * a, y * a, z * a}; }
};
struct Color {
  int r, g, b;
};
struct Box {
  V lo, hi;
  Color c;
  bool solid = true;
  bool visible = true;
};
struct Bot {
  V p;
  float angle = 0, cool = 1, respawn = 0;
  int hp = 100;
};
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *texture;
std::array<Uint32, W * H> pixels;
std::array<float, W * H> depth;
std::vector<Box> arena;
std::array<Bot, 5> bots;
V player{0, 1.65f, 17};
float yaw = PI, pitch = .13f, vy = 0, clockTime = 0, remaining = 180,
      reloadTime = 0, fireTime = 0, flash = 0, hitTime = 0, hurt = 0, dead = 0,
      bob = 0, aimBlend = 0;
int health = 100, ammo = 30, kills = 0, deaths = 0, fps = 60;
int gameMode = 0;
bool sessionEnded = false;
bool playing = false, started = false, fire = false, ads = false,
     keys[512] = {};
float touchX = 0, touchY = 0, sensitivity = 1;
Uint64 lastTick = 0;
float audioPhase = 0;
SDL_AudioDeviceID audioDevice = 0;
float audioLeft = 0, audioFreq = 180;
unsigned rng = 781;
float rnd() {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return (rng % 10000) / 10000.f;
}
float clamp(float a, float lo, float hi) {
  return std::max(lo, std::min(hi, a));
}
float length(V a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
Uint32 rgb(Color c, float s = 1) {
  return 0xff000000u | (int(clamp(c.r * s, 0, 255)) << 16) |
         (int(clamp(c.g * s, 0, 255)) << 8) | int(clamp(c.b * s, 0, 255));
}
void audioCallback(void *, Uint8 *stream, int len) {
  float *dst = (float *)stream;
  for (int i = 0; i < len / 4; i++) {
    if (audioLeft > 0) {
      audioPhase += audioFreq / 44100;
      dst[i] = (std::sin(audioPhase * 6.283f) * .6f +
                ((i * 113 % 97) / 97.f - .5f) * .4f) *
               std::min(audioLeft * 14, .14f);
      audioLeft -= 1.f / 44100;
    } else
      dst[i] = 0;
  }
}
void sound(float hz, float duration) {
  if (audioDevice) {
    SDL_LockAudioDevice(audioDevice);
    audioFreq = hz;
    audioLeft = duration;
    SDL_UnlockAudioDevice(audioDevice);
  }
}
void box(float x, float y, float z, float w, float h, float d, Color c,
         bool solid = true) {
  arena.push_back(
      {{x - w / 2, y, z - d / 2}, {x + w / 2, y + h, z + d / 2}, c, solid});
}
#include "rust_map.h"

bool onRamp(const Ramp &r, V p) {
  return p.x >= r.x0 - .15f && p.x <= r.x1 + .15f &&
         p.z >= std::min(r.z0, r.z1) - .02f &&
         p.z <= std::max(r.z0, r.z1) + .02f;
}
float rampHeight(const Ramp &r, V p) {
  return r.y0 + (r.y1 - r.y0) * clamp((p.z - r.z0) / (r.z1 - r.z0), 0, 1);
}
float supportBelow(V p, float allowance = .16f) {
  float floor = 0, feet = p.y - 1.65f;
  for (const auto &b : arena)
    if (b.solid && p.x > b.lo.x - .22f && p.x < b.hi.x + .22f &&
        p.z > b.lo.z - .22f && p.z < b.hi.z + .22f &&
        b.hi.y <= feet + allowance)
      floor = std::max(floor, b.hi.y);
  for (const auto &r : ramps)
    if (onRamp(r, p) && rampHeight(r, p) <= feet + allowance)
      floor = std::max(floor, rampHeight(r, p));
  return floor + 1.65f;
}
bool collide(V p) {
  if (std::abs(p.x) > 19.2f || std::abs(p.z) > 19.2f)
    return true;
  for (auto &b : arena)
    if (b.solid && b.hi.y > p.y - 1.55f && b.lo.y < p.y + .15f &&
        p.x > b.lo.x - .3f && p.x < b.hi.x + .3f && p.z > b.lo.z - .3f &&
        p.z < b.hi.z + .3f)
      return true;
  for (const auto &r : ramps)
    if (onRamp(r, p)) {
      float top = rampHeight(r, p);
      if (p.y - 1.65f < top - .07f && p.y + .15f > top - .17f)
        return true;
    }
  return false;
}
void move(V &p, float dx, float dz) {
  auto attempt = [&](float x, float z) {
    V n = p + V{x, 0, z};
    for (const auto &r : ramps)
      if (onRamp(r, n)) {
        float top = rampHeight(r, n), feet = p.y - 1.65f;
        bool connected =
            onRamp(r, p) && std::abs(feet - rampHeight(r, p)) < .25f;
        if ((connected || std::abs(feet - top) < .22f) && top > feet)
          n.y = top + 1.65f;
      }
    for (const auto &b : arena)
      if (b.solid && b.lo.y <= n.y - 1.62f && b.hi.y > n.y - 1.65f &&
          b.hi.y <= n.y - 1.43f && n.x > b.lo.x - .301f &&
          n.x < b.hi.x + .301f && n.z > b.lo.z - .301f && n.z < b.hi.z + .301f)
        n.y = b.hi.y + 1.65f;
    if (!collide(n))
      p = n;
  };
  attempt(dx, 0);
  attempt(0, dz);
}
float intersect(V o, V d, const Box &b) {
  float tmin = 0, tmax = 1000;
  float oo[] = {o.x, o.y, o.z}, dd[] = {d.x, d.y, d.z},
        lo[] = {b.lo.x, b.lo.y, b.lo.z}, hi[] = {b.hi.x, b.hi.y, b.hi.z};
  for (int i = 0; i < 3; i++) {
    if (std::abs(dd[i]) < .00001f) {
      if (oo[i] < lo[i] || oo[i] > hi[i])
        return 1000;
      continue;
    }
    float a = (lo[i] - oo[i]) / dd[i], c = (hi[i] - oo[i]) / dd[i];
    if (a > c)
      std::swap(a, c);
    tmin = std::max(tmin, a);
    tmax = std::min(tmax, c);
    if (tmax < tmin)
      return 1000;
  }
  return tmin;
}
float wallDistance(V o, V d) {
  float t = 1000;
  for (auto &b : arena)
    if (b.solid)
      t = std::min(t, intersect(o, d, b));
  for (const auto &r : ramps) {
    float slope = (r.y1 - r.y0) / (r.z1 - r.z0), den = d.y - slope * d.z;
    if (std::abs(den) > .00001f) {
      float hit = (r.y0 + slope * (o.z - r.z0) - o.y) / den;
      if (hit > 0 && onRamp(r, o + d * hit))
        t = std::min(t, hit);
    }
  }
  return t;
}
void spawn(Bot &b, int id) {
  V spots[] = {{-5, 1.65f, -9}, {5, 1.65f, -10},   {-5, 1.65f, 6},
               {6, 1.65f, 15},  {0, 10.65f, 1.5f}, {-14, 1.65f, 8},
               {15, 1.65f, -3}};
  b.p = spots[id % 7];
  b.hp = 100;
  b.respawn = 0;
  b.cool = 1 + rnd() * 2;
}
#include "zombies.h"

void reset() {
  player = {0, 1.65f, 17};
  yaw = PI;
  pitch = .13f;
  health = 100;
  ammo = 30;
  kills = deaths = 0;
  remaining = 180;
  dead = reloadTime = fireTime = 0;
  vy = 0;
  for (int i = 0; i < 5; i++)
    spawn(bots[i], i);
  ads = false;
  aimBlend = 0;
  fire = false;
  sessionEnded = false;
  std::fill(std::begin(keys), std::end(keys), false);
  touchX = touchY = 0;
  resetZombies();
  playing = started = true;
}
void reload() {
  if (ammo < 30 && reloadTime <= 0 && health > 0 &&
      (gameMode == 0 || reserveAmmo > 0)) {
    reloadTime = 1.5f;
    sound(450, .08f);
  }
}
void shoot() {
  if (fireTime > 0 || reloadTime > 0 || dead > 0)
    return;
  if (ammo == 0) {
    reload();
    return;
  }
  ammo--;
  fireTime = .115f;
  flash = .07f;
  sound(120 + rnd() * 70, .075f);
  V d = {std::sin(yaw) * std::cos(pitch), std::sin(pitch),
         std::cos(yaw) * std::cos(pitch)};
  float nearest = wallDistance(player, d);
  int target = -1;
  if (gameMode == 1) {
    int target = -1;
    for (size_t i = 0; i < zombies.size(); i++) {
      auto &z = zombies[i];
      if (z.hp <= 0)
        continue;
      Box body{{z.p.x - .34f, z.p.y - 1.65f, z.p.z - .34f},
               {z.p.x + .34f, z.p.y + .25f, z.p.z + .34f},
               {0, 0, 0}};
      float t = intersect(player, d, body);
      if (t < nearest) {
        nearest = t;
        target = int(i);
      }
    }
    if (target >= 0) {
      bool head = player.y + d.y * nearest > zombies[target].p.y - .22f;
      hurtZombie(target, instaKill > 0 ? 100000 : (head ? 100 : 34), head);
    }
    return;
  }
  for (int i = 0; i < 5; i++) {
    auto &b = bots[i];
    if (b.hp <= 0)
      continue;
    Box body{{b.p.x - .34f, b.p.y - 1.65f, b.p.z - .34f},
             {b.p.x + .34f, b.p.y + .3f, b.p.z + .34f},
             {0, 0, 0}};
    float t = intersect(player, d, body);
    if (t < nearest) {
      nearest = t;
      target = i;
    }
  }
  if (target >= 0) {
    Bot &b = bots[target];
    bool head = player.y + d.y * nearest > b.p.y - .2f;
    b.hp -= head ? 70 : 34;
    hitTime = .18f;
    if (b.hp <= 0) {
      kills++;
      b.respawn = 2.5f;
      sound(720, .12f);
    }
  }
}
V camera(V v) {
  v = v - player;
  float sy = std::sin(yaw), cy = std::cos(yaw), sp = std::sin(pitch),
        cp = std::cos(pitch);
  float z = v.x * sy + v.z * cy;
  return {v.x * cy - v.z * sy, v.y * cp - z * sp, v.y * sp + z * cp};
}
struct P {
  float x, y, z;
};
float focal = 440;
float edge(P a, P b, float x, float y) {
  return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x);
}
void triangle(V aa, V bb, V cc, Uint32 c) {
  P a{W / 2 + aa.x / aa.z * focal, H / 2 - aa.y / aa.z * focal, 1 / aa.z},
      b{W / 2 + bb.x / bb.z * focal, H / 2 - bb.y / bb.z * focal, 1 / bb.z},
      d{W / 2 + cc.x / cc.z * focal, H / 2 - cc.y / cc.z * focal, 1 / cc.z};
  float area = edge(a, b, d.x, d.y);
  if (std::abs(area) < .01f)
    return;
  int x0 = std::max(0, (int)std::floor(std::min({a.x, b.x, d.x}))),
      x1 = std::min(W - 1, (int)std::ceil(std::max({a.x, b.x, d.x})));
  int y0 = std::max(0, (int)std::floor(std::min({a.y, b.y, d.y}))),
      y1 = std::min(H - 1, (int)std::ceil(std::max({a.y, b.y, d.y})));
  for (int y = y0; y <= y1; y++)
    for (int x = x0; x <= x1; x++) {
      float u = edge(b, d, x + .5f, y + .5f) / area,
            v = edge(d, a, x + .5f, y + .5f) / area, w = 1 - u - v;
      if (u >= 0 && v >= 0 && w >= 0) {
        float z = u * a.z + v * b.z + w * d.z;
        int idx = y * W + x;
        if (z > depth[idx]) {
          depth[idx] = z;
          pixels[idx] = c;
        }
      }
    }
}
void face(V a, V b, V c, V d, Uint32 color, bool local = false) {
  std::vector<V> in = {a, b, c, d}, out;
  for (auto &v : in)
    if (!local)
      v = camera(v);
  for (int i = 0; i < 4; i++) {
    V v = in[i], n = in[(i + 1) % 4];
    bool vi = v.z >= .08f, ni = n.z >= .08f;
    if (vi)
      out.push_back(v);
    if (vi != ni) {
      float t = (.08f - v.z) / (n.z - v.z);
      out.push_back(v + (n - v) * t);
    }
  }
  for (size_t i = 1; i + 1 < out.size(); i++)
    triangle(out[0], out[i], out[i + 1], color);
}
Color haze(Color c, V point) {
  float dist = std::hypot(point.x - player.x, point.z - player.z);
  float fog = clamp((dist - 12) / 68, 0, .82f);
  return {int(c.r * (1 - fog) + 205 * fog), int(c.g * (1 - fog) + 184 * fog),
          int(c.b * (1 - fog) + 142 * fog)};
}
void drawSky() {
  float horizon = H / 2 + std::tan(pitch) * focal;
  for (int y = 0; y < H; y++) {
    float t = clamp(y / std::max(horizon, 1.f), 0, 1);
    Color sky{int(144 + 76 * t), int(155 + 44 * t), int(155 + 4 * t)};
    std::fill(pixels.begin() + y * W, pixels.begin() + (y + 1) * W, rgb(sky));
  }
  float angle = -2.65f - yaw;
  while (angle > PI)
    angle -= 2 * PI;
  while (angle < -PI)
    angle += 2 * PI;
  if (std::abs(angle) < 1.2f) {
    int sx = W / 2 + std::tan(angle) * focal,
        sy = int(horizon - std::tan(.45f) * focal);
    for (int y = std::max(0, sy - 55); y < std::min(H, sy + 55); y++)
      for (int x = std::max(0, sx - 55); x < std::min(W, sx + 55); x++) {
        float d = std::hypot(float(x - sx), float(y - sy));
        if (d > 55)
          continue;
        float a = d < 12 ? .8f : (1 - d / 55) * .20f;
        Uint32 old = pixels[y * W + x];
        Color c{int(((old >> 16) & 255) * (1 - a) + 255 * a),
                int(((old >> 8) & 255) * (1 - a) + 236 * a),
                int((old & 255) * (1 - a) + 184 * a)};
        pixels[y * W + x] = rgb(c);
      }
  }
}
void drawBox(Box b, bool local = false) {
  if (!b.visible)
    return;
  if (!local)
    b.c = haze(b.c, (b.lo + b.hi) * .5f);
  float x = b.lo.x, X = b.hi.x, y = b.lo.y, Y = b.hi.y, z = b.lo.z, Z = b.hi.z;
  face({x, Y, z}, {X, Y, z}, {X, Y, Z}, {x, Y, Z}, rgb(b.c, 1.15f), local);
  face({x, y, z}, {X, y, z}, {X, Y, z}, {x, Y, z}, rgb(b.c, .78f), local);
  face({x, y, Z}, {X, y, Z}, {X, Y, Z}, {x, Y, Z}, rgb(b.c, .96f), local);
  face({x, y, z}, {x, y, Z}, {x, Y, Z}, {x, Y, z}, rgb(b.c, .68f), local);
  face({X, y, z}, {X, y, Z}, {X, Y, Z}, {X, Y, z}, rgb(b.c, 1.02f), local);
}
void cuboid(V p, float w, float h, float d, Color c, bool local = false) {
  drawBox(
      {{p.x - w / 2, p.y, p.z - d / 2}, {p.x + w / 2, p.y + h, p.z + d / 2}, c},
      local);
}
#include "ak47.h"
#include "zombie_render.h"

void render() {
  focal = 440 + 140 * aimBlend;
  drawSky();
  depth.fill(0);
  for (auto &b : arena)
    drawBox(b);
  for (const auto &q : scenery) {
    Color c = haze(q.color, (q.a + q.b + q.c + q.d) * .25f);
    face(q.a, q.b, q.c, q.d, rgb(c));
  }
  if (gameMode == 0)
    for (auto &b : bots)
      if (b.hp > 0) {
        V p = b.p;
        float floor = p.y - 1.65f;
        float step = std::sin(clockTime * 7 + b.angle) * .13f;
        cuboid({p.x - .17f, .05f + floor, p.z + step}, .23f, .7f, .3f,
               {44, 59, 63});
        cuboid({p.x + .17f, .05f + floor, p.z - step}, .23f, .7f, .3f,
               {44, 59, 63});
        cuboid({p.x, .72f + floor, p.z}, .7f, .74f, .4f, {225, 104, 55});
        cuboid({p.x, 1.46f + floor, p.z}, .48f, .45f, .45f, {231, 187, 139});
        cuboid({p.x, 1.73f + floor, p.z}, .53f, .22f, .5f, {65, 73, 65});
        cuboid({p.x, 1.54f + floor, p.z - .24f}, .4f, .12f, .05f, {26, 39, 41});
        cuboid({p.x - .47f, .85f + floor, p.z}, .23f, .55f, .3f, {184, 79, 44});
        cuboid({p.x + .47f, .85f + floor, p.z}, .23f, .55f, .3f, {184, 79, 44});
        cuboid({p.x, 1 + floor, p.z - .4f}, .18f, .18f, .8f, {38, 48, 52});
      }
  if (gameMode == 1) {
    for (size_t i = 0; i < zombies.size(); i++)
      if (zombies[i].hp > 0)
        drawZombie(zombies[i], int(i));
    drawZombieItems();
  }
  // Draw the full AK view model in camera space, above the world depth buffer.
  depth.fill(0);
  float sway = playing ? std::sin(bob) * .006f * (1 - aimBlend) : 0;
  float reloadPose = reloadTime > 0 ? std::sin(reloadTime / 1.5f * PI) : 0;
  float recoil = flash / .07f;
  drawAK47(aimBlend, sway, reloadPose, recoil, flash > 0);
  SDL_UpdateTexture(texture, nullptr, pixels.data(), W * 4);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, nullptr, nullptr);
  SDL_RenderPresent(renderer);
}
void update(float dt) {
  clockTime += dt;
  aimBlend += ((ads ? 1.f : 0.f) - aimBlend) * std::min(1.f, dt * 15.f);
  flash = std::max(0.f, flash - dt);
  hitTime = std::max(0.f, hitTime - dt);
  hurt = std::max(0.f, hurt - dt);
  if (!playing)
    return;
  if (gameMode == 0)
    remaining = std::max(0.f, remaining - dt);
  if (gameMode == 0 && remaining <= 0) {
    playing = false;
    sessionEnded = true;
    fire = false;
    SDL_SetRelativeMouseMode(SDL_FALSE);
    return;
  }
  fireTime -= dt;
  if (reloadTime > 0) {
    reloadTime -= dt;
    if (reloadTime <= 0) {
      int amount = gameMode == 1 ? std::min(30 - ammo, reserveAmmo) : 30 - ammo;
      ammo += amount;
      if (gameMode == 1)
        reserveAmmo -= amount;
    }
  }
  if (dead > 0) {
    dead -= dt;
    if (dead <= 0) {
      player = {0, 1.65f, 17};
      health = 100;
      ammo = 30;
      vy = 0;
      reloadTime = 0;
    }
    return;
  }
  float forward = (keys[SDL_SCANCODE_W] ? 1.f : 0) -
                  (keys[SDL_SCANCODE_S] ? 1.f : 0) - touchY,
        strafe = (keys[SDL_SCANCODE_D] ? 1.f : 0) -
                 (keys[SDL_SCANCODE_A] ? 1.f : 0) + touchX;
  if (keys[SDL_SCANCODE_LEFT])
    yaw -= dt * 1.8f;
  if (keys[SDL_SCANCODE_RIGHT])
    yaw += dt * 1.8f;
  if (keys[SDL_SCANCODE_UP])
    pitch = clamp(pitch + dt, -1.2f, 1.2f);
  if (keys[SDL_SCANCODE_DOWN])
    pitch = clamp(pitch - dt, -1.2f, 1.2f);
  float mag = std::sqrt(forward * forward + strafe * strafe);
  if (mag > 1) {
    forward /= mag;
    strafe /= mag;
  }
  float speed = keys[SDL_SCANCODE_LSHIFT] ? 7.2f : 4.8f;
  if (ads)
    speed *= .65f;
  bool climbing = false;
  for (const auto &l : ladders) {
    float feet = player.y - 1.65f;
    if (std::hypot(player.x - l.base.x, player.z - l.base.z) < .72f &&
        feet >= l.base.y - .1f && feet <= l.top + .1f &&
        ((forward > .1f && feet < l.top - .02f) ||
         (forward < -.1f && feet > l.base.y + .02f))) {
      player.x = l.base.x;
      player.z = l.base.z;
      player.y = clamp(player.y + forward * 3.4f * dt, l.base.y + 1.65f,
                       l.top + 1.65f);
      if (player.y >= l.top + 1.64f && forward > 0)
        player = l.landing + V{0, 1.65f, 0};
      vy = 0;
      climbing = true;
      break;
    }
  }
  if (!climbing && mag > .1f) {
    move(player,
         (std::sin(yaw) * forward + std::cos(yaw) * strafe) * speed * dt,
         (std::cos(yaw) * forward - std::sin(yaw) * strafe) * speed * dt);
    bob += dt * speed * 2;
  }
  if (!climbing) {
    float support = supportBelow(player);
    if (keys[SDL_SCANCODE_SPACE] && player.y <= support + .01f)
      vy = 5;
    float previousY = player.y;
    vy -= 14 * dt;
    float nextY = player.y + vy * dt;
    if (vy > 0)
      for (const auto &b : arena)
        if (b.solid && player.x > b.lo.x - .28f && player.x < b.hi.x + .28f &&
            player.z > b.lo.z - .28f && player.z < b.hi.z + .28f &&
            previousY + .15f <= b.lo.y && nextY + .15f > b.lo.y) {
          nextY = b.lo.y - .15f;
          vy = 0;
        }
    player.y = nextY;
    if (vy <= 0 && previousY >= support - .02f && player.y <= support) {
      player.y = support;
      vy = 0;
    }
    if (player.y < 1.65f) {
      player.y = 1.65f;
      vy = 0;
    }
  }
  if (fire)
    shoot();
  if (gameMode == 1) {
    updateZombies(dt);
    return;
  }
  for (int i = 0; i < 5; i++) {
    Bot &b = bots[i];
    if (b.hp <= 0) {
      b.respawn -= dt;
      if (b.respawn <= 0)
        spawn(b, i + (int(clockTime) % 7));
      continue;
    }
    V delta = player - b.p;
    float dist = length(delta);
    V dir = delta * (1 / std::max(dist, .01f));
    bool visible = wallDistance(b.p, dir) > dist - .3f;
    b.angle += dt * (.3f + i * .08f);
    float angle = visible ? std::atan2(delta.x, delta.z) : b.angle;
    float speedBot = visible && dist < 5 ? -.6f : 1.5f;
    V old = b.p;
    move(b.p, std::sin(angle) * dt * speedBot, std::cos(angle) * dt * speedBot);
    if (length(b.p - old) < dt * .1f) {
      b.angle += dt * 4;
      move(b.p, std::cos(b.angle) * dt * 1.5f, std::sin(b.angle) * dt * 1.5f);
    }
    float ground = supportBelow(b.p);
    if (b.p.y > ground)
      b.p.y = std::max(ground, b.p.y - dt * 4);
    b.cool -= dt;
    if (visible && dist < 19 && b.cool <= 0) {
      b.cool = .7f + rnd() * .9f;
      if (rnd() > .42f) {
        health -= 8;
        hurt = .18f;
        if (health <= 0) {
          health = 0;
          dead = 2;
          deaths++;
          fire = false;
          sound(70, .3f);
          break;
        }
      }
    }
  }
}
extern "C" {
API void game_start() {
  if (!started || sessionEnded || (gameMode == 0 && remaining <= 0))
    reset();
  else
    playing = true;
}
API void game_pause() {
  playing = false;
  fire = false;
  ads = false;
  std::fill(std::begin(keys), std::end(keys), false);
  touchX = touchY = 0;
}
API void game_restart() { reset(); }
API void game_mode(int mode) {
  if (gameMode != (mode ? 1 : 0)) {
    gameMode = mode ? 1 : 0;
    started = playing = false;
    fire = ads = false;
    sessionEnded = false;
  }
}
API void game_buy_ammo() { buyAmmo(); }
API void game_look(float dx, float dy) {
  if (playing) {
    yaw += dx * .0022f * sensitivity;
    pitch = clamp(pitch - dy * .0022f * sensitivity, -1.2f, 1.2f);
  }
}
API void game_move(float x, float y) {
  touchX = x;
  touchY = y;
}
API void game_action(int action, int down) {
  if (action == 0)
    fire = down;
  if (action == 1 && down)
    reload();
  if (action == 2)
    keys[SDL_SCANCODE_SPACE] = down;
  if (action == 3)
    ads = down;
}
API void game_sensitivity(float value) { sensitivity = clamp(value, .2f, 3); }
API int game_stat(int n) {
  switch (n) {
  case 0:
    return health;
  case 1:
    return ammo;
  case 2:
    return kills;
  case 3:
    return deaths;
  case 4:
    return (int)remaining;
  case 5:
    return playing;
  case 6:
    return gameMode;
  case 7:
    return wave;
  case 8:
    return points;
  case 9:
    return zombiesLeft();
  case 10:
    return reserveAmmo;
  case 11:
    return sessionEnded;
  case 12:
    return int(std::ceil(waveBreak));
  default:
    return 0;
  }
}
}
void frame() {
  Uint64 now = SDL_GetPerformanceCounter();
  float dt =
      std::min(.04f, float(now - lastTick) / SDL_GetPerformanceFrequency());
  lastTick = now;
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT)
      std::exit(0);
    if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
      bool down = e.type == SDL_KEYDOWN;
      if (e.key.keysym.scancode < 512)
        keys[e.key.keysym.scancode] = down;
      if (down && e.key.keysym.sym == SDLK_r)
        reload();
      if (down && e.key.keysym.sym == SDLK_e)
        buyAmmo();
      if (down && e.key.keysym.sym == SDLK_ESCAPE)
        game_pause();
#ifndef __EMSCRIPTEN__
      if (down && e.key.keysym.sym == SDLK_RETURN) {
        game_start();
        SDL_SetRelativeMouseMode(SDL_TRUE);
      }
#endif
    }
#ifndef __EMSCRIPTEN__
    if (e.type == SDL_MOUSEMOTION && SDL_GetRelativeMouseMode())
      game_look(e.motion.xrel, e.motion.yrel);
#endif
    if (e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) {
      if (e.button.button == SDL_BUTTON_LEFT)
        fire = e.type == SDL_MOUSEBUTTONDOWN;
      if (e.button.button == SDL_BUTTON_RIGHT)
        ads = e.type == SDL_MOUSEBUTTONDOWN;
    }
  }
  update(dt);
  render();
  static float report = 0;
  report += dt;
  if (report > .08f) {
    fps = int(1 / std::max(.001f, dt));
    publish(health, ammo, kills, deaths, (int)std::ceil(remaining),
            reloadTime > 0, hitTime > 0, playing, fps, gameMode, wave,
            zombiesLeft(), points, reserveAmmo, int(std::ceil(waveBreak)),
            sessionEnded, int(std::ceil(instaKill)),
            int(std::ceil(doublePoints)), bonusTime > 0 ? lastBonus : 0,
            nearAmmo(), hurt > 0);
    report = 0;
  }
}
int main(int argc, char **argv) {
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER);
  window =
      SDL_CreateWindow("ERIM STRIKE", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_RESIZABLE);
  renderer = SDL_CreateRenderer(
      window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!renderer)
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
                              SDL_TEXTUREACCESS_STREAMING, W, H);
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
  SDL_AudioSpec spec{}, obtained{};
  spec.freq = 44100;
  spec.format = AUDIO_F32;
  spec.channels = 1;
  spec.samples = 1024;
  spec.callback = audioCallback;
  audioDevice = SDL_OpenAudioDevice(nullptr, 0, &spec, &obtained, 0);
  if (audioDevice)
    SDL_PauseAudioDevice(audioDevice, 0);
  makeArena();
  for (int i = 0; i < 5; i++)
    spawn(bots[i], i);
  lastTick = SDL_GetPerformanceCounter();
  if (argc > 1) {
    reset();
    for (int i = 0; i < 90; i++)
      update(1.f / 60);
    render();
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(
        pixels.data(), W, H, 32, W * 4, SDL_PIXELFORMAT_ARGB8888);
    SDL_SaveBMP(surface, "/tmp/erim-preview.bmp");
    SDL_FreeSurface(surface);
    printf("Smoke test: %zu arena boxes, health=%d, time=%.2f, SDL=%s\n",
           arena.size(), health, remaining, SDL_GetError());
    SDL_Quit();
    return 0;
  }
#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(frame, 0, 1);
#else
  while (true)
    frame();
#endif
}
