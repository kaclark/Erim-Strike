#pragma once

struct SceneQuad {
  V a, b, c, d;
  Color color;
};
struct Ramp {
  float x0, x1, z0, z1, y0, y1;
};
struct Ladder {
  V base;
  float top;
  V landing;
};
std::vector<SceneQuad> scenery;
std::vector<Ramp> ramps;
std::vector<Ladder> ladders;

V cross(V a, V b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
V normal(V p) { return p * (1 / std::max(.00001f, length(p))); }
Color tint(Color c, float amount) {
  return {int(c.r * amount), int(c.g * amount), int(c.b * amount)};
}
void surface(V a, V b, V c, V d, Color color) {
  V n = normal(cross(b - a, c - a));
  float light = .67f + .35f * std::abs(n.y) + .13f * std::abs(n.x);
  scenery.push_back({a, b, c, d, tint(color, light)});
}
void solidBounds(V lo, V hi) {
  arena.push_back({lo, hi, {0, 0, 0}, true, false});
}
void beam(V a, V b, float width, Color color) {
  V axis = normal(b - a),
    ref = std::abs(axis.y) > .98f ? V{1, 0, 0} : V{0, 1, 0};
  V u = normal(cross(axis, ref)) * (width / 2),
    v = normal(cross(axis, u)) * (width / 2);
  surface(a - u - v, a + u - v, b + u - v, b - u - v, color);
  surface(a - u + v, a + u + v, b + u + v, b - u + v, color);
  surface(a - u - v, a - u + v, b - u + v, b - u - v, color);
  surface(a + u - v, a + u + v, b + u + v, b + u - v, color);
}
void pipe(V a, V b, float radius, Color color, int sides = 10,
          bool capped = true) {
  V axis = normal(b - a),
    ref = std::abs(axis.y) > .98f ? V{1, 0, 0} : V{0, 1, 0};
  V u = normal(cross(axis, ref)), v = normal(cross(axis, u));
  for (int i = 0; i < sides; i++) {
    float t = 2 * PI * i / sides, T = 2 * PI * (i + 1) / sides;
    V p = (u * std::cos(t) + v * std::sin(t)) * radius,
      q = (u * std::cos(T) + v * std::sin(T)) * radius;
    surface(a + p, a + q, b + q, b + p, color);
    if (capped) {
      surface(a, a + p, a + q, a + q, tint(color, .9f));
      surface(b, b + p, b + q, b + q, tint(color, .9f));
    }
  }
}
void shadow(float x, float z, float w, float d, float stretch = 1) {
  Color c{137, 119, 85};
  float y = .012f;
  surface({x - w / 2, y, z - d / 2}, {x + w / 2, y, z - d / 2},
          {x + w / 2 + stretch, y, z + d / 2 + stretch},
          {x - w / 2 + stretch, y, z + d / 2 + stretch}, c);
}
void container(float x, float z, float w, float d, Color paint,
               bool open = false) {
  const Color frame{102, 91, 68};
  float h = 2.65f;
  if (open) {
    box(x - w / 2 + .06f, 0, z, .12f, h, d, paint);
    box(x + w / 2 - .06f, 0, z, .12f, h, d, paint);
    box(x, h - .12f, z, w, .12f, d, paint);
  } else
    box(x, 0, z, w, h, d, paint);
  for (float side : {-1.f, 1.f}) {
    for (float zz = z - d / 2 + .13f; zz < z + d / 2; zz += .27f)
      box(x + side * (w / 2 + .025f), .13f, zz, .055f, h - .26f, .052f,
          tint(paint, .79f), false);
    box(x + side * w / 2, 0, z, .09f, .14f, d, frame, false);
    box(x + side * w / 2, h - .12f, z, .10f, .14f, d, frame, false);
  }
  if (!open) {
    for (float side : {-1.f, 1.f}) {
      float zz = z + side * (d / 2 + .025f);
      box(x, .08f, zz, .045f, h - .16f, .045f, frame, false);
      for (float xx : {x - w * .3f, x + w * .3f})
        box(xx, .16f, zz, .035f, h - .32f, .035f, {163, 155, 128}, false);
      for (float yy : {.16f, h - .16f})
        box(x, yy, zz, w, .06f, .06f, frame, false);
    }
  }
  shadow(x, z, w, d, .6f);
}
void railing(float x0, float z0, float x1, float z1, float y,
             bool kickplate = true) {
  Color c{133, 114, 70};
  float distance = std::hypot(x1 - x0, z1 - z0);
  int count = std::max(1, int(distance / 1.1f));
  for (int i = 0; i <= count; i++) {
    float t = float(i) / count;
    beam({x0 + (x1 - x0) * t, y, z0 + (z1 - z0) * t},
         {x0 + (x1 - x0) * t, y + .91f, z0 + (z1 - z0) * t}, .055f, c);
  }
  for (float h : {.44f, .91f})
    beam({x0, y + h, z0}, {x1, y + h, z1}, .05f, c);
  if (kickplate)
    beam({x0, y + .07f, z0}, {x1, y + .07f, z1}, .12f, tint(c, .78f));
}
void platform(float x, float y, float z, float w, float d) {
  box(x, y - .18f, z, w, .18f, d, {110, 99, 76});
  for (float xx = x - w / 2 + .17f; xx < x + w / 2; xx += .32f)
    box(xx, y + .004f, z, .025f, .015f, d, {76, 73, 60}, false);
  for (float zz = z - d / 2 + .3f; zz < z + d / 2; zz += .6f)
    box(x, y + .006f, zz, w, .013f, .022f, {141, 128, 94}, false);
}
void ramp(float x, float width, float z0, float z1, float y0, float y1) {
  ramps.push_back({x - width / 2, x + width / 2, z0, z1, y0, y1});
  Color c{151, 139, 104};
  surface({x - width / 2, y0, z0}, {x + width / 2, y0, z0},
          {x + width / 2, y1, z1}, {x - width / 2, y1, z1}, c);
  surface({x - width / 2, y0 - .18f, z0}, {x + width / 2, y0 - .18f, z0},
          {x + width / 2, y1 - .18f, z1}, {x - width / 2, y1 - .18f, z1},
          tint(c, .65f));
  for (float side : {-1.f, 1.f})
    beam({x + side * width / 2, y0 - .08f, z0},
         {x + side * width / 2, y1 - .08f, z1}, .17f, {117, 102, 67});
  int count = int(std::abs(z1 - z0) / .45f);
  for (int i = 0; i <= count; i++) {
    float t = float(i) / count, y = y0 + (y1 - y0) * t, z = z0 + (z1 - z0) * t;
    beam({x - width / 2, y + .02f, z}, {x + width / 2, y + .02f, z}, .035f,
         {88, 83, 65});
    if (i % 2 == 0)
      for (float side : {-1.f, 1.f})
        box(x + side * (width / 2 - .07f), y + .035f, z, .13f, .016f, .15f,
            {193, 155, 61}, false);
  }
}
void ladder(V base, float top, V landing) {
  ladders.push_back({base, top, landing});
  Color c{153, 128, 75};
  for (float side : {-.31f, .31f})
    beam(base + V{0, 0, side}, {base.x, top + .75f, base.z + side}, .065f, c);
  for (float y = base.y + .18f; y < top + .4f; y += .27f)
    beam({base.x, y, base.z - .31f}, {base.x, y, base.z + .31f}, .05f, c);
}
void barrel(float x, float z, Color c) {
  pipe({x, .04f, z}, {x, .94f, z}, .32f, c);
  for (float y : {.12f, .81f})
    pipe({x, y, z}, {x, y + .035f, z}, .335f, {72, 65, 48});
  solidBounds({x - .29f, 0, z - .29f}, {x + .29f, .94f, z + .29f});
}
void makeArena() {
  arena.clear();
  scenery.clear();
  ramps.clear();
  ladders.clear();
  const Color sand{187, 163, 114}, rust{126, 88, 53}, metal{139, 122, 83},
      steel{92, 87, 68}, concrete{167, 155, 123};
  box(0, -.35f, 0, 180, .35f, 180, sand);
  // Windblown patches, tire ruts and scattered stone break up the sand floor.
  unsigned seed = 47;
  auto random = [&]() {
    seed = seed * 1664525u + 1013904223u;
    return (seed % 10000) / 10000.f;
  };
  for (int i = 0; i < 180; i++) {
    float x = random() * 78 - 39, z = random() * 78 - 39,
          s = .25f + random() * 2;
    int shade = int(random() * 18) - 9;
    Color c{sand.r + shade, sand.g + shade, sand.b + shade};
    surface({x - s, .003f, z}, {x, .003f, z - s * .5f},
            {x + s, .003f, z + s * .2f}, {x + s * .2f, .003f, z + s * .5f}, c);
  }
  for (int i = 0; i < 48; i++) {
    float x = random() * 37 - 18.5f, z = random() * 37 - 18.5f,
          s = .04f + random() * .16f;
    box(x, 0, z, s * 1.6f, s * .6f, s, {155, 138, 99}, false);
  }
  for (float x : {-7.f, -5.6f, 8.f, 9.4f}) {
    for (float z = 8; z < 19; z += .6f)
      box(x, .006f, z, .11f, .005f, .44f, {157, 139, 99}, false);
  }
  // Perimeter: corrugated sheets interspersed with open industrial fencing.
  for (int side = 0; side < 4; side++)
    for (int j = 0; j < 10; j++) {
      float t = -18.f + j * 4;
      bool alongX = side < 2;
      float edge = side % 2 ? -20 : 20;
      if (j % 3 != 1) {
        box(alongX ? t : edge, 0, alongX ? edge : t, alongX ? 4 : .1f, 2.7f,
            alongX ? .1f : 4, {151 + j % 3 * 7, 139 + j % 3 * 5, 106});
        for (float p = -1.8f; p < 2; p += .32f)
          box(alongX ? t + p : edge - .06f, .1f, alongX ? edge - .06f : t + p,
              alongX ? .04f : .06f, 2.5f, alongX ? .06f : .04f, {128, 119, 91},
              false);
      }
      V a{alongX ? t - 2 : edge, 0, alongX ? edge : t - 2},
          b{alongX ? t + 2 : edge, 0, alongX ? edge : t + 2};
      beam(a, a + V{0, 3.1f, 0}, .09f, steel);
      for (float y : {1.3f, 2.7f, 3.05f})
        beam(a + V{0, y, 0}, b + V{0, y, 0}, .035f, steel);
      if (j % 3 == 1)
        for (int k = 0; k < 8; k++) {
          float u = k / 8.f;
          V p = a + (b - a) * u;
          beam(p + V{0, .1f, 0}, p + (b - a) * .23f + V{0, 2.65f, 0}, .014f,
               {114, 110, 89});
          beam(p + V{0, 2.65f, 0}, p + (b - a) * .23f + V{0, .1f, 0}, .014f,
               {114, 110, 89});
        }
    }
  // Tall central refinery tower. Twin exhaust stacks rise through the frame.
  shadow(0, 0, 7, 7, 4);
  for (float x : {-.72f, .72f}) {
    pipe({x, 0, -.45f}, {x, 12.4f, -.45f}, .55f, {158, 133, 85}, 12);
    for (float y : {1.4f, 4.f, 8.6f, 11.9f})
      pipe({x, y, -.45f}, {x, y + .12f, -.45f}, .59f, {128, 109, 69}, 12);
    pipe({x, 12.35f, -.45f}, {x, 12.48f, -.45f}, .61f, metal, 12);
    solidBounds({x - .5f, 0, -.95f}, {x + .5f, 12.4f, .05f});
  }
  box(0, 0, .55f, 2.5f, 2.2f, 2.4f, {103, 94, 71});
  box(0, 4.2f, .3f, 3.4f, 3.4f, 3.15f, {138, 126, 93});
  for (float x = -1.6f; x < 1.7f; x += .16f)
    box(x, 4.3f, 1.89f, .035f, 3.16f, .04f, {111, 103, 79}, false);
  for (float z = -1.2f; z < 1.8f; z += .18f)
    box(-1.72f, 4.3f, z, .04f, 3.16f, .035f, {112, 103, 76}, false);
  for (float x : {-2.f, 2.f})
    for (float z : {-1.8f, 1.8f}) {
      beam({x, 0, z}, {x, 9.1f, z}, .16f, metal);
      for (float y : {.2f, 3.5f, 6.2f}) {
        beam({x, y, z}, {-x, y + 2.5f, z}, .10f, rust);
        beam({x, y, z}, {x, y + 2.5f, -z}, .10f, metal);
      }
    }
  platform(0, 3.5f, 0, 7, 7);
  platform(0, 9.f, 0, 4.5f, 4.5f);
  for (float y : {3.5f, 9.f}) {
    float h = y > 5 ? 2.25f : 3.5f;
    railing(-h, -h, h, -h, y);
    if (y < 5) {
      railing(-h, h, -3.3f, h, y);
      railing(-1.5f, h, h, h, y);
    } else
      railing(-h, h, h, h, y);
    railing(-h, -h, -h, y > 5 ? 1.3f : h, y);
    railing(h, -h, h, -.6f, y);
    railing(h, .6f, h, h, y);
  }
  // The long diagonal chute is a real, walkable route to the middle deck.
  ramp(-2.45f, 1.65f, 12, 3.45f, 0, 3.5f);
  // A second chute climbs from the middle deck to the top.
  ramp(-2.95f, 1.f, -3.5f, 1.5f, 3.5f, 9.f);
  platform(-2.6f, 9.f, 2.15f, 1.5f, .6f);
  ladder({3.72f, 0, 0}, 3.5f, {3.1f, 3.5f, 0});
  ladder({2.48f, 3.5f, 0}, 9.f, {1.92f, 9.f, 0});
  // Hazard panel and lamps on the tower's front.
  box(0, 5.2f, 1.93f, 1.6f, 1.5f, .025f, {176, 151, 91}, false);
  surface({-.58f, 5.39f, 1.95f}, {.58f, 5.39f, 1.95f}, {0, 6.45f, 1.95f},
          {0, 6.45f, 1.95f}, {55, 51, 39});
  surface({-.4f, 5.49f, 1.96f}, {.4f, 5.49f, 1.96f}, {0, 6.23f, 1.96f},
          {0, 6.23f, 1.96f}, {199, 158, 61});
  box(0, 5.74f, 1.98f, .07f, .28f, .015f, {53, 49, 37}, false);
  box(0, 5.58f, 1.98f, .07f, .07f, .015f, {53, 49, 37}, false);
  for (float x : {-1.5f, 1.5f})
    for (float y : {3.8f, 7.4f, 9.2f}) {
      box(x, y, 2, .32f, .18f, .22f, {49, 51, 44}, false);
      box(x, y + .02f, 2.12f, .27f, .12f, .03f, {239, 218, 165}, false);
    }
  // Gas-container lane to the west: a blue shipping tunnel and parallel pipe.
  container(-12, 2, 3.2f, 7.5f, {70, 101, 105}, true);
  container(-16, -10, 3, 6, {83, 111, 111});
  pipe({-7.3f, 2, -15}, {-7.3f, 2, 2}, .72f, {145, 133, 98}, 12);
  solidBounds({-7.96f, 1.3f, -15}, {-6.64f, 2.7f, 2});
  for (float z : {-14.f, -10.f, -6.f, -2.f, 1.f}) {
    pipe({-7.3f, 1.98f, z - .06f}, {-7.3f, 1.98f, z + .06f}, .79f, steel, 12);
    box(-7.3f, 0, z, .25f, 1.3f, 1.1f, metal);
  }
  // A low oil-pump platform at the northwest corner, with a steel canopy.
  platform(-12, 2.8f, -13, 7, 5);
  for (float x : {-15.f, -9.f})
    for (float z : {-15.f, -11.f}) {
      beam({x, 0, z}, {x, 6, z}, .16f, metal);
      beam({x, 3, z}, {x == -15 ? -9.f : -15.f, 5.8f, z}, .09f, rust);
    }
  for (float z : {-15.4f, -10.6f})
    beam({-15.5f, 6, z}, {-8.5f, 6, z}, .18f, steel);
  railing(-15.4f, -15.4f, -8.6f, -15.4f, 2.8f);
  box(-12, 2.8f, -13, 2, 1.5f, 2, steel);
  pipe({-12, 4.3f, -13}, {-12, 5, -13}, .6f, metal);
  ramp(-10, 1.4f, -5.5f, -10.5f, 0, 2.8f);
  // Comms office / maintenance lane to the east.
  box(13, 0, -10, 7, 3.1f, 6, {145, 139, 112});
  box(13, 3.1f, -10, 7.3f, .18f, 6.3f, metal);
  for (float x : {10.5f, 12.2f, 14.f})
    box(x, 1.25f, -6.96f, 1.15f, 1.1f, .045f, {48, 65, 65}, false);
  box(15.6f, 0, -6.94f, 1.25f, 2.3f, .05f, {92, 95, 80}, false);
  for (float z = -12.8f; z < -7; z += .22f)
    box(9.47f, .2f, z, .06f, 2.7f, .04f, {117, 113, 88}, false);
  container(15, 1, 3.5f, 5.7f, {137, 78, 52});
  container(13, 7.3f, 3.5f, 5.7f, {119, 77, 52});
  // Fuel tanker and generator cover in the southeast.
  box(10, 0, 14, 3.3f, .65f, 6.8f, {65, 65, 52});
  pipe({10, 1.75f, 11.2f}, {10, 1.75f, 16.2f}, 1.12f, {178, 169, 137}, 12);
  solidBounds({8.9f, .65f, 11.2f}, {11.1f, 2.85f, 16.2f});
  for (float z : {11.9f, 15.3f})
    for (float x : {8.35f, 11.65f}) {
      pipe({x - .15f, .48f, z}, {x + .15f, .48f, z}, .43f, {43, 45, 39}, 10);
    }
  box(10, 0, 17.8f, 2.8f, 2.35f, 2.1f, {139, 126, 91});
  box(10, 1.1f, 18.88f, 2.3f, .85f, .06f, {50, 65, 66}, false);
  box(5.5f, 0, -6.5f, 3.1f, 1.55f, 3.8f, {102, 110, 91});
  for (float z = -8; z < -5; z += .18f)
    box(7.08f, .2f, z, .04f, 1.1f, .055f, steel, false);
  // Concrete Jersey barriers, palettes and drums create short fighting lanes.
  for (V p : std::vector<V>{
           {-6, 0, 8}, {5, 0, 8}, {4, 0, -13}, {-3, 0, -16}, {-14, 0, 12}}) {
    box(p.x, 0, p.z, 2.7f, .45f, .8f, concrete);
    box(p.x, .45f, p.z, 2.7f, .7f, .43f, {159, 148, 116});
    for (float x : {-.9f, .9f})
      box(p.x + x, 1.15f, p.z, .1f, .09f, .1f, steel, false);
    shadow(p.x, p.z, 2.7f, .8f, .7f);
  }
  for (V p :
       std::vector<V>{{-5, 0, 14}, {6, 0, 3}, {-11, 0, -5}, {16, 0, -16}}) {
    box(p.x, 0, p.z, 1.4f, 1.15f, 1.4f, {122, 107, 73});
    for (float y : {.1f, .97f})
      box(p.x, y, p.z, 1.45f, .1f, 1.45f, metal, false);
  }
  for (V p : std::vector<V>{{6, 0, 12},
                            {6.7f, 0, 12.2f},
                            {-15, 0, 7},
                            {-14.3f, 0, 7},
                            {8, 0, -3},
                            {8.7f, 0, -3}})
    barrel(p.x, p.z, {125, 87, 54});
  // Beyond the fence: windblown dunes, storage tanks and skeletal derricks.
  for (int i = 0; i < 18; i++) {
    float a = i * 2 * PI / 18, r = 47 + random() * 18, h = 3 + random() * 9;
    V p{std::sin(a) * r, 0, std::cos(a) * r};
    Color c{173 + i % 3 * 6, 157 + i % 3 * 5, 121 + i % 3 * 4};
    surface(p + V{-15, 0, -6}, p + V{0, h, 0}, p + V{16, 0, 7}, p + V{16, 0, 7},
            c);
  }
  for (V p : std::vector<V>{{-28, 0, -27}, {29, 0, -30}, {-32, 0, 18}}) {
    for (float x : {-2.f, 2.f})
      for (float z : {-2.f, 2.f}) {
        beam(p + V{x, 0, z}, p + V{x * .35f, 18, z * .35f}, .16f,
             {139, 132, 105});
        for (int j = 0; j < 5; j++) {
          float y = j * 3.f, w = 2 - y * .07f;
          beam(p + V{-w, y, z}, p + V{w - .2f, y + 3, z}, .08f,
               {139, 132, 105});
          beam(p + V{-w, y, z}, p + V{w, y, z}, .10f, {139, 132, 105});
        }
      }
    beam(p + V{-3, 16, 0}, p + V{3, 16, 0}, .25f, {145, 133, 101});
  }
  pipe({28, 0, -18}, {28, 8, -18}, 3.6f, {176, 167, 135}, 16);
  pipe({-28, 0, -8}, {-28, 6, -8}, 3.1f, {167, 154, 121}, 16);
  // Power cables sag slightly between distant pylons.
  for (float offset : {0.f, .6f, 1.2f})
    for (int i = 0; i < 8; i++) {
      float t = i / 8.f, u = (i + 1) / 8.f;
      beam({-28 + 57 * t, 16 - std::sin(t * PI) * 3, -27 + offset},
           {-28 + 57 * u, 16 - std::sin(u * PI) * 3, -27 + offset}, .025f,
           {112, 108, 87});
    }
}
