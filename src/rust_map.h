#pragma once

typedef struct {
  V a, b, c, d;
  Color color;
} SceneQuad;
ARRAY_TYPE(SceneQuadArray, SceneQuad);
typedef struct {
  float x0, x1, z0, z1, y0, y1;
} Ramp;
ARRAY_TYPE(RampArray, Ramp);
typedef struct {
  V base;
  float top;
  V landing;
} Ladder;
ARRAY_TYPE(LadderArray, Ladder);
SceneQuadArray scenery;
RampArray ramps;
LadderArray ladders;

V cross(V a, V b) {
  return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
             a.x * b.y - a.y * b.x};
}
V normal(V p) { return v_scale(p, (1 / MAX(.00001f, length(p)))); }
Color tint(Color c, float amount) {
  return (Color){(int)(c.r * amount), (int)(c.g * amount), (int)(c.b * amount)};
}
void surface(V a, V b, V c, V d, Color color) {
  V n = normal(cross(v_sub(b, a), v_sub(c, a)));
  float light = .67f + .35f * fabsf(n.y) + .13f * fabsf(n.x);
  PUSH(scenery, (SceneQuad){a, b, c, d, tint(color, light)});
}
void solidBounds(V lo, V hi) {
  PUSH(arena, (Box){lo, hi, (Color){0, 0, 0}, true, false});
}
void beam(V a, V b, float width, Color color) {
  V axis = normal(v_sub(b, a)),
    ref = fabsf(axis.y) > .98f ? (V){1, 0, 0} : (V){0, 1, 0};
  V u = v_scale(normal(cross(axis, ref)), (width / 2)),
    v = v_scale(normal(cross(axis, u)), (width / 2));
  surface(v_sub(v_sub(a, u), v), v_sub(v_add(a, u), v), v_sub(v_add(b, u), v),
          v_sub(v_sub(b, u), v), color);
  surface(v_add(v_sub(a, u), v), v_add(v_add(a, u), v), v_add(v_add(b, u), v),
          v_add(v_sub(b, u), v), color);
  surface(v_sub(v_sub(a, u), v), v_add(v_sub(a, u), v), v_add(v_sub(b, u), v),
          v_sub(v_sub(b, u), v), color);
  surface(v_sub(v_add(a, u), v), v_add(v_add(a, u), v), v_add(v_add(b, u), v),
          v_sub(v_add(b, u), v), color);
}
void pipe(V a, V b, float radius, Color color, int sides, bool capped) {
  V axis = normal(v_sub(b, a)),
    ref = fabsf(axis.y) > .98f ? (V){1, 0, 0} : (V){0, 1, 0};
  V u = normal(cross(axis, ref)), v = normal(cross(axis, u));
  for (int i = 0; i < sides; i++) {
    float t = 2 * PI * i / sides, T = 2 * PI * (i + 1) / sides;
    V p = v_scale((v_add(v_scale(u, cosf(t)), v_scale(v, sinf(t)))), radius),
      q = v_scale((v_add(v_scale(u, cosf(T)), v_scale(v, sinf(T)))), radius);
    surface(v_add(a, p), v_add(a, q), v_add(b, q), v_add(b, p), color);
    if (capped) {
      surface(a, v_add(a, p), v_add(a, q), v_add(a, q), tint(color, .9f));
      surface(b, v_add(b, p), v_add(b, q), v_add(b, q), tint(color, .9f));
    }
  }
}
void shadow(float x, float z, float w, float d, float stretch) {
  Color c = (Color){137, 119, 85};
  float y = .012f;
  surface((V){x - w / 2, y, z - d / 2}, (V){x + w / 2, y, z - d / 2},
          (V){x + w / 2 + stretch, y, z + d / 2 + stretch},
          (V){x - w / 2 + stretch, y, z + d / 2 + stretch}, c);
}
void container(float x, float z, float w, float d, Color paint, bool open) {
  const Color frame = (Color){102, 91, 68};
  float h = 2.65f;
  if (open) {
    box(x - w / 2 + .06f, 0, z, .12f, h, d, paint, true);
    box(x + w / 2 - .06f, 0, z, .12f, h, d, paint, true);
    box(x, h - .12f, z, w, .12f, d, paint, true);
  } else
    box(x, 0, z, w, h, d, paint, true);
  {
    float side_values[] = {-1.f, 1.f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];

      for (float zz = z - d / 2 + .13f; zz < z + d / 2; zz += .27f)
        box(x + side * (w / 2 + .025f), .13f, zz, .055f, h - .26f, .052f,
            tint(paint, .79f), false);
      box(x + side * w / 2, 0, z, .09f, .14f, d, frame, false);
      box(x + side * w / 2, h - .12f, z, .10f, .14f, d, frame, false);
    }
  }
  if (!open) {
    {
      float side_values[] = {-1.f, 1.f};
      for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
           ++side_index) {
        float side = side_values[side_index];

        float zz = z + side * (d / 2 + .025f);
        box(x, .08f, zz, .045f, h - .16f, .045f, frame, false);
        {
          float xx_values[] = {x - w * .3f, x + w * .3f};
          for (size_t xx_index = 0; xx_index < ARRAY_COUNT(xx_values);
               ++xx_index) {
            float xx = xx_values[xx_index];
            box(xx, .16f, zz, .035f, h - .32f, .035f, (Color){163, 155, 128},
                false);
          }
        }
        {
          float yy_values[] = {.16f, h - .16f};
          for (size_t yy_index = 0; yy_index < ARRAY_COUNT(yy_values);
               ++yy_index) {
            float yy = yy_values[yy_index];
            box(x, yy, zz, w, .06f, .06f, frame, false);
          }
        }
      }
    }
  }
  shadow(x, z, w, d, .6f);
}
void railing(float x0, float z0, float x1, float z1, float y, bool kickplate) {
  Color c = (Color){133, 114, 70};
  float distance = hypotf(x1 - x0, z1 - z0);
  int count = MAX(1, (int)(distance / 1.1f));
  for (int i = 0; i <= count; i++) {
    float t = (float)(i) / count;
    beam((V){x0 + (x1 - x0) * t, y, z0 + (z1 - z0) * t},
         (V){x0 + (x1 - x0) * t, y + .91f, z0 + (z1 - z0) * t}, .055f, c);
  }
  {
    float h_values[] = {.44f, .91f};
    for (size_t h_index = 0; h_index < ARRAY_COUNT(h_values); ++h_index) {
      float h = h_values[h_index];
      beam((V){x0, y + h, z0}, (V){x1, y + h, z1}, .05f, c);
    }
  }
  if (kickplate)
    beam((V){x0, y + .07f, z0}, (V){x1, y + .07f, z1}, .12f, tint(c, .78f));
}
void platform(float x, float y, float z, float w, float d) {
  box(x, y - .18f, z, w, .18f, d, (Color){110, 99, 76}, true);
  for (float xx = x - w / 2 + .17f; xx < x + w / 2; xx += .32f)
    box(xx, y + .004f, z, .025f, .015f, d, (Color){76, 73, 60}, false);
  for (float zz = z - d / 2 + .3f; zz < z + d / 2; zz += .6f)
    box(x, y + .006f, zz, w, .013f, .022f, (Color){141, 128, 94}, false);
}
void ramp(float x, float width, float z0, float z1, float y0, float y1) {
  PUSH(ramps, (Ramp){x - width / 2, x + width / 2, z0, z1, y0, y1});
  Color c = (Color){151, 139, 104};
  surface((V){x - width / 2, y0, z0}, (V){x + width / 2, y0, z0},
          (V){x + width / 2, y1, z1}, (V){x - width / 2, y1, z1}, c);
  surface((V){x - width / 2, y0 - .18f, z0}, (V){x + width / 2, y0 - .18f, z0},
          (V){x + width / 2, y1 - .18f, z1}, (V){x - width / 2, y1 - .18f, z1},
          tint(c, .65f));
  {
    float side_values[] = {-1.f, 1.f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];
      beam((V){x + side * width / 2, y0 - .08f, z0},
           (V){x + side * width / 2, y1 - .08f, z1}, .17f,
           (Color){117, 102, 67});
    }
  }
  int count = (int)(fabsf(z1 - z0) / .45f);
  for (int i = 0; i <= count; i++) {
    float t = (float)(i) / count, y = y0 + (y1 - y0) * t,
          z = z0 + (z1 - z0) * t;
    beam((V){x - width / 2, y + .02f, z}, (V){x + width / 2, y + .02f, z},
         .035f, (Color){88, 83, 65});
    if (i % 2 == 0) {
      float side_values[] = {-1.f, 1.f};
      for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
           ++side_index) {
        float side = side_values[side_index];
        box(x + side * (width / 2 - .07f), y + .035f, z, .13f, .016f, .15f,
            (Color){193, 155, 61}, false);
      }
    }
  }
}
void ladder(V base, float top, V landing) {
  PUSH(ladders, (Ladder){base, top, landing});
  Color c = (Color){153, 128, 75};
  {
    float side_values[] = {-.31f, .31f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];
      beam(v_add(base, (V){0, 0, side}), (V){base.x, top + .75f, base.z + side},
           .065f, c);
    }
  }
  for (float y = base.y + .18f; y < top + .4f; y += .27f)
    beam((V){base.x, y, base.z - .31f}, (V){base.x, y, base.z + .31f}, .05f, c);
}
void barrel(float x, float z, Color c) {
  pipe((V){x, .04f, z}, (V){x, .94f, z}, .32f, c, 10, true);
  {
    float y_values[] = {.12f, .81f};
    for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
      float y = y_values[y_index];
      pipe((V){x, y, z}, (V){x, y + .035f, z}, .335f, (Color){72, 65, 48}, 10,
           true);
    }
  }
  solidBounds((V){x - .29f, 0, z - .29f}, (V){x + .29f, .94f, z + .29f});
}
static float mapRandom(unsigned *seed) {
  *seed = *seed * 1664525u + 1013904223u;
  return (*seed % 10000) / 10000.f;
}
void makeArena(void) {
  (arena.count = 0);
  (scenery.count = 0);
  (ramps.count = 0);
  (ladders.count = 0);
  const Color sand = (Color){187, 163, 114}, rust = (Color){126, 88, 53},
              metal = (Color){139, 122, 83}, steel = (Color){92, 87, 68},
              concrete = (Color){167, 155, 123};
  box(0, -.35f, 0, 180, .35f, 180, sand, true);
  // Windblown patches, tire ruts and scattered stone break up the sand floor.
  unsigned seed = 47;
  for (int i = 0; i < 180; i++) {
    float x = mapRandom(&seed) * 78 - 39, z = mapRandom(&seed) * 78 - 39,
          s = .25f + mapRandom(&seed) * 2;
    int shade = (int)(mapRandom(&seed) * 18) - 9;
    Color c = (Color){sand.r + shade, sand.g + shade, sand.b + shade};
    surface((V){x - s, .003f, z}, (V){x, .003f, z - s * .5f},
            (V){x + s, .003f, z + s * .2f},
            (V){x + s * .2f, .003f, z + s * .5f}, c);
  }
  for (int i = 0; i < 48; i++) {
    float x = mapRandom(&seed) * 37 - 18.5f, z = mapRandom(&seed) * 37 - 18.5f,
          s = .04f + mapRandom(&seed) * .16f;
    box(x, 0, z, s * 1.6f, s * .6f, s, (Color){155, 138, 99}, false);
  }
  {
    float x_values[] = {-7.f, -5.6f, 8.f, 9.4f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];

      for (float z = 8; z < 19; z += .6f)
        box(x, .006f, z, .11f, .005f, .44f, (Color){157, 139, 99}, false);
    }
  }
  // Perimeter: corrugated sheets interspersed with open industrial fencing.
  for (int side = 0; side < 4; side++)
    for (int j = 0; j < 10; j++) {
      float t = -18.f + j * 4;
      bool alongX = side < 2;
      float edge = side % 2 ? -20 : 20;
      if (j % 3 != 1) {
        box(alongX ? t : edge, 0, alongX ? edge : t, alongX ? 4 : .1f, 2.7f,
            alongX ? .1f : 4, (Color){151 + j % 3 * 7, 139 + j % 3 * 5, 106},
            true);
        for (float p = -1.8f; p < 2; p += .32f)
          box(alongX ? t + p : edge - .06f, .1f, alongX ? edge - .06f : t + p,
              alongX ? .04f : .06f, 2.5f, alongX ? .06f : .04f,
              (Color){128, 119, 91}, false);
      }
      V a = (V){alongX ? t - 2 : edge, 0, alongX ? edge : t - 2},
        b = (V){alongX ? t + 2 : edge, 0, alongX ? edge : t + 2};
      beam(a, v_add(a, (V){0, 3.1f, 0}), .09f, steel);
      {
        float y_values[] = {1.3f, 2.7f, 3.05f};
        for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
          float y = y_values[y_index];
          beam(v_add(a, (V){0, y, 0}), v_add(b, (V){0, y, 0}), .035f, steel);
        }
      }
      if (j % 3 == 1)
        for (int k = 0; k < 8; k++) {
          float u = k / 8.f;
          V p = v_add(a, v_scale((v_sub(b, a)), u));
          beam(v_add(p, (V){0, .1f, 0}),
               v_add(v_add(p, v_scale((v_sub(b, a)), .23f)), (V){0, 2.65f, 0}),
               .014f, (Color){114, 110, 89});
          beam(v_add(p, (V){0, 2.65f, 0}),
               v_add(v_add(p, v_scale((v_sub(b, a)), .23f)), (V){0, .1f, 0}),
               .014f, (Color){114, 110, 89});
        }
    }
  // Tall central refinery tower. Twin exhaust stacks rise through the frame.
  shadow(0, 0, 7, 7, 4);
  {
    float x_values[] = {-.72f, .72f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];

      pipe((V){x, 0, -.45f}, (V){x, 12.4f, -.45f}, .55f, (Color){158, 133, 85},
           12, true);
      {
        float y_values[] = {1.4f, 4.f, 8.6f, 11.9f};
        for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
          float y = y_values[y_index];
          pipe((V){x, y, -.45f}, (V){x, y + .12f, -.45f}, .59f,
               (Color){128, 109, 69}, 12, true);
        }
      }
      pipe((V){x, 12.35f, -.45f}, (V){x, 12.48f, -.45f}, .61f, metal, 12, true);
      solidBounds((V){x - .5f, 0, -.95f}, (V){x + .5f, 12.4f, .05f});
    }
  }
  box(0, 0, .55f, 2.5f, 2.2f, 2.4f, (Color){103, 94, 71}, true);
  box(0, 4.2f, .3f, 3.4f, 3.4f, 3.15f, (Color){138, 126, 93}, true);
  for (float x = -1.6f; x < 1.7f; x += .16f)
    box(x, 4.3f, 1.89f, .035f, 3.16f, .04f, (Color){111, 103, 79}, false);
  for (float z = -1.2f; z < 1.8f; z += .18f)
    box(-1.72f, 4.3f, z, .04f, 3.16f, .035f, (Color){112, 103, 76}, false);
  {
    float x_values[] = {-2.f, 2.f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];
      float z_values[] = {-1.8f, 1.8f};
      for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
        float z = z_values[z_index];

        beam((V){x, 0, z}, (V){x, 9.1f, z}, .16f, metal);
        {
          float y_values[] = {.2f, 3.5f, 6.2f};
          for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
            float y = y_values[y_index];

            beam((V){x, y, z}, (V){-x, y + 2.5f, z}, .10f, rust);
            beam((V){x, y, z}, (V){x, y + 2.5f, -z}, .10f, metal);
          }
        }
      }
    }
  }
  platform(0, 3.5f, 0, 7, 7);
  platform(0, 9.f, 0, 4.5f, 4.5f);
  {
    float y_values[] = {3.5f, 9.f};
    for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
      float y = y_values[y_index];

      float h = y > 5 ? 2.25f : 3.5f;
      railing(-h, -h, h, -h, y, true);
      if (y < 5) {
        railing(-h, h, -3.3f, h, y, true);
        railing(-1.5f, h, h, h, y, true);
      } else
        railing(-h, h, h, h, y, true);
      railing(-h, -h, -h, y > 5 ? 1.3f : h, y, true);
      railing(h, -h, h, -.6f, y, true);
      railing(h, .6f, h, h, y, true);
    }
  }
  // The long diagonal chute is a real, walkable route to the middle deck.
  ramp(-2.45f, 1.65f, 12, 3.45f, 0, 3.5f);
  // A second chute climbs from the middle deck to the top.
  ramp(-2.95f, 1.f, -3.5f, 1.5f, 3.5f, 9.f);
  platform(-2.6f, 9.f, 2.15f, 1.5f, .6f);
  ladder((V){3.72f, 0, 0}, 3.5f, (V){3.1f, 3.5f, 0});
  ladder((V){2.48f, 3.5f, 0}, 9.f, (V){1.92f, 9.f, 0});
  // Hazard panel and lamps on the tower's front.
  box(0, 5.2f, 1.93f, 1.6f, 1.5f, .025f, (Color){176, 151, 91}, false);
  surface((V){-.58f, 5.39f, 1.95f}, (V){.58f, 5.39f, 1.95f},
          (V){0, 6.45f, 1.95f}, (V){0, 6.45f, 1.95f}, (Color){55, 51, 39});
  surface((V){-.4f, 5.49f, 1.96f}, (V){.4f, 5.49f, 1.96f}, (V){0, 6.23f, 1.96f},
          (V){0, 6.23f, 1.96f}, (Color){199, 158, 61});
  box(0, 5.74f, 1.98f, .07f, .28f, .015f, (Color){53, 49, 37}, false);
  box(0, 5.58f, 1.98f, .07f, .07f, .015f, (Color){53, 49, 37}, false);
  {
    float x_values[] = {-1.5f, 1.5f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];
      float y_values[] = {3.8f, 7.4f, 9.2f};
      for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
        float y = y_values[y_index];

        box(x, y, 2, .32f, .18f, .22f, (Color){49, 51, 44}, false);
        box(x, y + .02f, 2.12f, .27f, .12f, .03f, (Color){239, 218, 165},
            false);
      }
    }
  }
  // Gas-container lane to the west: a blue shipping tunnel and parallel pipe.
  container(-12, 2, 3.2f, 7.5f, (Color){70, 101, 105}, true);
  container(-16, -10, 3, 6, (Color){83, 111, 111}, false);
  pipe((V){-7.3f, 2, -15}, (V){-7.3f, 2, 2}, .72f, (Color){145, 133, 98}, 12,
       true);
  solidBounds((V){-7.96f, 1.3f, -15}, (V){-6.64f, 2.7f, 2});
  {
    float z_values[] = {-14.f, -10.f, -6.f, -2.f, 1.f};
    for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
      float z = z_values[z_index];

      pipe((V){-7.3f, 1.98f, z - .06f}, (V){-7.3f, 1.98f, z + .06f}, .79f,
           steel, 12, true);
      box(-7.3f, 0, z, .25f, 1.3f, 1.1f, metal, true);
    }
  }
  // A low oil-pump platform at the northwest corner, with a steel canopy.
  platform(-12, 2.8f, -13, 7, 5);
  {
    float x_values[] = {-15.f, -9.f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];
      float z_values[] = {-15.f, -11.f};
      for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
        float z = z_values[z_index];

        beam((V){x, 0, z}, (V){x, 6, z}, .16f, metal);
        beam((V){x, 3, z}, (V){x == -15 ? -9.f : -15.f, 5.8f, z}, .09f, rust);
      }
    }
  }
  {
    float z_values[] = {-15.4f, -10.6f};
    for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
      float z = z_values[z_index];
      beam((V){-15.5f, 6, z}, (V){-8.5f, 6, z}, .18f, steel);
    }
  }
  railing(-15.4f, -15.4f, -8.6f, -15.4f, 2.8f, true);
  box(-12, 2.8f, -13, 2, 1.5f, 2, steel, true);
  pipe((V){-12, 4.3f, -13}, (V){-12, 5, -13}, .6f, metal, 10, true);
  ramp(-10, 1.4f, -5.5f, -10.5f, 0, 2.8f);
  // Comms office / maintenance lane to the east.
  box(13, 0, -10, 7, 3.1f, 6, (Color){145, 139, 112}, true);
  box(13, 3.1f, -10, 7.3f, .18f, 6.3f, metal, true);
  {
    float x_values[] = {10.5f, 12.2f, 14.f};
    for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
      float x = x_values[x_index];
      box(x, 1.25f, -6.96f, 1.15f, 1.1f, .045f, (Color){48, 65, 65}, false);
    }
  }
  box(15.6f, 0, -6.94f, 1.25f, 2.3f, .05f, (Color){92, 95, 80}, false);
  for (float z = -12.8f; z < -7; z += .22f)
    box(9.47f, .2f, z, .06f, 2.7f, .04f, (Color){117, 113, 88}, false);
  container(15, 1, 3.5f, 5.7f, (Color){137, 78, 52}, false);
  container(13, 7.3f, 3.5f, 5.7f, (Color){119, 77, 52}, false);
  // Fuel tanker and generator cover in the southeast.
  box(10, 0, 14, 3.3f, .65f, 6.8f, (Color){65, 65, 52}, true);
  pipe((V){10, 1.75f, 11.2f}, (V){10, 1.75f, 16.2f}, 1.12f,
       (Color){178, 169, 137}, 12, true);
  solidBounds((V){8.9f, .65f, 11.2f}, (V){11.1f, 2.85f, 16.2f});
  {
    float z_values[] = {11.9f, 15.3f};
    for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
      float z = z_values[z_index];
      float x_values[] = {8.35f, 11.65f};
      for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
        float x = x_values[x_index];

        pipe((V){x - .15f, .48f, z}, (V){x + .15f, .48f, z}, .43f,
             (Color){43, 45, 39}, 10, true);
      }
    }
  }
  box(10, 0, 17.8f, 2.8f, 2.35f, 2.1f, (Color){139, 126, 91}, true);
  box(10, 1.1f, 18.88f, 2.3f, .85f, .06f, (Color){50, 65, 66}, false);
  box(5.5f, 0, -6.5f, 3.1f, 1.55f, 3.8f, (Color){102, 110, 91}, true);
  for (float z = -8; z < -5; z += .18f)
    box(7.08f, .2f, z, .04f, 1.1f, .055f, steel, false);
  // Concrete Jersey barriers, palettes and drums create short fighting lanes.
  {
    V p_values[] = {(V){-6, 0, 8}, (V){5, 0, 8}, (V){4, 0, -13},
                    (V){-3, 0, -16}, (V){-14, 0, 12}};
    for (size_t p_index = 0; p_index < ARRAY_COUNT(p_values); ++p_index) {
      V p = p_values[p_index];

      box(p.x, 0, p.z, 2.7f, .45f, .8f, concrete, true);
      box(p.x, .45f, p.z, 2.7f, .7f, .43f, (Color){159, 148, 116}, true);
      {
        float x_values[] = {-.9f, .9f};
        for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
          float x = x_values[x_index];
          box(p.x + x, 1.15f, p.z, .1f, .09f, .1f, steel, false);
        }
      }
      shadow(p.x, p.z, 2.7f, .8f, .7f);
    }
  }
  {
    V p_values[] = {(V){-5, 0, 14}, (V){6, 0, 3}, (V){-11, 0, -5},
                    (V){16, 0, -16}};
    for (size_t p_index = 0; p_index < ARRAY_COUNT(p_values); ++p_index) {
      V p = p_values[p_index];

      box(p.x, 0, p.z, 1.4f, 1.15f, 1.4f, (Color){122, 107, 73}, true);
      {
        float y_values[] = {.1f, .97f};
        for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
          float y = y_values[y_index];
          box(p.x, y, p.z, 1.45f, .1f, 1.45f, metal, false);
        }
      }
    }
  }
  {
    V p_values[] = {(V){6, 0, 12},     (V){6.7f, 0, 12.2f}, (V){-15, 0, 7},
                    (V){-14.3f, 0, 7}, (V){8, 0, -3},       (V){8.7f, 0, -3}};
    for (size_t p_index = 0; p_index < ARRAY_COUNT(p_values); ++p_index) {
      V p = p_values[p_index];
      barrel(p.x, p.z, (Color){125, 87, 54});
    }
  }
  // Beyond the fence: windblown dunes, storage tanks and skeletal derricks.
  for (int i = 0; i < 18; i++) {
    float a = i * 2 * PI / 18, r = 47 + mapRandom(&seed) * 18,
          h = 3 + mapRandom(&seed) * 9;
    V p = (V){sinf(a) * r, 0, cosf(a) * r};
    Color c = (Color){173 + i % 3 * 6, 157 + i % 3 * 5, 121 + i % 3 * 4};
    surface(v_add(p, (V){-15, 0, -6}), v_add(p, (V){0, h, 0}),
            v_add(p, (V){16, 0, 7}), v_add(p, (V){16, 0, 7}), c);
  }
  {
    V p_values[] = {(V){-28, 0, -27}, (V){29, 0, -30}, (V){-32, 0, 18}};
    for (size_t p_index = 0; p_index < ARRAY_COUNT(p_values); ++p_index) {
      V p = p_values[p_index];

      {
        float x_values[] = {-2.f, 2.f};
        for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
          float x = x_values[x_index];
          float z_values[] = {-2.f, 2.f};
          for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
            float z = z_values[z_index];

            beam(v_add(p, (V){x, 0, z}), v_add(p, (V){x * .35f, 18, z * .35f}),
                 .16f, (Color){139, 132, 105});
            for (int j = 0; j < 5; j++) {
              float y = j * 3.f, w = 2 - y * .07f;
              beam(v_add(p, (V){-w, y, z}), v_add(p, (V){w - .2f, y + 3, z}),
                   .08f, (Color){139, 132, 105});
              beam(v_add(p, (V){-w, y, z}), v_add(p, (V){w, y, z}), .10f,
                   (Color){139, 132, 105});
            }
          }
        }
      }
      beam(v_add(p, (V){-3, 16, 0}), v_add(p, (V){3, 16, 0}), .25f,
           (Color){145, 133, 101});
    }
  }
  pipe((V){28, 0, -18}, (V){28, 8, -18}, 3.6f, (Color){176, 167, 135}, 16,
       true);
  pipe((V){-28, 0, -8}, (V){-28, 6, -8}, 3.1f, (Color){167, 154, 121}, 16,
       true);
  // Power cables sag slightly between distant pylons.
  {
    float offset_values[] = {0.f, .6f, 1.2f};
    for (size_t offset_index = 0; offset_index < ARRAY_COUNT(offset_values);
         ++offset_index) {
      float offset = offset_values[offset_index];
      for (int i = 0; i < 8; i++) {
        float t = i / 8.f, u = (i + 1) / 8.f;
        beam((V){-28 + 57 * t, 16 - sinf(t * PI) * 3, -27 + offset},
             (V){-28 + 57 * u, 16 - sinf(u * PI) * 3, -27 + offset}, .025f,
             (Color){112, 108, 87});
      }
    }
  }
}
