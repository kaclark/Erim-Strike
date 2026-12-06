#pragma once

static V actorTransform(V origin, float yaw, V p) {
  return v_add(origin, (V){p.x * cosf(yaw) + p.z * sinf(yaw), p.y,
                           p.z * cosf(yaw) - p.x * sinf(yaw)});
}
void actorBox(V origin, V at, V size, float yaw, Color color) {
  float x = at.x - size.x / 2, X = at.x + size.x / 2, y = at.y,
        Y = at.y + size.y, z = at.z - size.z / 2, Z = at.z + size.z / 2;
  color = haze(color, origin);
  face(actorTransform(origin, yaw, (V){x, Y, z}),
       actorTransform(origin, yaw, (V){X, Y, z}),
       actorTransform(origin, yaw, (V){X, Y, Z}),
       actorTransform(origin, yaw, (V){x, Y, Z}), rgb(color, 1.13f), false);
  face(actorTransform(origin, yaw, (V){x, y, z}),
       actorTransform(origin, yaw, (V){X, y, z}),
       actorTransform(origin, yaw, (V){X, Y, z}),
       actorTransform(origin, yaw, (V){x, Y, z}), rgb(color, .75f), false);
  face(actorTransform(origin, yaw, (V){x, y, Z}),
       actorTransform(origin, yaw, (V){X, y, Z}),
       actorTransform(origin, yaw, (V){X, Y, Z}),
       actorTransform(origin, yaw, (V){x, Y, Z}), rgb(color, 1), false);
  face(actorTransform(origin, yaw, (V){x, y, z}),
       actorTransform(origin, yaw, (V){x, y, Z}),
       actorTransform(origin, yaw, (V){x, Y, Z}),
       actorTransform(origin, yaw, (V){x, Y, z}), rgb(color, .8f), false);
  face(actorTransform(origin, yaw, (V){X, y, z}),
       actorTransform(origin, yaw, (V){X, y, Z}),
       actorTransform(origin, yaw, (V){X, Y, Z}),
       actorTransform(origin, yaw, (V){X, Y, z}), rgb(color, .9f), false);
}
static void zombiePart(V floor, float a, V p, V size, Color c) {
  actorBox(floor, p, size, a, c);
}
void drawZombie(const Zombie *z, int variant) {
  V floor = v_sub(z->p, (V){0, 1.65f, 0});
  float a = atan2f(player.x - z->p.x, player.z - z->p.z);
  Color skin = variant % 2 ? (Color){137, 148, 105} : (Color){162, 165, 127};
  Color shirt = variant % 3 == 0 ? (Color){91, 100, 84}
                                 : (variant % 3 == 1 ? (Color){104, 78, 63}
                                                     : (Color){69, 88, 96});
  float limp = sinf(z->gait) * .14f, lean = sinf(z->gait * .5f) * .025f;
  zombiePart(floor, a, (V){-.16f, .05f, limp}, (V){.23f, .66f, .28f},
             (Color){56, 60, 49});
  zombiePart(floor, a, (V){.16f, .05f, -limp}, (V){.23f, .66f, .28f},
             (Color){50, 56, 46});
  zombiePart(floor, a, (V){-.16f, .02f, limp + .06f}, (V){.25f, .12f, .35f},
             (Color){37, 40, 34});
  zombiePart(floor, a, (V){.16f, .02f, -limp + .06f}, (V){.25f, .12f, .35f},
             (Color){37, 40, 34});
  zombiePart(floor, a, (V){0, .7f, .025f}, (V){.64f, .67f, .38f}, shirt);
  zombiePart(floor, a, (V){0, 1.26f, .07f}, (V){.57f, .16f, .36f}, shirt);
  zombiePart(floor, a, (V){-.12f, .77f, .223f}, (V){.15f, .21f, .03f},
             (Color){109, 55, 41});
  zombiePart(floor, a, (V){.2f, 1.13f, .226f}, (V){.12f, .09f, .03f}, skin);
  zombiePart(floor, a, (V){0, 1.37f, .1f}, (V){.2f, .13f, .2f}, skin);
  zombiePart(floor, a, (V){lean, 1.47f, .14f}, (V){.43f, .39f, .41f}, skin);
  zombiePart(floor, a, (V){lean, 1.78f, .12f}, (V){.45f, .1f, .41f},
             (Color){61, 63, 49});
  // Reaching arms, torn sleeves, hands, and individually blocked fingers.
  {
    float side_values[] = {-1.f, 1.f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];

      zombiePart(floor, a, (V){side * .39f, 1.1f, .15f}, (V){.21f, .22f, .4f},
                 shirt);
      zombiePart(floor, a, (V){side * .39f, 1.08f, .45f}, (V){.16f, .16f, .3f},
                 skin);
      zombiePart(floor, a, (V){side * .39f, 1.055f, .66f},
                 (V){.19f, .19f, .19f}, skin);
      for (int i = 0; i < 3; i++)
        zombiePart(floor, a, (V){side * .39f - .06f + i * .055f, 1.02f, .78f},
                   (V){.035f, .12f, .09f}, skin);
    }
  }
  zombiePart(floor, a, (V){-.105f + lean, 1.68f, .352f},
             (V){.09f, .055f, .016f}, (Color){226, 176, 70});
  zombiePart(floor, a, (V){.105f + lean, 1.68f, .352f}, (V){.09f, .055f, .016f},
             (Color){226, 176, 70});
  zombiePart(floor, a, (V){lean, 1.54f, .354f}, (V){.19f, .07f, .022f},
             (Color){61, 54, 39});
  zombiePart(floor, a, (V){lean + .03f, 1.57f, .37f}, (V){.09f, .025f, .012f},
             (Color){191, 180, 145});
}
void drawZombieItems(void) {
  // A visible ammo cache near the spawn lane. Use E within reach.
  V p = ammoStation();
  float floor = p.y - 1.65f;
  cuboid((V){p.x, floor, p.z}, .9f, .6f, .65f, (Color){65, 83, 57}, false);
  cuboid((V){p.x, floor + .6f, p.z}, .98f, .08f, .73f, (Color){102, 119, 73},
         false);
  {
    float x_values[] = {-.27f, .27f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];
      cuboid((V){p.x + x, floor + .05f, p.z}, .055f, .59f, .69f,
             (Color){159, 148, 93}, false);
    }
  }
  for (int i = 0; i < 3; i++)
    cuboid((V){p.x - .18f + i * .17f, floor + .25f, p.z + .331f}, .07f, .2f,
           .018f, (Color){220, 194, 110}, false);
  for (size_t d_index = 0; d_index < drops.count; ++d_index) {
    Drop *d = &drops.data[d_index];

    float y = d->p.y - .5f + sinf(clockTime * 3) * .12f;
    Color glow = (Color){119, 218, 83};
    cuboid((V){d->p.x, y, d->p.z}, .43f, .43f, .43f, (Color){54, 91, 44},
           false);
    cuboid((V){d->p.x, y + .43f, d->p.z}, .49f, .05f, .49f, glow, false);
    if (d->type == 1)
      for (int i = 0; i < 3; i++)
        cuboid((V){d->p.x - .13f + i * .13f, y + .1f, d->p.z + .225f}, .065f,
               .25f, .025f, glow, false);
    else if (d->type == 2) {
      cuboid((V){d->p.x, y + .19f, d->p.z + .23f}, .23f, .2f, .035f, glow,
             false);
      cuboid((V){d->p.x, y + .08f, d->p.z + .23f}, .13f, .13f, .035f, glow,
             false);
    } else {
      cuboid((V){d->p.x - .08f, y + .1f, d->p.z + .23f}, .07f, .25f, .035f,
             glow, false);
      cuboid((V){d->p.x + .08f, y + .1f, d->p.z + .23f}, .07f, .25f, .035f,
             glow, false);
    }
  }
}
