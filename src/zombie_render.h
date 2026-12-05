#pragma once

void actorBox(V origin, V at, V size, float yaw, Color color) {
  auto t = [&](V p) {
    return origin + V{p.x * std::cos(yaw) + p.z * std::sin(yaw), p.y,
                      p.z * std::cos(yaw) - p.x * std::sin(yaw)};
  };
  float x = at.x - size.x / 2, X = at.x + size.x / 2, y = at.y,
        Y = at.y + size.y, z = at.z - size.z / 2, Z = at.z + size.z / 2;
  color = haze(color, origin);
  face(t({x, Y, z}), t({X, Y, z}), t({X, Y, Z}), t({x, Y, Z}),
       rgb(color, 1.13f));
  face(t({x, y, z}), t({X, y, z}), t({X, Y, z}), t({x, Y, z}),
       rgb(color, .75f));
  face(t({x, y, Z}), t({X, y, Z}), t({X, Y, Z}), t({x, Y, Z}), rgb(color));
  face(t({x, y, z}), t({x, y, Z}), t({x, Y, Z}), t({x, Y, z}), rgb(color, .8f));
  face(t({X, y, z}), t({X, y, Z}), t({X, Y, Z}), t({X, Y, z}), rgb(color, .9f));
}
void drawZombie(const Zombie &z, int variant) {
  V floor = z.p - V{0, 1.65f, 0};
  float a = std::atan2(player.x - z.p.x, player.z - z.p.z);
  Color skin = variant % 2 ? Color{137, 148, 105} : Color{162, 165, 127};
  Color shirt = variant % 3 == 0 ? Color{91, 100, 84}
                                 : (variant % 3 == 1 ? Color{104, 78, 63}
                                                     : Color{69, 88, 96});
  auto part = [&](V p, V size, Color c) { actorBox(floor, p, size, a, c); };
  float limp = std::sin(z.gait) * .14f, lean = std::sin(z.gait * .5f) * .025f;
  part({-.16f, .05f, limp}, {.23f, .66f, .28f}, {56, 60, 49});
  part({.16f, .05f, -limp}, {.23f, .66f, .28f}, {50, 56, 46});
  part({-.16f, .02f, limp + .06f}, {.25f, .12f, .35f}, {37, 40, 34});
  part({.16f, .02f, -limp + .06f}, {.25f, .12f, .35f}, {37, 40, 34});
  part({0, .7f, .025f}, {.64f, .67f, .38f}, shirt);
  part({0, 1.26f, .07f}, {.57f, .16f, .36f}, shirt);
  part({-.12f, .77f, .223f}, {.15f, .21f, .03f}, {109, 55, 41});
  part({.2f, 1.13f, .226f}, {.12f, .09f, .03f}, skin);
  part({0, 1.37f, .1f}, {.2f, .13f, .2f}, skin);
  part({lean, 1.47f, .14f}, {.43f, .39f, .41f}, skin);
  part({lean, 1.78f, .12f}, {.45f, .1f, .41f}, {61, 63, 49});
  // Reaching arms, torn sleeves, hands, and individually blocked fingers.
  for (float side : {-1.f, 1.f}) {
    part({side * .39f, 1.1f, .15f}, {.21f, .22f, .4f}, shirt);
    part({side * .39f, 1.08f, .45f}, {.16f, .16f, .3f}, skin);
    part({side * .39f, 1.055f, .66f}, {.19f, .19f, .19f}, skin);
    for (int i = 0; i < 3; i++)
      part({side * .39f - .06f + i * .055f, 1.02f, .78f}, {.035f, .12f, .09f},
           skin);
  }
  part({-.105f + lean, 1.68f, .352f}, {.09f, .055f, .016f}, {226, 176, 70});
  part({.105f + lean, 1.68f, .352f}, {.09f, .055f, .016f}, {226, 176, 70});
  part({lean, 1.54f, .354f}, {.19f, .07f, .022f}, {61, 54, 39});
  part({lean + .03f, 1.57f, .37f}, {.09f, .025f, .012f}, {191, 180, 145});
}
void drawZombieItems() {
  // A visible ammo cache near the spawn lane. Use E within reach.
  V p = ammoStation();
  float floor = p.y - 1.65f;
  cuboid({p.x, floor, p.z}, .9f, .6f, .65f, {65, 83, 57});
  cuboid({p.x, floor + .6f, p.z}, .98f, .08f, .73f, {102, 119, 73});
  for (float x : {-.27f, .27f})
    cuboid({p.x + x, floor + .05f, p.z}, .055f, .59f, .69f, {159, 148, 93});
  for (int i = 0; i < 3; i++)
    cuboid({p.x - .18f + i * .17f, floor + .25f, p.z + .331f}, .07f, .2f, .018f,
           {220, 194, 110});
  for (const auto &d : drops) {
    float y = d.p.y - .5f + std::sin(clockTime * 3) * .12f;
    Color glow{119, 218, 83};
    cuboid({d.p.x, y, d.p.z}, .43f, .43f, .43f, {54, 91, 44});
    cuboid({d.p.x, y + .43f, d.p.z}, .49f, .05f, .49f, glow);
    if (d.type == 1)
      for (int i = 0; i < 3; i++)
        cuboid({d.p.x - .13f + i * .13f, y + .1f, d.p.z + .225f}, .065f, .25f,
               .025f, glow);
    else if (d.type == 2) {
      cuboid({d.p.x, y + .19f, d.p.z + .23f}, .23f, .2f, .035f, glow);
      cuboid({d.p.x, y + .08f, d.p.z + .23f}, .13f, .13f, .035f, glow);
    } else {
      cuboid({d.p.x - .08f, y + .1f, d.p.z + .23f}, .07f, .25f, .035f, glow);
      cuboid({d.p.x + .08f, y + .1f, d.p.z + .23f}, .07f, .25f, .035f, glow);
    }
  }
}
