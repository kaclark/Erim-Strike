#pragma once

// The view model uses actual, shaded 3D surfaces, rendered by the same C++
// rasterizer as the arena. Local +Z points down the barrel; +Y points up.
struct AK47Model {
  V origin;
  float yaw, roll, elevation;

  V transform(V p) const {
    float x = p.x * std::cos(roll) - p.y * std::sin(roll);
    float y = p.x * std::sin(roll) + p.y * std::cos(roll);
    float z = p.z * std::cos(elevation) - y * std::sin(elevation);
    y = p.z * std::sin(elevation) + y * std::cos(elevation);
    return origin + V{x * std::cos(yaw) + z * std::sin(yaw), y,
                      z * std::cos(yaw) - x * std::sin(yaw)};
  }

  void quad(V a, V b, V c, V d, Color color, float shade = 1) const {
    face(transform(a), transform(b), transform(c), transform(d),
         rgb(color, shade), true);
  }

  // Extrude a convex outline in the Y/Z plane across the gun's width.
  // Concave silhouettes (the magazine) are assembled from convex sections.
  void profile(const std::vector<V> &outline, float width, Color color,
               float centerX = 0) const {
    float left = centerX - width / 2, right = centerX + width / 2;
    for (size_t i = 1; i + 1 < outline.size(); ++i) {
      V a = outline[0], b = outline[i], c = outline[i + 1];
      quad({left, a.y, a.z}, {left, b.y, b.z}, {left, c.y, c.z},
           {left, c.y, c.z}, color, .82f);
      quad({right, a.y, a.z}, {right, b.y, b.z}, {right, c.y, c.z},
           {right, c.y, c.z}, color, .96f);
    }
    for (size_t i = 0; i < outline.size(); ++i) {
      V a = outline[i], b = outline[(i + 1) % outline.size()];
      float dy = b.y - a.y, dz = b.z - a.z;
      float shade = .78f + .3f * std::abs(dz) /
                               std::max(.001f, std::sqrt(dy * dy + dz * dz));
      quad({left, a.y, a.z}, {right, a.y, a.z}, {right, b.y, b.z},
           {left, b.y, b.z}, color, shade);
    }
  }

  void block(V p, V size, Color color) const {
    float x = p.x, y = p.y, z = p.z;
    float X = x + size.x, Y = y + size.y, Z = z + size.z;
    quad({x, Y, z}, {X, Y, z}, {X, Y, Z}, {x, Y, Z}, color, 1.18f);
    quad({x, y, z}, {X, y, z}, {X, Y, z}, {x, Y, z}, color, .72f);
    quad({x, y, Z}, {X, y, Z}, {X, Y, Z}, {x, Y, Z}, color, .88f);
    quad({x, y, z}, {x, y, Z}, {x, Y, Z}, {x, Y, z}, color, .80f);
    quad({X, y, z}, {X, y, Z}, {X, Y, Z}, {X, Y, z}, color, .98f);
    quad({x, y, z}, {X, y, z}, {X, y, Z}, {x, y, Z}, color, .62f);
  }

  // Faceted cylinders retain the low-poly style while making steel tubes
  // and the rounded dust cover distinct from the rectangular receiver.
  void tube(float z0, float z1, float centerY, float radiusX, float radiusY,
            Color color, int sides = 8) const {
    for (int i = 0; i < sides; ++i) {
      float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides;
      float x0 = std::cos(a) * radiusX, y0 = centerY + std::sin(a) * radiusY;
      float x1 = std::cos(b) * radiusX, y1 = centerY + std::sin(b) * radiusY;
      float shade = .84f + .28f * std::sin((a + b) / 2);
      quad({x0, y0, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y0, z1}, color,
           shade);
      quad({0, centerY, z1}, {x0, y0, z1}, {x1, y1, z1}, {x1, y1, z1}, color,
           .66f);
      quad({0, centerY, z0}, {x0, y0, z0}, {x1, y1, z0}, {x1, y1, z0}, color,
           .78f);
    }
  }

  void draw(float magazineDrop, float recoil, bool muzzleFlash) const {
    const Color steel{49, 55, 58}, edge{86, 92, 93}, black{25, 29, 31};
    const Color wood{156, 73, 34}, woodLight{188, 100, 45}, grain{104, 47, 25};
    const Color glove{53, 65, 54}, gloveDark{35, 43, 36};

    // Fixed wooden buttstock: narrow wrist, angled comb, broad dropped butt.
    profile({{0, .025f, -.04f},
             {0, .025f, -.20f},
             {0, -.025f, -.53f},
             {0, -.20f, -.53f},
             {0, -.18f, -.34f},
             {0, -.065f, -.04f}},
            .125f, wood);
    block({-.067f, -.205f, -.55f}, {.134f, .185f, .025f}, black);
    for (float y : {-.065f, -.11f, -.145f})
      for (float x : {-.063f, .063f})
        quad({x, y, -.50f}, {x, y + .005f, -.49f}, {x, y + .032f, -.29f},
             {x, y + .026f, -.30f}, grain);
    block({-.058f, -.06f, -.065f}, {.116f, .105f, .075f}, steel);

    // Steel receiver, stepped trunnion, rounded removable top cover.
    block({-.057f, -.075f, 0}, {.114f, .12f, .43f}, steel);
    tube(.015f, .405f, .045f, .059f, .041f, steel);
    block({-.052f, -.055f, .40f}, {.104f, .13f, .065f}, edge);
    block({-.039f, .08f, .025f}, {.078f, .009f, .032f}, edge); // cover latch
    for (float side : {-1.f, 1.f}) {
      float x = side * .058f;
      // Rivet heads and the receiver's long reinforcing seam.
      for (float z : {.035f, .07f, .355f, .39f})
        block({x - .003f, -.035f, z}, {.006f, .011f, .011f}, edge);
      block({x - .002f, -.063f, .08f}, {.004f, .006f, .265f}, black);
    }
    // Ejection port, bolt carrier and the protruding charging handle.
    block({.057f, .002f, .19f}, {.004f, .028f, .145f}, black);
    block({.060f, .008f, .205f}, {.006f, .012f, .108f}, edge);
    block({.059f, -.003f, .228f}, {.052f, .018f, .022f}, steel);
    block({.095f, -.006f, .225f}, {.022f, .025f, .028f}, black);
    // Selector lever on the right face.
    quad({.060f, -.033f, .10f}, {.060f, -.025f, .10f}, {.060f, .016f, .31f},
         {.060f, .007f, .31f}, edge);

    // Pistol grip leans back, separate from the open trigger guard.
    profile({{0, -.075f, .085f},
             {0, -.075f, .16f},
             {0, -.31f, .095f},
             {0, -.30f, .005f}},
            .076f, wood);
    for (float y : {-.17f, -.20f, -.23f, -.26f})
      for (float side : {-1.f, 1.f}) {
        float z = .085f + (y + .075f) * .28f;
        quad({side * .0385f, y, z - .032f},
             {side * .0385f, y + .004f, z - .032f},
             {side * .0385f, y + .004f, z + .029f},
             {side * .0385f, y, z + .029f}, grain);
      }
    block({-.031f, -.091f, .155f}, {.062f, .016f, .118f}, black);
    block({-.030f, -.165f, .163f}, {.060f, .014f, .105f}, steel);
    block({-.030f, -.165f, .254f}, {.060f, .084f, .014f}, steel);
    profile({{0, -.08f, .20f},
             {0, -.08f, .21f},
             {0, -.132f, .194f},
             {0, -.139f, .177f},
             {0, -.128f, .178f}},
            .013f, black);

    // The signature forward-curving, ribbed 30-round steel magazine.
    for (int i = 0; i < 8; ++i) {
      float t = i / 8.f, u = (i + 1) / 8.f;
      float y0 = -.075f - .34f * t - magazineDrop;
      float y1 = -.075f - .34f * u - magazineDrop;
      float z0 = .32f + .17f * t * t, z1 = .32f + .17f * u * u;
      profile({{0, y0, z0 - .068f},
               {0, y0, z0 + .068f},
               {0, y1, z1 + .062f},
               {0, y1, z1 - .062f}},
              .082f, steel);
      // Raised longitudinal ribs follow the curvature on both broad sides.
      for (float side : {-1.f, 1.f})
        for (float offset : {-.043f, -.014f, .015f, .044f}) {
          float x = side * .042f;
          quad({x, y0, z0 + offset}, {x, y0, z0 + offset + .005f},
               {x, y1, z1 + offset + .005f}, {x, y1, z1 + offset}, edge, .85f);
        }
    }
    block({-.046f, -.43f - magazineDrop, .424f}, {.092f, .018f, .135f}, black);
    block({-.047f, -.102f - magazineDrop, .25f}, {.094f, .027f, .14f}, black);

    // Reddish laminated upper/lower handguards, divided by steel retainers.
    profile({{0, -.035f, .465f},
             {0, .018f, .465f},
             {0, .026f, .64f},
             {0, .005f, .72f},
             {0, -.045f, .72f}},
            .128f, woodLight);
    tube(.47f, .68f, .071f, .049f, .033f, wood);
    block({-.07f, -.046f, .455f}, {.14f, .09f, .022f}, black);
    block({-.065f, -.044f, .703f}, {.13f, .115f, .023f}, steel);
    for (float side : {-1.f, 1.f}) {
      float x = side * .0645f;
      for (float y : {-.027f, -.012f, .003f})
        quad({x, y, .485f}, {x, y + .004f, .485f}, {x, y + .008f, .69f},
             {x, y + .004f, .69f}, grain);
      for (float z : {.50f, .55f, .60f})
        block({side * .050f - .003f, .059f, z}, {.006f, .013f, .028f}, black);
    }

    // Exposed barrel, elevated gas tube, sloping gas block and muzzle nut.
    tube(.68f, 1.10f, .012f, .018f, .018f, steel);
    tube(.67f, .86f, .078f, .021f, .021f, edge);
    profile({{0, .006f, .82f},
             {0, .018f, .88f},
             {0, .098f, .859f},
             {0, .098f, .822f}},
            .061f, steel);
    tube(1.075f, 1.14f, .012f, .027f, .027f, black);
    tube(1.137f, 1.143f, .012f, .019f, .019f, edge);
    tube(1.143f, 1.146f, .012f, .012f, .012f, black); // dark bore

    // Tangent rear sight with open notch; front post and protective ears.
    profile({{0, .073f, .355f},
             {0, .073f, .455f},
             {0, .142f, .425f},
             {0, .142f, .365f}},
            .067f, black);
    block({-.047f, .135f, .363f}, {.036f, .031f, .018f}, steel);
    block({.011f, .135f, .363f}, {.036f, .031f, .018f}, steel);
    block({-.041f, .167f, .363f}, {.025f, .004f, .018f}, edge);
    block({.016f, .167f, .363f}, {.025f, .004f, .018f}, edge);
    block({-.032f, .013f, 1.002f}, {.064f, .089f, .036f}, steel);
    block({-.0045f, .101f, 1.012f}, {.009f, .066f, .014f}, black);
    // The curved protective ears form an open hood around the sight post.
    for (int i = 0; i < 12; ++i) {
      float a = PI * (.22f - 1.44f * i / 12);
      float b = PI * (.22f - 1.44f * (i + 1) / 12);
      V outerA{.044f * std::cos(a), .139f + .05f * std::sin(a), 1.006f};
      V outerB{.044f * std::cos(b), .139f + .05f * std::sin(b), 1.006f};
      V innerA{.033f * std::cos(a), .139f + .039f * std::sin(a), 1.006f};
      V innerB{.033f * std::cos(b), .139f + .039f * std::sin(b), 1.006f};
      V thickness{0, 0, .024f};
      quad(outerA, outerB, innerB, innerA, edge, .88f);
      quad(outerA + thickness, outerB + thickness, innerB + thickness,
           innerA + thickness, steel);
      quad(outerA, outerB, outerB + thickness, outerA + thickness, steel);
      quad(innerA, innerB, innerB + thickness, innerA + thickness, black);
    }

    // Compact gloved hands, kept below the receiver and sight line.
    block({.03f, -.282f, .007f}, {.089f, .137f, .11f}, glove);
    for (int i = 0; i < 3; ++i)
      block({-.048f, -.176f - i * .025f, .04f - i * .007f},
            {.092f, .019f, .03f}, gloveDark);
    block({-.115f, -.13f, .55f}, {.075f, .105f, .13f}, glove);
    for (int i = 0; i < 3; ++i)
      block({-.071f, -.09f + i * .023f, .58f}, {.027f, .018f, .078f},
            gloveDark);

    if (muzzleFlash) {
      // Short irregular star at the actual muzzle, in the weapon's transform.
      float z = 1.19f + recoil * .4f;
      quad({-.014f, .012f, z}, {-.12f, .045f, z + .02f}, {0, .042f, z + .09f},
           {.13f, -.025f, z + .02f}, {255, 167, 52});
      quad({-.025f, .012f, z}, {.01f, .15f, z + .02f}, {.024f, .012f, z + .06f},
           {-.015f, -.12f, z + .02f}, {255, 213, 103});
      tube(1.15f, 1.22f, .012f, .025f, .025f, {255, 241, 185});
    }
  }
};

void drawAK47(float aim, float sway, float reload, float recoil,
              bool muzzleFlash) {
  float hip = 1 - aim;
  AK47Model model{{.38f * hip,
                   -.205f * hip - .167f * aim + sway - .11f * reload,
                   .75f + .13f * aim - .045f * recoil},
                  -.23f * hip,
                  -.12f * hip + .45f * reload,
                  .025f * recoil};
  model.draw(.22f * reload, recoil, muzzleFlash);
}
