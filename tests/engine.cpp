#define main engine_main
#include "../src/game.cpp"
#undef main
#include <cassert>
int main() {
  makeArena();
  reset();
  assert(!collide(player));
  V start = player;
  move(player, 0, 100);
  assert(player.z == start.z);
  // Gravity returns a jump to the floor without sinking through it.
  keys[SDL_SCANCODE_SPACE] = true;
  update(.016f);
  keys[SDL_SCANCODE_SPACE] = false;
  assert(player.y > 1.65f);
  for (int i = 0; i < 90; ++i) update(.016f);
  assert(std::abs(player.y - 1.65f) < .001f);
  reset();
  // An unobstructed headshot damages a bot, a second shot eliminates it.
  for (auto &b : bots)
    b.hp = 0;
  bots[0].p = {0, 1.65f, 10};
  bots[0].hp = 100;
  shoot();
  assert(ammo == 29);
  assert(bots[0].hp == 30);
  fireTime = 0;
  shoot();
  assert(kills == 1 && bots[0].hp <= 0);
  // Solid cover occludes hitscan shots.
  bots[0].hp = 100;
  arena.push_back({{-.5f, 0, 11}, {.5f, 3, 12}, {1, 1, 1}});
  fireTime = 0;
  shoot();
  assert(bots[0].hp == 100);
  arena.pop_back();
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
  printf("Engine tests passed: collision, hitscan, cover, reload, pause, "
         "respawn, round end, restart.\n");
}
