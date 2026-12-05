#define main engine_main
#include "../src/game.cpp"
#undef main
#include <cassert>
int main() {
  makeArena();
  game_mode(1);
  reset();
  assert(gameMode == 1 && wave == 0 && waveBreak == 5 && points == 500 &&
         reserveAmmo == 150);
  update(5.1f);
  assert(wave == 1 && waveTotal == 8 && waveSpawned == 0 && remaining == 180);
  update(.02f);
  assert(waveSpawned == 1 && zombies.size() == 1);
  // Zombie hits and headshot eliminations award points, without bot respawns.
  zombies.clear();
  zombies.push_back({{0, 1.65f, 10}, 80});
  waveTotal = waveSpawned = 1;
  player = {0, 1.65f, 17};
  yaw = PI;
  pitch = 0;
  fireTime = 0;
  shoot();
  assert(zombies[0].hp <= 0 && kills == 1 && points == 610 && ammo == 29);
  zombies[0].hp = 200;
  pitch = std::atan2(-.65f, 7.f);
  fireTime = 0;
  shoot();
  assert(zombies[0].hp == 166 && points == 620);
  bonus(3);
  fireTime = 0;
  shoot();
  assert(points == 640);
  // Reloads transfer only available reserve ammunition.
  ammo = 2;
  reserveAmmo = 7;
  reload();
  update(1.6f);
  assert(ammo == 9 && reserveAmmo == 0);
  ammo = 0;
  reloadTime = 0;
  reload();
  assert(reloadTime == 0);
  player = ammoStation();
  points = 500;
  buyAmmo();
  assert(points == 0 && ammo == 30 && reserveAmmo == 210);
  reserveAmmo = 0;
  points = 500;
  player = {0, 1.65f, 17};
  buyAmmo();
  assert(points == 500 && reserveAmmo == 0);
  drops.clear();
  drops.push_back({player, 2, 20});
  updateZombies(.01f);
  assert(instaKill > 19 && drops.empty());
  // Cleared rounds have a breather; pause freezes it; the next horde is larger.
  zombies.clear();
  waveTotal = waveSpawned = 1;
  waveBreak = 0;
  updateZombies(.01f);
  assert(waveBreak == 9);
  game_pause();
  float before = waveBreak;
  update(2);
  assert(waveBreak == before);
  game_start();
  update(9.1f);
  assert(wave == 2 && waveTotal > 8 && waveSpawned == 0);
  // Zombies can route from ground level up to the tower, using ladders.
  reset();
  startZombieWave();
  zombies.clear();
  waveTotal = waveSpawned = 1;
  player = {1.92f, 10.65f, 1.5f};
  updateZombieNavigation();
  int base = nearestZombieNode({3.75f, 1.65f, 0});
  assert(zombieNav[base].distance >= 0);
  zombies.push_back({zombieNav[base].p, 100, 0, 0, base});
  float highest = 0;
  for (int i = 0; i < 1500 && health > 0; i++) {
    updateZombies(.04f);
    highest = std::max(highest, zombies[0].p.y);
  }
  fprintf(stderr,
          "Zombie navigation: %zu nodes; horde reached eye height %.2f\n",
          zombieNav.size(), highest);
  assert(highest >= 10.64f);
  // A low barrier blocks feet even when head-height sight lines are clear.
  reset();
  startZombieWave();
  waveTotal = waveSpawned = 1;
  zombies.clear();
  player = {5, 1.65f, 6};
  updateZombieNavigation();
  zombies.push_back({{5, 1.65f, 11}, 100});
  for (int i = 0; i < 900 && health == 100; i++)
    updateZombies(.04f);
  assert(health < 100);
  // Melee damage is lethal and ends survival immediately, without respawning.
  player = {0, 1.65f, 17};
  zombies.clear();
  zombies.push_back({player + V{0, 0, .5f}, 100, -1});
  health = 25;
  sinceHurt = 0;
  waveBreak = 0;
  sessionEnded = false;
  playing = true;
  updateZombies(.01f);
  assert(health == 0 && sessionEnded && !playing && deaths == 1);
  game_start();
  assert(playing && !sessionEnded && health == 100 && wave == 0 &&
         points == 500);
  game_mode(0);
  game_start();
  assert(gameMode == 0 && remaining == 180 && zombies.empty());
  printf("Zombies tests passed: waves, points, headshots, reserve ammo, cache "
         "purchases, pickups, pause, tower navigation, melee, game over, "
         "restart, mode switch.\n");
}
