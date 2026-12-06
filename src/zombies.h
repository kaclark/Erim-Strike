#pragma once

typedef struct {
  V p;
  int hp;
  float attack, gait;
  int node, target;
  bool climbing;
  float blocked;
} Zombie;
ARRAY_TYPE(ZombieArray, Zombie);
typedef struct {
  int to;
  bool ladder;
} NavEdge;
ARRAY_TYPE(NavEdgeArray, NavEdge);
typedef struct {
  V p;
  NavEdgeArray next;
  IntArray previous;
  int distance;
} ZombieNode;
ARRAY_TYPE(ZombieNodeArray, ZombieNode);
typedef struct {
  V p;
  int type;
  float life;
} Drop;
ARRAY_TYPE(DropArray, Drop);
ZombieArray zombies;
ZombieNodeArray zombieNav;
DropArray drops;
WaveRules activeWave;
int wave = 0, waveTotal = 0, waveSpawned = 0, points = 500, reserveAmmo = 150,
    lastBonus = 0;
float waveBreak = 5, spawnWait = 0, navWait = 0, sinceHurt = 0, instaKill = 0,
      doublePoints = 0, bonusTime = 0, healthRegen = 0;
enum { NAV_SIZE = 51 };
#define NAV_CELL .75f
IntArray navCells[NAV_SIZE * NAV_SIZE];

int navCell(float value) {
  return MAX(0,
             MIN(NAV_SIZE - 1, (int)(roundf(value / NAV_CELL)) + NAV_SIZE / 2));
}
int nearestZombieNode(V p) {
  int best = -1;
  float cost = 1e9f;
  for (size_t i = 0; i < zombieNav.count; i++) {
    V d = v_sub(zombieNav.data[i].p, p);
    float c = d.x * d.x + d.z * d.z + 4 * d.y * d.y;
    if (c < cost) {
      cost = c;
      best = (int)(i);
    }
  }
  return best;
}
static int compareFloats(const void *a, const void *b) {
  float x = *(const float *)a, y = *(const float *)b;
  return (x > y) - (x < y);
}
static void connectNodes(int a, int b, bool ladder) {
  PUSH(zombieNav.data[a].next, ((NavEdge){b, ladder}));
  PUSH(zombieNav.data[b].previous, a);
}
void buildZombieNavigation(void) {
  if (zombieNav.count != 0)
    return;
  for (size_t cell_index = 0; cell_index < ARRAY_COUNT(navCells);
       ++cell_index) {
    IntArray *cell = &navCells[cell_index];
    cell->count = 0;
  }
  for (int x = 0; x < NAV_SIZE; x++)
    for (int z = 0; z < NAV_SIZE; z++) {
      V p = (V){(x - NAV_SIZE / 2) * NAV_CELL, 1.65f,
                (z - NAV_SIZE / 2) * NAV_CELL};
      FloatArray heights = {0};
      PUSH(heights, 0);
      for (size_t b_index = 0; b_index < arena.count; ++b_index) {
        Box *b = &arena.data[b_index];
        if (b->solid && b->hi.y > 0 && b->hi.y <= 9.01f && p.x >= b->lo.x &&
            p.x <= b->hi.x && p.z >= b->lo.z && p.z <= b->hi.z)
          PUSH(heights, b->hi.y);
      }
      for (size_t r_index = 0; r_index < ramps.count; ++r_index) {
        Ramp *r = &ramps.data[r_index];
        if (onRamp(r, p))
          PUSH(heights, rampHeight(r, p));
      }
      qsort(heights.data, heights.count, sizeof *heights.data, compareFloats);
      float last = -100;
      for (size_t h_index = 0; h_index < heights.count; ++h_index) {
        float h = heights.data[h_index];

        if (h - last < .08f)
          continue;
        last = h;
        p.y = h + 1.65f;
        if (collide(p))
          continue;
        PUSH(navCells[x * NAV_SIZE + z], (int)(zombieNav.count));
        PUSH(zombieNav, (ZombieNode){p, {0}, {0}, -1});
      }
      free(heights.data);
    }
  for (size_t i = 0; i < zombieNav.count; i++) {
    V p = zombieNav.data[i].p;
    int x = navCell(p.x), z = navCell(p.z);
    for (int dx = -1; dx <= 1; dx++)
      for (int dz = -1; dz <= 1; dz++) {
        if ((dx == 0 && dz == 0) || x + dx < 0 || x + dx >= NAV_SIZE ||
            z + dz < 0 || z + dz >= NAV_SIZE)
          continue;
        for (size_t id_index = 0;
             id_index < (navCells[(x + dx) * NAV_SIZE + z + dz]).count;
             ++id_index) {
          int id = (navCells[(x + dx) * NAV_SIZE + z + dz]).data[id_index];

          V q = zombieNav.data[id].p;
          float rise = q.y - p.y;
          if (rise > .86f || rise < -4.f)
            continue;
          V probe = p;
          for (int step = 0; step < 4; step++)
            move(&probe, (q.x - p.x) / 4, (q.z - p.z) / 4);
          if (hypotf(probe.x - q.x, probe.z - q.z) > .14f)
            continue;
          if (rise > .23f && fabsf(probe.y - q.y) > .25f)
            continue;
          connectNodes((int)(i), id, false);
        }
      }
  }
  for (size_t l_index = 0; l_index < ladders.count; ++l_index) {
    Ladder *l = &ladders.data[l_index];

    int a = nearestZombieNode(v_add(l->base, (V){0, 1.65f, 0})),
        b = nearestZombieNode(v_add(l->landing, (V){0, 1.65f, 0}));
    if (a >= 0 && b >= 0) {
      connectNodes(a, b, true);
      connectNodes(b, a, true);
    }
  }
}
void updateZombieNavigation(void) {
  for (size_t n_index = 0; n_index < zombieNav.count; ++n_index) {
    ZombieNode *n = &zombieNav.data[n_index];
    n->distance = -1;
  }
  int target = nearestZombieNode(player);
  if (target < 0)
    return;
  IntArray queue = {0};
  PUSH(queue, target);
  zombieNav.data[target].distance = 0;
  for (size_t i = 0; i < queue.count; i++)
    for (size_t id_index = 0;
         id_index < (zombieNav.data[queue.data[i]].previous).count;
         ++id_index) {
      int id = (zombieNav.data[queue.data[i]].previous).data[id_index];
      if (zombieNav.data[id].distance < 0) {
        zombieNav.data[id].distance =
            zombieNav.data[queue.data[i]].distance + 1;
        PUSH(queue, id);
      }
    }
  free(queue.data);
}
int zombiesLeft(void) {
  int count = waveTotal - waveSpawned;
  for (size_t z_index = 0; z_index < zombies.count; ++z_index) {
    Zombie *z = &zombies.data[z_index];
    if (z->hp > 0)
      count++;
  }
  return count;
}
void bonus(int type) {
  PickupRules pickup = rulesPickup(type);
  lastBonus = type;
  bonusTime = rules.notice_seconds;
  if (type == 1) {
    ammo = pickup.ammo;
    reserveAmmo = pickup.reserve;
    reloadTime = 0;
  }
  if (pickup.instant > 0)
    instaKill = pickup.instant;
  if (pickup.twice > 0)
    doublePoints = pickup.twice;
  sound(pickup.sound, pickup.duration);
}
V ammoStation(void) { return (V){1.6f, 1.65f, 14.f}; }
bool nearAmmo(void) {
  V d = v_sub(player, ammoStation());
  return length(d) < 2.3f;
}
void buyAmmo(void) {
  if (gameMode != 1 ||
      !rulesCanBuyAmmo(points, reserveAmmo, nearAmmo(), playing))
    return;
  points -= rules.ammo_price;
  bonus(1);
}
void resetZombies(void) {
  (zombies.count = 0);
  (drops.count = 0);
  wave = waveTotal = waveSpawned = 0;
  points = rules.initial_points;
  reserveAmmo = rules.initial_reserve;
  waveBreak = rules.prep_seconds;
  spawnWait = navWait = sinceHurt = instaKill = doublePoints = bonusTime =
      healthRegen = 0;
  lastBonus = 0;
  if (gameMode == 1) {
    buildZombieNavigation();
    updateZombieNavigation();
  }
}
void startZombieWave(void) {
  wave++;
  activeWave = rulesWave(wave);
  waveTotal = activeWave.count;
  waveSpawned = 0;
  waveBreak = 0;
  spawnWait = 0;
  (zombies.count = 0);
  health = rules.max_health;
  sinceHurt = 0;
  sound(90, .45f);
}
void spawnZombie(void) {
  V sites[] = {(V){-17, 1.65f, 16}, (V){17, 1.65f, -17}, (V){-17, 1.65f, -17},
               (V){17, 1.65f, 17},  (V){-5, 1.65f, -18}, (V){-17, 1.65f, 5},
               (V){6, 1.65f, 18},   (V){17, 1.65f, -4},  (V){-8, 1.65f, 17},
               (V){8, 1.65f, 17},   (V){-8, 1.65f, 12},  (V){8, 1.65f, 12}};
  V spot = sites[0];
  float best = -1e9f;
  for (size_t p_index = 0; p_index < ARRAY_COUNT(sites); ++p_index) {
    V p = sites[p_index];

    if (collide(p) || length(v_sub(p, player)) < 7)
      continue;
    float score = -fabsf(length(v_sub(p, player)) - 12) + rnd() * 8;
    if (score > best) {
      best = score;
      spot = p;
    }
  }
  int node = nearestZombieNode(spot);
  if (node >= 0)
    spot = zombieNav.data[node].p;
  int hp = activeWave.health;
  PUSH(zombies, (Zombie){spot, hp, .5f, rnd() * PI, node, -1, false, 0});
  waveSpawned++;
}
void hurtZombie(int id, int damage, bool head) {
  Zombie *z = &(zombies.data[id]);
  z->hp -= damage;
  hitTime = .18f;
  points += rulesHitPoints(head, z->hp <= 0, doublePoints > 0);
  if (z->hp <= 0) {
    kills++;
    sound(480, .08f);
    if (drops.count < (size_t)rules.max_drops && rnd() < rules.drop_chance)
      PUSH(drops, (Drop){z->p, (int)(rnd() * 3) + 1, rules.drop_lifetime});
  }
}
void updateZombies(float dt) {
  sinceHurt += dt;
  instaKill = MAX(0.f, instaKill - dt);
  doublePoints = MAX(0.f, doublePoints - dt);
  bonusTime = MAX(0.f, bonusTime - dt);
  if (sinceHurt > rules.regen_delay && health < rules.max_health) {
    healthRegen += dt * rules.regen_rate;
    int heal = (int)(healthRegen);
    healthRegen -= heal;
    health = MIN(rules.max_health, health + heal);
  } else
    healthRegen = 0;
  for (size_t d_index = 0; d_index < drops.count; ++d_index) {
    Drop *d = &drops.data[d_index];

    d->life -= dt;
    if (d->life > 0 && length(v_sub(player, d->p)) < 1.4f) {
      bonus(d->type);
      d->life = 0;
    }
  }
  size_t live = 0;
  for (size_t i = 0; i < drops.count; i++)
    if (drops.data[i].life > 0)
      drops.data[live++] = drops.data[i];
  drops.count = live;
  if (waveBreak > 0) {
    waveBreak -= dt;
    if (waveBreak <= 0)
      startZombieWave();
    return;
  }
  if (zombiesLeft() == 0 && wave > 0) {
    waveBreak = rules.between_seconds;
    health = rules.max_health;
    return;
  }
  spawnWait -= dt;
  int active = 0;
  for (size_t z_index = 0; z_index < zombies.count; ++z_index) {
    Zombie *z = &zombies.data[z_index];
    if (z->hp > 0)
      active++;
  }
  if (waveSpawned < waveTotal && active < rules.active_limit &&
      spawnWait <= 0) {
    spawnZombie();
    spawnWait = activeWave.spawn_interval;
  }
  navWait -= dt;
  if (navWait <= 0) {
    updateZombieNavigation();
    navWait = .6f;
  }
  for (size_t i = 0; i < zombies.count; i++) {
    Zombie *z = &(zombies.data[i]);
    if (z->hp <= 0)
      continue;
    V delta = v_sub(player, z->p);
    float distance = length(delta);
    V dir = v_scale(delta, (1 / MAX(distance, .01f)));
    z->blocked = MAX(0.f, z->blocked - dt);
    bool direct = z->target < 0 && !z->climbing && z->blocked <= 0 &&
                  fabsf(delta.y) < .5f &&
                  wallDistance(z->p, dir) > distance - .3f;
    z->gait += dt * (3.6f + wave * .2f);
    z->attack -= dt;
    float speed = activeWave.speed + (i % 3) * .07f;
    if (direct) {
      V before = z->p;
      move(&(z->p), dir.x * speed * dt, dir.z * speed * dt);
      if (length(v_sub(z->p, before)) < speed * dt * .25f && distance > 1.2f)
        z->blocked = 1;
      z->target = -1;
      z->climbing = false;
    } else {
      if (z->target < 0 || length(v_sub(zombieNav.data[z->target].p, z->p)) <
                               (z->climbing ? .025f : .22f)) {
        z->node = nearestZombieNode(z->p);
        z->target = -1;
        z->climbing = false;
        if (z->node >= 0) {
          int best = zombieNav.data[z->node].distance;
          for (size_t e_index = 0;
               e_index < (zombieNav.data[z->node].next).count; ++e_index) {
            NavEdge e = (zombieNav.data[z->node].next).data[e_index];
            if (zombieNav.data[e.to].distance >= 0 &&
                (best < 0 || zombieNav.data[e.to].distance < best)) {
              best = zombieNav.data[e.to].distance;
              z->target = e.to;
              z->climbing = e.ladder;
            }
          }
        }
      }
      if (z->target >= 0) {
        V d = v_sub(zombieNav.data[z->target].p, z->p);
        if (z->climbing) {
          float l = length(d);
          z->p = v_add(z->p, v_scale(d, (MIN(l, dt * 2.5f) / MAX(.001f, l))));
        } else {
          float l = hypotf(d.x, d.z);
          if (l > .01f)
            move(&(z->p), d.x / l * speed * dt, d.z / l * speed * dt);
        }
      }
    }
    if (!z->climbing) {
      float floor = supportBelow(z->p, .16f);
      if (z->p.y > floor)
        z->p.y = MAX(floor, z->p.y - dt * 5);
    }
    // Gentle separation keeps the horde from collapsing into a single body.
    for (size_t j = 0; j < i; j++)
      if (zombies.data[j].hp > 0) {
        V d = v_sub(z->p, zombies.data[j].p);
        float l = hypotf(d.x, d.z);
        if (l > .01f && l < .48f && fabsf(d.y) < .6f)
          move(&(z->p), d.x / l * dt * .45f, d.z / l * dt * .45f);
      }
    if (length(v_sub(player, z->p)) < 1.15f && z->attack <= 0 &&
        wallDistance(z->p, normal(v_sub(player, z->p))) >
            length(v_sub(player, z->p)) - .2f) {
      z->attack = rules.melee_seconds;
      health = MAX(0, health - rules.melee_damage);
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
