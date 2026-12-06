#ifndef ERIM_RULES_H
#define ERIM_RULES_H
#include <stdbool.h>

typedef struct {
  int max_health, magazine, initial_points, initial_reserve, max_reserve;
  int ammo_price, active_limit, max_drops, melee_damage;
  float match_seconds, reload_seconds, shot_seconds, prep_seconds;
  float between_seconds, drop_chance, drop_lifetime, instant_seconds;
  float double_seconds, notice_seconds, melee_seconds, regen_delay, regen_rate;
} GameRules;
typedef struct {
  int count, health;
  float speed, spawn_interval;
} WaveRules;
typedef struct {
  int ammo, reserve;
  float instant, twice, sound, duration;
} PickupRules;
extern GameRules rules;

void rulesInit(void);
void rulesShutdown(void);
WaveRules rulesWave(int round);
int rulesDamage(int mode, bool headshot, bool instant);
int rulesHitPoints(bool headshot, bool killed, bool twice);
PickupRules rulesPickup(int kind);
bool rulesCanBuyAmmo(int points, int reserve, bool nearby, bool playing);
#endif
