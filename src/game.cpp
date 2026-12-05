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
       int active, int fps),
      {
        if (window.gameState)
          window.gameState(
              {hp, ammo, kills, deaths, secs, reload, hit, active, fps});
      });
#else
#define API
void publish(int, int, int, int, int, int, int, int, int) {}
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
V player{0, 1.65f, 13};
float yaw = PI, pitch = 0, vy = 0, clockTime = 0, remaining = 180,
      reloadTime = 0, fireTime = 0, flash = 0, hitTime = 0, hurt = 0, dead = 0,
      bob = 0;
int health = 100, ammo = 30, kills = 0, deaths = 0, fps = 60;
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
void makeArena() {
  Color stone{185, 167, 137}, white{219, 210, 185}, brick{165, 94, 69},
      dark{58, 73, 69}, teal{52, 116, 113};
  box(0, -.3f, 0, 40, .3f, 40, {155, 158, 125});
  for (int x = -19; x < 20; x += 2)
    for (int z = -19; z < 20; z += 2)
      box(x, 0, z, 1.96f, .015f, 1.96f,
          ((x + z) % 4 == 0) ? Color{183, 176, 147} : Color{173, 169, 141},
          false);
  box(0, 0, -20, 40, 6, 1, stone);
  box(-20, 0, 0, 1, 6, 40, stone);
  box(20, 0, 0, 1, 6, 40, stone);
  box(0, 0, 20, 40, 6, 1, stone);
  // A sunlit courtyard, with walkable lanes around the central structure.
  box(-11, 0, -9, 8, 4, 9, brick);
  box(-11, 4, -9, 8.5f, .35f, 9.5f, white);
  box(11, 0, -11, 9, 5, 7, white);
  box(11, 5, -11, 9.5f, .3f, 7.5f, stone);
  box(-12, 0, 11, 8, 3.6f, 7, white);
  box(-12, 3.6f, 11, 8.4f, .3f, 7.4f, stone);
  box(13, 0, 10, 6, 4.6f, 8, brick);
  box(13, 4.6f, 10, 6.5f, .3f, 8.5f, white);
  box(0, 0, -4, 5, 2.7f, 5, teal);
  box(0, 2.7f, -4, 5.4f, .25f, 5.4f, white);
  box(-4, 0, 4, 3, 1.1f, 2, stone);
  box(5, 0, 3, 2, 1.3f, 4, teal);
  box(-6, 0, -13, 2, 1.2f, 2, dark);
  box(7, 0, -3, 2, 1.1f, 2, brick);
  box(-2, 0, 10, 2, 1.3f, 2, {141, 108, 68});
  box(-2, 1.3f, 10, 2.1f, .12f, 2.1f, {172, 135, 85});
  box(3, 0, 15, 3, .7f, 1.7f, stone);
  box(0, 0, -15, 4, .8f, 2, stone);
  for (float x : {-11.f, 11.f}) {
    for (int i = 0; i < 3; i++) {
      float z = x < 0 ? -12.f + i * 2.4f : -13.f + i * 2.4f;
      box(x < 0 ? -6.95f : 6.45f, 1.2f, z, .08f, 1.5f, 1.2f, dark, false);
    }
  }
  for (float x : {-17.f, 17.f})
    for (float z : {-16.f, 1.f, 16.f}) {
      box(x, 0, z, .5f, 3.4f, .5f, {112, 92, 62});
      box(x, 2.6f, z, 3, 2.2f, 3, {78, 112, 71});
      box(x + .3f, 4, z - .2f, 2.4f, 1.2f, 2.3f, {104, 135, 79});
    }
  // Lane markings and inset architectural details.
  for (int i = -16; i < 17; i += 3) {
    box(-4, .025f, i, .12f, .01f, 1.2f, {222, 197, 117}, false);
  }
  box(0, 0, -19.42f, 5, 3, .06f, dark, false);
  box(0, 3, -19.4f, 5.4f, .2f, .1f, teal, false);
}
bool collide(V p) {
  if (std::abs(p.x) > 19.2f || std::abs(p.z) > 19.2f)
    return true;
  for (auto &b : arena)
    if (b.solid && b.hi.y > p.y - 1.55f && b.lo.y < p.y + .15f &&
        p.x > b.lo.x - .3f && p.x < b.hi.x + .3f && p.z > b.lo.z - .3f &&
        p.z < b.hi.z + .3f)
      return true;
  return false;
}
void move(V &p, float dx, float dz) {
  V n = p;
  n.x += dx;
  if (!collide(n))
    p.x = n.x;
  n = p;
  n.z += dz;
  if (!collide(n))
    p.z = n.z;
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
  return t;
}
void spawn(Bot &b, int id) {
  V spots[] = {{-5, 1.65f, -9}, {5, 1.65f, -10}, {-5, 1.65f, 6}, {8, 1.65f, 12},
               {0, 1.65f, -12}, {-14, 1.65f, 0}, {14, 1.65f, 0}};
  b.p = spots[id % 7];
  b.hp = 100;
  b.respawn = 0;
  b.cool = 1 + rnd() * 2;
}
void reset() {
  player = {0, 1.65f, 13};
  yaw = PI;
  pitch = 0;
  health = 100;
  ammo = 30;
  kills = deaths = 0;
  remaining = 180;
  dead = reloadTime = fireTime = 0;
  vy = 0;
  for (int i = 0; i < 5; i++)
    spawn(bots[i], i);
  playing = started = true;
}
void reload() {
  if (ammo < 30 && reloadTime <= 0 && health > 0) {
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
  for (int i = 0; i < 5; i++) {
    auto &b = bots[i];
    if (b.hp <= 0)
      continue;
    Box body{{b.p.x - .34f, 0, b.p.z - .34f},
             {b.p.x + .34f, 1.95f, b.p.z + .34f},
             {0, 0, 0}};
    float t = intersect(player, d, body);
    if (t < nearest) {
      nearest = t;
      target = i;
    }
  }
  if (target >= 0) {
    Bot &b = bots[target];
    bool head = player.y + d.y * nearest > 1.45f;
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
void drawBox(Box b, bool local = false) {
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
void render() {
  focal = ads ? 580 : 440;
  for (int y = 0; y < H; y++) {
    Color sky{int(129 + y * .12f), int(174 + y * .065f), int(182 + y * .025f)};
    std::fill(pixels.begin() + y * W, pixels.begin() + (y + 1) * W, rgb(sky));
  }
  depth.fill(0);
  for (auto &b : arena)
    drawBox(b);
  for (auto &b : bots)
    if (b.hp > 0) {
      V p = b.p;
      float step = std::sin(clockTime * 7 + b.angle) * .13f;
      cuboid({p.x - .17f, .05f, p.z + step}, .23f, .7f, .3f, {44, 59, 63});
      cuboid({p.x + .17f, .05f, p.z - step}, .23f, .7f, .3f, {44, 59, 63});
      cuboid({p.x, .72f, p.z}, .7f, .74f, .4f, {225, 104, 55});
      cuboid({p.x, 1.46f, p.z}, .48f, .45f, .45f, {231, 187, 139});
      cuboid({p.x, 1.73f, p.z}, .53f, .22f, .5f, {65, 73, 65});
      cuboid({p.x, 1.54f, p.z - .24f}, .4f, .12f, .05f, {26, 39, 41});
      cuboid({p.x - .47f, .85f, p.z}, .23f, .55f, .3f, {184, 79, 44});
      cuboid({p.x + .47f, .85f, p.z}, .23f, .55f, .3f, {184, 79, 44});
      cuboid({p.x, 1, p.z - .4f}, .18f, .18f, .8f, {38, 48, 52});
    }
  // The weapon is also rendered by the C++ engine, in camera space.
  depth.fill(0);
  float sway = playing ? std::sin(bob) * .009f : 0;
  float rx = ads ? .025f : .28f,
        ry = -.29f + sway -
             (reloadTime > 0 ? .16f * std::sin(reloadTime / 1.5f * PI) : 0),
        kick = flash > 0 ? .07f : 0;
  cuboid({rx + .12f, ry - .18f, .6f}, .19f, .25f, .2f, {167, 123, 88}, true);
  cuboid({rx, ry - .08f, .68f - kick}, .19f, .18f, .65f, {38, 49, 54}, true);
  cuboid({rx, ry + .07f, .76f - kick}, .21f, .075f, .52f, {76, 94, 92}, true);
  cuboid({rx, ry - .24f, .64f}, .12f, .25f, .15f, {29, 39, 45}, true);
  cuboid({rx, ry + .14f, .83f - kick}, .055f, .08f, .055f, {26, 37, 40}, true);
  cuboid({rx, ry + .025f, 1.16f - kick}, .08f, .08f, .35f, {29, 37, 40}, true);
  if (flash > 0)
    cuboid({rx, ry + .02f, 1.4f - kick}, .18f, .19f, .1f, {255, 219, 111},
           true);
  SDL_UpdateTexture(texture, nullptr, pixels.data(), W * 4);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, nullptr, nullptr);
  SDL_RenderPresent(renderer);
}
void update(float dt) {
  clockTime += dt;
  flash = std::max(0.f, flash - dt);
  hitTime = std::max(0.f, hitTime - dt);
  hurt = std::max(0.f, hurt - dt);
  if (!playing)
    return;
  remaining = std::max(0.f, remaining - dt);
  if (remaining <= 0) {
    playing = false;
    fire = false;
    SDL_SetRelativeMouseMode(SDL_FALSE);
    return;
  }
  fireTime -= dt;
  if (reloadTime > 0) {
    reloadTime -= dt;
    if (reloadTime <= 0)
      ammo = 30;
  }
  if (dead > 0) {
    dead -= dt;
    if (dead <= 0) {
      player = {0, 1.65f, 13};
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
  if (mag > .1f) {
    move(player,
         (std::sin(yaw) * forward + std::cos(yaw) * strafe) * speed * dt,
         (std::cos(yaw) * forward - std::sin(yaw) * strafe) * speed * dt);
    bob += dt * speed * 2;
  }
  float support = 1.65f;
  for (auto &b : arena)
    if (b.solid && player.x > b.lo.x - .25f && player.x < b.hi.x + .25f &&
        player.z > b.lo.z - .25f && player.z < b.hi.z + .25f &&
        player.y >= b.hi.y + 1.64f)
      support = std::max(support, b.hi.y + 1.65f);
  if (keys[SDL_SCANCODE_SPACE] && player.y <= support + .01f)
    vy = 5;
  float previousY = player.y;
  vy -= 14 * dt;
  player.y += vy * dt;
  if (vy <= 0 && previousY >= support && player.y <= support) {
    player.y = support;
    vy = 0;
  }
  if (player.y < 1.65f) {
    player.y = 1.65f;
    vy = 0;
  }
  if (fire)
    shoot();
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
  if (!started || remaining <= 0)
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
            reloadTime > 0, hitTime > 0, playing, fps);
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
