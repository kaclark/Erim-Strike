#define main engine_main
#include "../src/game.c"
#undef main
#include <assert.h>
int main(void) {
  rulesInit();
  makeArena();
  reset();
  assert(!collide(player));
  V start = player;
  move(&player, 0, 100);
  assert(player.z == start.z);
  // Gravity returns a jump to the floor without sinking through it.
  keys[SDL_SCANCODE_SPACE] = true;
  update(.016f);
  keys[SDL_SCANCODE_SPACE] = false;
  assert(player.y > 1.65f);
  for (int i = 0; i < 90; ++i)
    update(.016f);
  assert(fabsf(player.y - 1.65f) < .001f);
  reset();
  pitch = 0;
  // An unobstructed headshot damages a bot, a second shot eliminates it.
  for (size_t b_index = 0; b_index < ARRAY_COUNT(bots); ++b_index) {
    Bot *b = &bots[b_index];
    b->hp = 0;
  }
  bots[0].p = (V){0, 1.65f, 10};
  bots[0].hp = 100;
  shoot();
  assert(ammo == 29);
  assert(bots[0].hp == 30);
  fireTime = 0;
  shoot();
  assert(kills == 1 && bots[0].hp <= 0);
  // Elevated targets use their own head height, rather than world height.
  bots[0].p = (V){0, 6.65f, 10};
  bots[0].hp = 100;
  pitch = atan2f(4.f, 7.f);
  fireTime = 0;
  shoot();
  assert(bots[0].hp == 66);
  pitch = 0;
  bots[0].p = (V){0, 1.65f, 10};
  // Solid cover occludes hitscan shots.
  bots[0].hp = 100;
  PUSH(arena,
       (Box){(V){-.5f, 0, 11}, (V){.5f, 3, 12}, (Color){1, 1, 1}, true, true});
  fireTime = 0;
  shoot();
  assert(bots[0].hp == 100);
  (--arena.count);
  reload();
  assert(reloadTime > 0);
  update(1.6f);
  assert(ammo == 30);
  // Pausing freezes match time and cancels held input.
  game_pause();
  float before = remaining;
  update(1);
  assert(remaining == before && !fire);
  game_start();
  assert(playing);
  health = 0;
  dead = .1f;
  deaths = 1;
  update(.2f);
  assert(health == 100 && ammo == 30 && dead <= 0);
  remaining = .01f;
  update(.02f);
  assert(!playing && remaining == 0);
  reset();
  assert(kills == 0 && deaths == 0 && remaining == 180 && health == 100);
  // All bot spawn points must be outside solid cover.
  for (int i = 0; i < 7; i++) {
    Bot b;
    spawn(&b, i);
    assert(!collide(b.p));
  }
  // Follow the chute from ground level onto the first deck.
  for (size_t b_index = 0; b_index < ARRAY_COUNT(bots); ++b_index) {
    Bot *b = &bots[b_index];

    b->hp = 0;
    b->respawn = 100;
  }
  player = (V){-2.45f, 1.65f, 12.15f};
  yaw = PI;
  vy = 0;
  keys[SDL_SCANCODE_W] = true;
  for (int i = 0; i < 121; i++)
    update(.016f);
  keys[SDL_SCANCODE_W] = false;
  assert(player.z < 3.4f && player.y > 5.1f);
  // Its upper chute reaches the top without hitting the underside of the deck.
  player = (V){-2.95f, 5.15f, -3.45f};
  yaw = 0;
  vy = 0;
  keys[SDL_SCANCODE_W] = true;
  for (int i = 0; i < 74; i++)
    update(.016f);
  keys[SDL_SCANCODE_W] = false;
  assert(player.z > 1.9f && player.y > 10.5f);
  // Step off a platform and fall to the floor.
  player = (V){4, 7, 5};
  vy = 0;
  for (int i = 0; i < 120; i++)
    update(.016f);
  assert(fabsf(player.y - 1.65f) < .001f);
  // Climbing the lower ladder exits safely onto its deck.
  player = (V){3.72f, 1.65f, 0};
  vy = 0;
  keys[SDL_SCANCODE_W] = true;
  for (int i = 0; i < 65; i++)
    update(.016f);
  keys[SDL_SCANCODE_W] = false;
  assert(player.y >= 5.14f && !collide(player));
  // The upper ladder lands on the top deck and also permits descent.
  player = (V){2.48f, 5.15f, 0};
  keys[SDL_SCANCODE_W] = true;
  for (int i = 0; i < 103; i++)
    update(.016f);
  keys[SDL_SCANCODE_W] = false;
  assert(player.y >= 10.64f && !collide(player));
  player = (V){2.48f, 10.65f, 0};
  keys[SDL_SCANCODE_S] = true;
  for (int i = 0; i < 103; i++)
    update(.016f);
  keys[SDL_SCANCODE_S] = false;
  assert(fabsf(player.y - 5.15f) < .02f);
  // Jumping inside the container tunnel cannot pass through its roof.
  player = (V){-12, 1.65f, 2};
  vy = 0;
  keys[SDL_SCANCODE_SPACE] = true;
  for (int i = 0; i < 90; i++) {
    update(.016f);
    keys[SDL_SCANCODE_SPACE] = false;
    assert(player.y + .15f <= 2.531f);
  }
  assert(wallDistance((V){-2.45f, 5, 8}, (V){0, -1, 0}) < 5);
  printf("Engine tests passed: collision, hitscan, cover, reload, pause, "
         "respawn, round end, restart, spawns, ramps, ladders, elevated hits, "
         "ceilings.\n");
}
