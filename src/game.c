#include "core.h"
#include "rules.h"
#include <SDL.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
void publish(int hp, ...) { (void)hp; }
#endif
enum { W = 800, H = 450 };
#define PI 3.14159265f

typedef struct {
  float x, y, z;
} V;
typedef struct {
  int r, g, b;
} Color;
typedef struct {
  V lo, hi;
  Color c;
  bool solid, visible;
} Box;
typedef struct {
  V p;
  float angle, cool, respawn;
  int hp;
} Bot;
ARRAY_TYPE(BoxArray, Box);
static V v_add(V a, V b) { return (V){a.x + b.x, a.y + b.y, a.z + b.z}; }
static V v_sub(V a, V b) { return (V){a.x - b.x, a.y - b.y, a.z - b.z}; }
static V v_scale(V a, float s) { return (V){a.x * s, a.y * s, a.z * s}; }
SDL_Window *window;
SDL_Renderer *renderer;
SDL_Texture *texture;
Uint32 pixels[W * H];
float depth[W * H];
BoxArray arena;
Bot bots[5];
V player = (V){0, 1.65f, 17};
float yaw = PI, pitch = .13f, vy = 0, clockTime = 0, remaining = 180,
      reloadTime = 0, fireTime = 0, flash = 0, hitTime = 0, hurt = 0, dead = 0,
      bob = 0, aimBlend = 0;
int health = 100, ammo = 30, kills = 0, deaths = 0, fps = 60;
int gameMode = 0;
bool sessionEnded = false;
bool playing = false, started = false, fire = false, ads = false,
     keys[512] = {0};
float touchX = 0, touchY = 0, sensitivity = 1;
Uint64 lastTick = 0;
float audioPhase = 0;
SDL_AudioDeviceID audioDevice = 0;
float audioLeft = 0, audioFreq = 180;
unsigned rng = 781;
float rnd(void) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return (rng % 10000) / 10000.f;
}
float clamp(float a, float lo, float hi) { return MAX(lo, MIN(hi, a)); }
float length(V a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }
Uint32 rgb(Color c, float s) {
  return 0xff000000u | ((int)(clamp(c.r * s, 0, 255)) << 16) |
         ((int)(clamp(c.g * s, 0, 255)) << 8) | (int)(clamp(c.b * s, 0, 255));
}
void audioCallback(void *userdata, Uint8 *stream, int len) {
  (void)userdata;
  float *dst = (float *)stream;
  for (int i = 0; i < len / 4; i++) {
    if (audioLeft > 0) {
      audioPhase += audioFreq / 44100;
      dst[i] = (sinf(audioPhase * 6.283f) * .6f +
                ((i * 113 % 97) / 97.f - .5f) * .4f) *
               MIN(audioLeft * 14, .14f);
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
         bool solid) {
  PUSH(arena, (Box){(V){x - w / 2, y, z - d / 2},
                    (V){x + w / 2, y + h, z + d / 2}, c, solid, true});
}
#include "rust_map.h"

bool onRamp(const Ramp *r, V p) {
  return p.x >= r->x0 - .15f && p.x <= r->x1 + .15f &&
         p.z >= MIN(r->z0, r->z1) - .02f && p.z <= MAX(r->z0, r->z1) + .02f;
}
float rampHeight(const Ramp *r, V p) {
  return r->y0 + (r->y1 - r->y0) * clamp((p.z - r->z0) / (r->z1 - r->z0), 0, 1);
}
float supportBelow(V p, float allowance) {
  float floor = 0, feet = p.y - 1.65f;
  for (size_t b_index = 0; b_index < arena.count; ++b_index) {
    Box *b = &arena.data[b_index];
    if (b->solid && p.x > b->lo.x - .22f && p.x < b->hi.x + .22f &&
        p.z > b->lo.z - .22f && p.z < b->hi.z + .22f &&
        b->hi.y <= feet + allowance)
      floor = MAX(floor, b->hi.y);
  }
  for (size_t r_index = 0; r_index < ramps.count; ++r_index) {
    Ramp *r = &ramps.data[r_index];
    if (onRamp(r, p) && rampHeight(r, p) <= feet + allowance)
      floor = MAX(floor, rampHeight(r, p));
  }
  return floor + 1.65f;
}
bool collide(V p) {
  if (fabsf(p.x) > 19.2f || fabsf(p.z) > 19.2f)
    return true;
  for (size_t b_index = 0; b_index < arena.count; ++b_index) {
    Box *b = &arena.data[b_index];
    if (b->solid && b->hi.y > p.y - 1.55f && b->lo.y < p.y + .15f &&
        p.x > b->lo.x - .3f && p.x < b->hi.x + .3f && p.z > b->lo.z - .3f &&
        p.z < b->hi.z + .3f)
      return true;
  }
  for (size_t r_index = 0; r_index < ramps.count; ++r_index) {
    Ramp *r = &ramps.data[r_index];
    if (onRamp(r, p)) {
      float top = rampHeight(r, p);
      if (p.y - 1.65f < top - .07f && p.y + .15f > top - .17f)
        return true;
    }
  }
  return false;
}
static void moveAxis(V *p, float x, float z) {
  V n = v_add((*p), (V){x, 0, z});
  for (size_t r_index = 0; r_index < ramps.count; ++r_index) {
    Ramp *r = &ramps.data[r_index];
    if (onRamp(r, n)) {
      float top = rampHeight(r, n), feet = p->y - 1.65f;
      bool connected =
          onRamp(r, (*p)) && fabsf(feet - rampHeight(r, (*p))) < .25f;
      if ((connected || fabsf(feet - top) < .22f) && top > feet)
        n.y = top + 1.65f;
    }
  }
  for (size_t b_index = 0; b_index < arena.count; ++b_index) {
    Box *b = &arena.data[b_index];
    if (b->solid && b->lo.y <= n.y - 1.62f && b->hi.y > n.y - 1.65f &&
        b->hi.y <= n.y - 1.43f && n.x > b->lo.x - .301f &&
        n.x < b->hi.x + .301f && n.z > b->lo.z - .301f && n.z < b->hi.z + .301f)
      n.y = b->hi.y + 1.65f;
  }
  if (!collide(n))
    (*p) = n;
}
void move(V *p, float dx, float dz) {
  moveAxis(p, dx, 0);
  moveAxis(p, 0, dz);
}
float intersect(V o, V d, const Box *b) {
  float tmin = 0, tmax = 1000;
  float oo[] = {o.x, o.y, o.z}, dd[] = {d.x, d.y, d.z},
        lo[] = {b->lo.x, b->lo.y, b->lo.z}, hi[] = {b->hi.x, b->hi.y, b->hi.z};
  for (int i = 0; i < 3; i++) {
    if (fabsf(dd[i]) < .00001f) {
      if (oo[i] < lo[i] || oo[i] > hi[i])
        return 1000;
      continue;
    }
    float a = (lo[i] - oo[i]) / dd[i], c = (hi[i] - oo[i]) / dd[i];
    if (a > c) {
      float temp = a;
      a = c;
      c = temp;
    }
    tmin = MAX(tmin, a);
    tmax = MIN(tmax, c);
    if (tmax < tmin)
      return 1000;
  }
  return tmin;
}
float wallDistance(V o, V d) {
  float t = 1000;
  for (size_t b_index = 0; b_index < arena.count; ++b_index) {
    Box *b = &arena.data[b_index];
    if (b->solid)
      t = MIN(t, intersect(o, d, b));
  }
  for (size_t r_index = 0; r_index < ramps.count; ++r_index) {
    Ramp *r = &ramps.data[r_index];

    float slope = (r->y1 - r->y0) / (r->z1 - r->z0), den = d.y - slope * d.z;
    if (fabsf(den) > .00001f) {
      float hit = (r->y0 + slope * (o.z - r->z0) - o.y) / den;
      if (hit > 0 && onRamp(r, v_add(o, v_scale(d, hit))))
        t = MIN(t, hit);
    }
  }
  return t;
}
void spawn(Bot *b, int id) {
  V spots[] = {(V){-5, 1.65f, -9}, (V){5, 1.65f, -10},   (V){-5, 1.65f, 6},
               (V){6, 1.65f, 15},  (V){0, 10.65f, 1.5f}, (V){-14, 1.65f, 8},
               (V){15, 1.65f, -3}};
  b->p = spots[id % 7];
  b->hp = 100;
  b->respawn = 0;
  b->cool = 1 + rnd() * 2;
}
#include "zombies.h"

void reset(void) {
  player = (V){0, 1.65f, 17};
  yaw = PI;
  pitch = .13f;
  health = rules.max_health;
  ammo = rules.magazine;
  kills = deaths = 0;
  remaining = rules.match_seconds;
  dead = reloadTime = fireTime = 0;
  vy = 0;
  for (int i = 0; i < 5; i++)
    spawn(&(bots[i]), i);
  ads = false;
  aimBlend = 0;
  fire = false;
  sessionEnded = false;
  memset(keys, 0, sizeof keys);
  touchX = touchY = 0;
  resetZombies();
  playing = started = true;
}
void reload(void) {
  if (ammo < rules.magazine && reloadTime <= 0 && health > 0 &&
      (gameMode == 0 || reserveAmmo > 0)) {
    reloadTime = rules.reload_seconds;
    sound(450, .08f);
  }
}
void shoot(void) {
  if (fireTime > 0 || reloadTime > 0 || dead > 0)
    return;
  if (ammo == 0) {
    reload();
    return;
  }
  ammo--;
  fireTime = rules.shot_seconds;
  flash = .07f;
  sound(120 + rnd() * 70, .075f);
  V d = (V){sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)};
  float nearest = wallDistance(player, d);
  int target = -1;
  if (gameMode == 1) {
    int target = -1;
    for (size_t i = 0; i < zombies.count; i++) {
      Zombie *z = &(zombies.data[i]);
      if (z->hp <= 0)
        continue;
      Box body = (Box){(V){z->p.x - .34f, z->p.y - 1.65f, z->p.z - .34f},
                       (V){z->p.x + .34f, z->p.y + .25f, z->p.z + .34f},
                       (Color){0, 0, 0}, true, true};
      float t = intersect(player, d, &body);
      if (t < nearest) {
        nearest = t;
        target = (int)(i);
      }
    }
    if (target >= 0) {
      bool head = player.y + d.y * nearest > zombies.data[target].p.y - .22f;
      hurtZombie(target, rulesDamage(gameMode, head, instaKill > 0), head);
    }
    return;
  }
  for (int i = 0; i < 5; i++) {
    Bot *b = &(bots[i]);
    if (b->hp <= 0)
      continue;
    Box body = (Box){(V){b->p.x - .34f, b->p.y - 1.65f, b->p.z - .34f},
                     (V){b->p.x + .34f, b->p.y + .3f, b->p.z + .34f},
                     (Color){0, 0, 0}, true, true};
    float t = intersect(player, d, &body);
    if (t < nearest) {
      nearest = t;
      target = i;
    }
  }
  if (target >= 0) {
    Bot *b = &(bots[target]);
    bool head = player.y + d.y * nearest > b->p.y - .2f;
    b->hp -= rulesDamage(gameMode, head, false);
    hitTime = .18f;
    if (b->hp <= 0) {
      kills++;
      b->respawn = 2.5f;
      sound(720, .12f);
    }
  }
}
V camera(V v) {
  v = v_sub(v, player);
  float sy = sinf(yaw), cy = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
  float z = v.x * sy + v.z * cy;
  return (V){v.x * cy - v.z * sy, v.y * cp - z * sp, v.y * sp + z * cp};
}
typedef struct {
  float x, y, z;
} P;
float focal = 440;
float edge(P a, P b, float x, float y) {
  return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x);
}
void triangle(V aa, V bb, V cc, Uint32 c) {
  P a = (P){W / 2 + aa.x / aa.z * focal, H / 2 - aa.y / aa.z * focal, 1 / aa.z},
    b = (P){W / 2 + bb.x / bb.z * focal, H / 2 - bb.y / bb.z * focal, 1 / bb.z},
    d = (P){W / 2 + cc.x / cc.z * focal, H / 2 - cc.y / cc.z * focal, 1 / cc.z};
  float area = edge(a, b, d.x, d.y);
  if (fabsf(area) < .01f)
    return;
  int x0 = MAX(0, (int)floorf(MIN(a.x, MIN(b.x, d.x)))),
      x1 = MIN(W - 1, (int)ceilf(MAX(a.x, MAX(b.x, d.x))));
  int y0 = MAX(0, (int)floorf(MIN(a.y, MIN(b.y, d.y)))),
      y1 = MIN(H - 1, (int)ceilf(MAX(a.y, MAX(b.y, d.y))));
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
void face(V a, V b, V c, V d, Uint32 color, bool local) {
  V in[4] = {a, b, c, d}, out[8];
  size_t count = 0;
  for (int i = 0; i < 4; i++)
    if (!local)
      in[i] = camera(in[i]);
  for (int i = 0; i < 4; i++) {
    V v = in[i], n = in[(i + 1) % 4];
    bool vi = v.z >= .08f, ni = n.z >= .08f;
    if (vi)
      out[count++] = v;
    if (vi != ni) {
      float t = (.08f - v.z) / (n.z - v.z);
      out[count++] = v_add(v, v_scale(v_sub(n, v), t));
    }
  }
  for (size_t i = 1; i + 1 < count; i++)
    triangle(out[0], out[i], out[i + 1], color);
}
Color haze(Color c, V point) {
  float dist = hypotf(point.x - player.x, point.z - player.z);
  float fog = clamp((dist - 12) / 68, 0, .82f);
  return (Color){(int)(c.r * (1 - fog) + 205 * fog),
                 (int)(c.g * (1 - fog) + 184 * fog),
                 (int)(c.b * (1 - fog) + 142 * fog)};
}
void drawSky(void) {
  float horizon = H / 2 + tanf(pitch) * focal;
  for (int y = 0; y < H; y++) {
    float t = clamp(y / MAX(horizon, 1.f), 0, 1);
    Color sky =
        (Color){(int)(144 + 76 * t), (int)(155 + 44 * t), (int)(155 + 4 * t)};
    for (int x = 0; x < W; ++x)
      pixels[y * W + x] = rgb(sky, 1);
  }
  float angle = -2.65f - yaw;
  while (angle > PI)
    angle -= 2 * PI;
  while (angle < -PI)
    angle += 2 * PI;
  if (fabsf(angle) < 1.2f) {
    int sx = W / 2 + tanf(angle) * focal,
        sy = (int)(horizon - tanf(.45f) * focal);
    for (int y = MAX(0, sy - 55); y < MIN(H, sy + 55); y++)
      for (int x = MAX(0, sx - 55); x < MIN(W, sx + 55); x++) {
        float d = hypotf((float)(x - sx), (float)(y - sy));
        if (d > 55)
          continue;
        float a = d < 12 ? .8f : (1 - d / 55) * .20f;
        Uint32 old = pixels[y * W + x];
        Color c = (Color){(int)(((old >> 16) & 255) * (1 - a) + 255 * a),
                          (int)(((old >> 8) & 255) * (1 - a) + 236 * a),
                          (int)((old & 255) * (1 - a) + 184 * a)};
        pixels[y * W + x] = rgb(c, 1);
      }
  }
}
void drawBox(Box b, bool local) {
  if (!b.visible)
    return;
  if (!local)
    b.c = haze(b.c, v_scale((v_add(b.lo, b.hi)), .5f));
  float x = b.lo.x, X = b.hi.x, y = b.lo.y, Y = b.hi.y, z = b.lo.z, Z = b.hi.z;
  face((V){x, Y, z}, (V){X, Y, z}, (V){X, Y, Z}, (V){x, Y, Z}, rgb(b.c, 1.15f),
       local);
  face((V){x, y, z}, (V){X, y, z}, (V){X, Y, z}, (V){x, Y, z}, rgb(b.c, .78f),
       local);
  face((V){x, y, Z}, (V){X, y, Z}, (V){X, Y, Z}, (V){x, Y, Z}, rgb(b.c, .96f),
       local);
  face((V){x, y, z}, (V){x, y, Z}, (V){x, Y, Z}, (V){x, Y, z}, rgb(b.c, .68f),
       local);
  face((V){X, y, z}, (V){X, y, Z}, (V){X, Y, Z}, (V){X, Y, z}, rgb(b.c, 1.02f),
       local);
}
void cuboid(V p, float w, float h, float d, Color c, bool local) {
  drawBox((Box){(V){p.x - w / 2, p.y, p.z - d / 2},
                (V){p.x + w / 2, p.y + h, p.z + d / 2}, c, true, true},
          local);
}
#include "ak47.h"
#include "zombie_render.h"

void render(void) {
  focal = 440 + 140 * aimBlend;
  drawSky();
  memset(depth, 0, sizeof depth);
  for (size_t b_index = 0; b_index < arena.count; ++b_index) {
    Box *b = &arena.data[b_index];
    drawBox((*b), false);
  }
  for (size_t q_index = 0; q_index < scenery.count; ++q_index) {
    SceneQuad *q = &scenery.data[q_index];

    Color c = haze(
        q->color, v_scale((v_add(v_add(v_add(q->a, q->b), q->c), q->d)), .25f));
    face(q->a, q->b, q->c, q->d, rgb(c, 1), false);
  }
  if (gameMode == 0)
    for (size_t b_index = 0; b_index < ARRAY_COUNT(bots); ++b_index) {
      Bot *b = &bots[b_index];
      if (b->hp > 0) {
        V p = b->p;
        float floor = p.y - 1.65f;
        float step = sinf(clockTime * 7 + b->angle) * .13f;
        cuboid((V){p.x - .17f, .05f + floor, p.z + step}, .23f, .7f, .3f,
               (Color){44, 59, 63}, false);
        cuboid((V){p.x + .17f, .05f + floor, p.z - step}, .23f, .7f, .3f,
               (Color){44, 59, 63}, false);
        cuboid((V){p.x, .72f + floor, p.z}, .7f, .74f, .4f,
               (Color){225, 104, 55}, false);
        cuboid((V){p.x, 1.46f + floor, p.z}, .48f, .45f, .45f,
               (Color){231, 187, 139}, false);
        cuboid((V){p.x, 1.73f + floor, p.z}, .53f, .22f, .5f,
               (Color){65, 73, 65}, false);
        cuboid((V){p.x, 1.54f + floor, p.z - .24f}, .4f, .12f, .05f,
               (Color){26, 39, 41}, false);
        cuboid((V){p.x - .47f, .85f + floor, p.z}, .23f, .55f, .3f,
               (Color){184, 79, 44}, false);
        cuboid((V){p.x + .47f, .85f + floor, p.z}, .23f, .55f, .3f,
               (Color){184, 79, 44}, false);
        cuboid((V){p.x, 1 + floor, p.z - .4f}, .18f, .18f, .8f,
               (Color){38, 48, 52}, false);
      }
    }
  if (gameMode == 1) {
    for (size_t i = 0; i < zombies.count; i++)
      if (zombies.data[i].hp > 0)
        drawZombie(&(zombies.data[i]), (int)(i));
    drawZombieItems();
  }
  // Draw the full AK view model in camera space, above the world depth buffer.
  memset(depth, 0, sizeof depth);
  float sway = playing ? sinf(bob) * .006f * (1 - aimBlend) : 0;
  float reloadPose =
      reloadTime > 0 ? sinf(reloadTime / rules.reload_seconds * PI) : 0;
  float recoil = flash / .07f;
  drawAK47(aimBlend, sway, reloadPose, recoil, flash > 0);
  SDL_UpdateTexture(texture, NULL, pixels, W * 4);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, texture, NULL, NULL);
  SDL_RenderPresent(renderer);
}
void update(float dt) {
  clockTime += dt;
  aimBlend += ((ads ? 1.f : 0.f) - aimBlend) * MIN(1.f, dt * 15.f);
  flash = MAX(0.f, flash - dt);
  hitTime = MAX(0.f, hitTime - dt);
  hurt = MAX(0.f, hurt - dt);
  if (!playing)
    return;
  if (gameMode == 0)
    remaining = MAX(0.f, remaining - dt);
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
      int amount = gameMode == 1 ? MIN(rules.magazine - ammo, reserveAmmo)
                                 : rules.magazine - ammo;
      ammo += amount;
      if (gameMode == 1)
        reserveAmmo -= amount;
    }
  }
  if (dead > 0) {
    dead -= dt;
    if (dead <= 0) {
      player = (V){0, 1.65f, 17};
      health = rules.max_health;
      ammo = rules.magazine;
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
  float mag = sqrtf(forward * forward + strafe * strafe);
  if (mag > 1) {
    forward /= mag;
    strafe /= mag;
  }
  float speed = keys[SDL_SCANCODE_LSHIFT] ? 7.2f : 4.8f;
  if (ads)
    speed *= .65f;
  bool climbing = false;
  for (size_t l_index = 0; l_index < ladders.count; ++l_index) {
    Ladder *l = &ladders.data[l_index];

    float feet = player.y - 1.65f;
    if (hypotf(player.x - l->base.x, player.z - l->base.z) < .72f &&
        feet >= l->base.y - .1f && feet <= l->top + .1f &&
        ((forward > .1f && feet < l->top - .02f) ||
         (forward < -.1f && feet > l->base.y + .02f))) {
      player.x = l->base.x;
      player.z = l->base.z;
      player.y = clamp(player.y + forward * 3.4f * dt, l->base.y + 1.65f,
                       l->top + 1.65f);
      if (player.y >= l->top + 1.64f && forward > 0)
        player = v_add(l->landing, (V){0, 1.65f, 0});
      vy = 0;
      climbing = true;
      break;
    }
  }
  if (!climbing && mag > .1f) {
    move(&player, (sinf(yaw) * forward + cosf(yaw) * strafe) * speed * dt,
         (cosf(yaw) * forward - sinf(yaw) * strafe) * speed * dt);
    bob += dt * speed * 2;
  }
  if (!climbing) {
    float support = supportBelow(player, .16f);
    if (keys[SDL_SCANCODE_SPACE] && player.y <= support + .01f)
      vy = 5;
    float previousY = player.y;
    vy -= 14 * dt;
    float nextY = player.y + vy * dt;
    if (vy > 0)
      for (size_t b_index = 0; b_index < arena.count; ++b_index) {
        Box *b = &arena.data[b_index];
        if (b->solid && player.x > b->lo.x - .28f &&
            player.x < b->hi.x + .28f && player.z > b->lo.z - .28f &&
            player.z < b->hi.z + .28f && previousY + .15f <= b->lo.y &&
            nextY + .15f > b->lo.y) {
          nextY = b->lo.y - .15f;
          vy = 0;
        }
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
    Bot *b = &(bots[i]);
    if (b->hp <= 0) {
      b->respawn -= dt;
      if (b->respawn <= 0)
        spawn(b, i + ((int)(clockTime) % 7));
      continue;
    }
    V delta = v_sub(player, b->p);
    float dist = length(delta);
    V dir = v_scale(delta, (1 / MAX(dist, .01f)));
    bool visible = wallDistance(b->p, dir) > dist - .3f;
    b->angle += dt * (.3f + i * .08f);
    float angle = visible ? atan2f(delta.x, delta.z) : b->angle;
    float speedBot = visible && dist < 5 ? -.6f : 1.5f;
    V old = b->p;
    move(&(b->p), sinf(angle) * dt * speedBot, cosf(angle) * dt * speedBot);
    if (length(v_sub(b->p, old)) < dt * .1f) {
      b->angle += dt * 4;
      move(&(b->p), cosf(b->angle) * dt * 1.5f, sinf(b->angle) * dt * 1.5f);
    }
    float ground = supportBelow(b->p, .16f);
    if (b->p.y > ground)
      b->p.y = MAX(ground, b->p.y - dt * 4);
    b->cool -= dt;
    if (visible && dist < 19 && b->cool <= 0) {
      b->cool = .7f + rnd() * .9f;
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
API void game_start(void) {
  if (!started || sessionEnded || (gameMode == 0 && remaining <= 0))
    reset();
  else
    playing = true;
}
API void game_pause(void) {
  playing = false;
  fire = false;
  ads = false;
  memset(keys, 0, sizeof keys);
  touchX = touchY = 0;
}
API void game_restart(void) { reset(); }
API void game_mode(int mode) {
  if (gameMode != (mode ? 1 : 0)) {
    gameMode = mode ? 1 : 0;
    started = playing = false;
    fire = ads = false;
    sessionEnded = false;
  }
}
API void game_buy_ammo(void) { buyAmmo(); }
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
    return (int)(ceilf(waveBreak));
  default:
    return 0;
  }
}
void frame(void) {
  Uint64 now = SDL_GetPerformanceCounter();
  float dt = MIN(.04f, (float)(now - lastTick) / SDL_GetPerformanceFrequency());
  lastTick = now;
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    if (e.type == SDL_QUIT)
      exit(0);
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
    fps = (int)(1 / MAX(.001f, dt));
    publish(health, ammo, kills, deaths, (int)ceilf(remaining), reloadTime > 0,
            hitTime > 0, playing, fps, gameMode, wave, zombiesLeft(), points,
            reserveAmmo, (int)(ceilf(waveBreak)), sessionEnded,
            (int)(ceilf(instaKill)), (int)(ceilf(doublePoints)),
            bonusTime > 0 ? lastBonus : 0, nearAmmo(), hurt > 0);
    report = 0;
  }
}
int main(int argc, char **argv) {
  (void)argv;
  rulesInit();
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
  SDL_AudioSpec spec = {0}, obtained = {0};
  spec.freq = 44100;
  spec.format = AUDIO_F32;
  spec.channels = 1;
  spec.samples = 1024;
  spec.callback = audioCallback;
  audioDevice = SDL_OpenAudioDevice(NULL, 0, &spec, &obtained, 0);
  if (audioDevice)
    SDL_PauseAudioDevice(audioDevice, 0);
  makeArena();
  for (int i = 0; i < 5; i++)
    spawn(&(bots[i]), i);
  lastTick = SDL_GetPerformanceCounter();
  if (argc > 1) {
    reset();
    for (int i = 0; i < 90; i++)
      update(1.f / 60);
    render();
    SDL_Surface *surface = SDL_CreateRGBSurfaceWithFormatFrom(
        pixels, W, H, 32, W * 4, SDL_PIXELFORMAT_ARGB8888);
    SDL_SaveBMP(surface, "/tmp/erim-preview.bmp");
    SDL_FreeSurface(surface);
    printf("Smoke test: %zu arena boxes, health=%d, time=%.2f, SDL=%s\n",
           arena.count, health, remaining, SDL_GetError());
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
