#pragma once

struct Zombie {
  V p;
  int hp;
  float attack = 0, gait = 0;
  int node = -1, target = -1;
  bool climbing = false;
  float blocked = 0;
};
struct NavEdge {
  int to;
  bool ladder = false;
};
struct ZombieNode {
  V p;
  std::vector<NavEdge> next;
  std::vector<int> previous;
  int distance = -1;
};
struct Drop {
  V p;
  int type;
  float life = 22;
};
std::vector<Zombie> zombies;
std::vector<ZombieNode> zombieNav;
std::vector<Drop> drops;
int wave = 0, waveTotal = 0, waveSpawned = 0, points = 500, reserveAmmo = 150,
    lastBonus = 0;
float waveBreak = 5, spawnWait = 0, navWait = 0, sinceHurt = 0, instaKill = 0,
      doublePoints = 0, bonusTime = 0, healthRegen = 0;
constexpr int NAV_SIZE = 51;
constexpr float NAV_CELL = .75f;
std::array<std::vector<int>, NAV_SIZE * NAV_SIZE> navCells;
std::vector<std::pair<int, int>> ladderLinks;
int navCell(float value) {
  return std::max(0, std::min(NAV_SIZE - 1, int(std::round(value / NAV_CELL)) +
                                                NAV_SIZE / 2));
}
int nearestZombieNode(V p) {
  int best = -1;
  float cost = 1e9f;
  for (size_t i = 0; i < zombieNav.size(); i++) {
    V d = zombieNav[i].p - p;
    float c = d.x * d.x + d.z * d.z + 4 * d.y * d.y;
    if (c < cost) {
      cost = c;
      best = int(i);
    }
  }
  return best;
}
void buildZombieNavigation() {
  if (!zombieNav.empty())
    return;
  for (auto &cell : navCells)
    cell.clear();
  for (int x = 0; x < NAV_SIZE; x++)
    for (int z = 0; z < NAV_SIZE; z++) {
      V p{(x - NAV_SIZE / 2) * NAV_CELL, 1.65f, (z - NAV_SIZE / 2) * NAV_CELL};
      std::vector<float> heights{0};
      for (const auto &b : arena)
        if (b.solid && b.hi.y > 0 && b.hi.y <= 9.01f && p.x >= b.lo.x &&
            p.x <= b.hi.x && p.z >= b.lo.z && p.z <= b.hi.z)
          heights.push_back(b.hi.y);
      for (const auto &r : ramps)
        if (onRamp(r, p))
          heights.push_back(rampHeight(r, p));
      std::sort(heights.begin(), heights.end());
      float last = -100;
      for (float h : heights) {
        if (h - last < .08f)
          continue;
        last = h;
        p.y = h + 1.65f;
        if (collide(p))
          continue;
        navCells[x * NAV_SIZE + z].push_back(int(zombieNav.size()));
        zombieNav.push_back({p, {}, {}, -1});
      }
    }
  auto connect = [&](int a, int b, bool ladder = false) {
    zombieNav[a].next.push_back({b, ladder});
    zombieNav[b].previous.push_back(a);
  };
  for (size_t i = 0; i < zombieNav.size(); i++) {
    V p = zombieNav[i].p;
    int x = navCell(p.x), z = navCell(p.z);
    for (int dx = -1; dx <= 1; dx++)
      for (int dz = -1; dz <= 1; dz++) {
        if ((dx == 0 && dz == 0) || x + dx < 0 || x + dx >= NAV_SIZE ||
            z + dz < 0 || z + dz >= NAV_SIZE)
          continue;
        for (int id : navCells[(x + dx) * NAV_SIZE + z + dz]) {
          V q = zombieNav[id].p;
          float rise = q.y - p.y;
          if (rise > .86f || rise < -4.f)
            continue;
          V probe = p;
          for (int step = 0; step < 4; step++)
            move(probe, (q.x - p.x) / 4, (q.z - p.z) / 4);
          if (std::hypot(probe.x - q.x, probe.z - q.z) > .14f)
            continue;
          if (rise > .23f && std::abs(probe.y - q.y) > .25f)
            continue;
          connect(int(i), id);
        }
      }
  }
  for (const auto &l : ladders) {
    int a = nearestZombieNode(l.base + V{0, 1.65f, 0}),
        b = nearestZombieNode(l.landing + V{0, 1.65f, 0});
    if (a >= 0 && b >= 0) {
      connect(a, b, true);
      connect(b, a, true);
      ladderLinks.push_back({a, b});
    }
  }
}
void updateZombieNavigation() {
  for (auto &n : zombieNav)
    n.distance = -1;
  int target = nearestZombieNode(player);
  if (target < 0)
    return;
  std::vector<int> queue{target};
  zombieNav[target].distance = 0;
  for (size_t i = 0; i < queue.size(); i++)
    for (int id : zombieNav[queue[i]].previous)
      if (zombieNav[id].distance < 0) {
        zombieNav[id].distance = zombieNav[queue[i]].distance + 1;
        queue.push_back(id);
      }
}
int zombiesLeft() {
  int count = waveTotal - waveSpawned;
  for (const auto &z : zombies)
    if (z.hp > 0)
      count++;
  return count;
}
void bonus(int type) {
  lastBonus = type;
  bonusTime = 2.5f;
  if (type == 1) {
    ammo = 30;
    reserveAmmo = 210;
    reloadTime = 0;
    sound(600, .2f);
  }
  if (type == 2) {
    instaKill = 20;
    sound(160, .25f);
  }
  if (type == 3) {
    doublePoints = 25;
    sound(800, .15f);
  }
}
V ammoStation() { return {1.6f, 1.65f, 14.f}; }
bool nearAmmo() {
  V d = player - ammoStation();
  return length(d) < 2.3f;
}
void buyAmmo() {
  if (gameMode != 1 || !playing || !nearAmmo() || points < 500 ||
      reserveAmmo >= 210)
    return;
  points -= 500;
  bonus(1);
}
void resetZombies() {
  zombies.clear();
  drops.clear();
  wave = waveTotal = waveSpawned = 0;
  points = 500;
  reserveAmmo = 150;
  waveBreak = 5;
  spawnWait = navWait = sinceHurt = instaKill = doublePoints = bonusTime =
      healthRegen = 0;
  lastBonus = 0;
  if (gameMode == 1) {
    buildZombieNavigation();
    updateZombieNavigation();
  }
}
void startZombieWave() {
  wave++;
  waveTotal = std::min(200, 6 + wave * 2 + wave * wave / 3);
  waveSpawned = 0;
  waveBreak = 0;
  spawnWait = 0;
  zombies.clear();
  health = 100;
  sinceHurt = 0;
  sound(90, .45f);
}
void spawnZombie() {
  V sites[] = {{-17, 1.65f, 16}, {17, 1.65f, -17}, {-17, 1.65f, -17},
               {17, 1.65f, 17},  {-5, 1.65f, -18}, {-17, 1.65f, 5},
               {6, 1.65f, 18},   {17, 1.65f, -4},  {-8, 1.65f, 17},
               {8, 1.65f, 17},   {-8, 1.65f, 12},  {8, 1.65f, 12}};
  V spot = sites[0];
  float best = -1e9f;
  for (V p : sites) {
    if (collide(p) || length(p - player) < 7)
      continue;
    float score = -std::abs(length(p - player) - 12) + rnd() * 8;
    if (score > best) {
      best = score;
      spot = p;
    }
  }
  int node = nearestZombieNode(spot);
  if (node >= 0)
    spot = zombieNav[node].p;
  int hp = 80 + (wave - 1) * 30 + std::max(0, wave - 5) * 25;
  zombies.push_back({spot, hp, .5f, rnd() * PI, node, -1, false});
  waveSpawned++;
}
void hurtZombie(int id, int damage, bool head) {
  auto &z = zombies[id];
  z.hp -= damage;
  hitTime = .18f;
  int multiplier = doublePoints > 0 ? 2 : 1;
  points += 10 * multiplier;
  if (z.hp <= 0) {
    kills++;
    points += (head ? 100 : 60) * multiplier;
    sound(480, .08f);
    if (drops.size() < 4 && rnd() < .18f)
      drops.push_back({z.p, int(rnd() * 3) + 1, 22});
  }
}
void updateZombies(float dt) {
  sinceHurt += dt;
  instaKill = std::max(0.f, instaKill - dt);
  doublePoints = std::max(0.f, doublePoints - dt);
  bonusTime = std::max(0.f, bonusTime - dt);
  if (sinceHurt > 5 && health < 100) {
    healthRegen += dt * 18;
    int heal = int(healthRegen);
    healthRegen -= heal;
    health = std::min(100, health + heal);
  } else
    healthRegen = 0;
  for (auto &d : drops) {
    d.life -= dt;
    if (d.life > 0 && length(player - d.p) < 1.4f) {
      bonus(d.type);
      d.life = 0;
    }
  }
  drops.erase(std::remove_if(drops.begin(), drops.end(),
                             [](const Drop &d) { return d.life <= 0; }),
              drops.end());
  if (waveBreak > 0) {
    waveBreak -= dt;
    if (waveBreak <= 0)
      startZombieWave();
    return;
  }
  if (zombiesLeft() == 0 && wave > 0) {
    waveBreak = 9;
    health = 100;
    return;
  }
  spawnWait -= dt;
  int active = 0;
  for (auto &z : zombies)
    if (z.hp > 0)
      active++;
  if (waveSpawned < waveTotal && active < 24 && spawnWait <= 0) {
    spawnZombie();
    spawnWait = std::max(.32f, 1.8f - wave * .13f);
  }
  navWait -= dt;
  if (navWait <= 0) {
    updateZombieNavigation();
    navWait = .6f;
  }
  for (size_t i = 0; i < zombies.size(); i++) {
    auto &z = zombies[i];
    if (z.hp <= 0)
      continue;
    V delta = player - z.p;
    float distance = length(delta);
    V dir = delta * (1 / std::max(distance, .01f));
    z.blocked = std::max(0.f, z.blocked - dt);
    bool direct = z.target < 0 && !z.climbing && z.blocked <= 0 &&
                  std::abs(delta.y) < .5f &&
                  wallDistance(z.p, dir) > distance - .3f;
    z.gait += dt * (3.6f + wave * .2f);
    z.attack -= dt;
    float speed = std::min(3.6f, .95f + wave * .17f) + (i % 3) * .07f;
    if (direct) {
      V before = z.p;
      move(z.p, dir.x * speed * dt, dir.z * speed * dt);
      if (length(z.p - before) < speed * dt * .25f && distance > 1.2f)
        z.blocked = 1;
      z.target = -1;
      z.climbing = false;
    } else {
      if (z.target < 0 ||
          length(zombieNav[z.target].p - z.p) < (z.climbing ? .025f : .22f)) {
        z.node = nearestZombieNode(z.p);
        z.target = -1;
        z.climbing = false;
        if (z.node >= 0) {
          int best = zombieNav[z.node].distance;
          for (auto e : zombieNav[z.node].next)
            if (zombieNav[e.to].distance >= 0 &&
                (best < 0 || zombieNav[e.to].distance < best)) {
              best = zombieNav[e.to].distance;
              z.target = e.to;
              z.climbing = e.ladder;
            }
        }
      }
      if (z.target >= 0) {
        V d = zombieNav[z.target].p - z.p;
        if (z.climbing) {
          float l = length(d);
          z.p = z.p + d * (std::min(l, dt * 2.5f) / std::max(.001f, l));
        } else {
          float l = std::hypot(d.x, d.z);
          if (l > .01f)
            move(z.p, d.x / l * speed * dt, d.z / l * speed * dt);
        }
      }
    }
    if (!z.climbing) {
      float floor = supportBelow(z.p);
      if (z.p.y > floor)
        z.p.y = std::max(floor, z.p.y - dt * 5);
    }
    // Gentle separation keeps the horde from collapsing into a single body.
    for (size_t j = 0; j < i; j++)
      if (zombies[j].hp > 0) {
        V d = z.p - zombies[j].p;
        float l = std::hypot(d.x, d.z);
        if (l > .01f && l < .48f && std::abs(d.y) < .6f)
          move(z.p, d.x / l * dt * .45f, d.z / l * dt * .45f);
      }
    if (length(player - z.p) < 1.15f && z.attack <= 0 &&
        wallDistance(z.p, normal(player - z.p)) > length(player - z.p) - .2f) {
      z.attack = 1.1f;
      health = std::max(0, health - 25);
      sinceHurt = 0;
      hurt = .3f;
      sound(55, .12f);
      if (health == 0) {
        sessionEnded = true;
        playing = false;
        deaths = 1;
        fire = ads = false;
        SDL_SetRelativeMouseMode(SDL_FALSE);
        sound(55, .6f);
        break;
      }
    }
  }
}
