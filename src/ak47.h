#pragma once

// The view model uses actual, shaded 3D surfaces, rendered by the same C
// rasterizer as the arena. Local +Z points down the barrel; +Y points up.
typedef struct {
  V origin;
  float yaw, roll, elevation;
} AK47Model;

V ak_transform(const AK47Model *model, V p) {
  float x = p.x * cosf(model->roll) - p.y * sinf(model->roll);
  float y = p.x * sinf(model->roll) + p.y * cosf(model->roll);
  float z = p.z * cosf(model->elevation) - y * sinf(model->elevation);
  y = p.z * sinf(model->elevation) + y * cosf(model->elevation);
  return v_add(model->origin,
               (V){x * cosf(model->yaw) + z * sinf(model->yaw), y,
                   z * cosf(model->yaw) - x * sinf(model->yaw)});
}

void ak_quad(const AK47Model *model, V a, V b, V c, V d, Color color,
             float shade) {
  face(ak_transform(model, a), ak_transform(model, b), ak_transform(model, c),
       ak_transform(model, d), rgb(color, shade), true);
}

// Extrude a convex outline in the Y/Z plane across the gun's width.
// Concave silhouettes (the magazine) are assembled from convex sections.
void ak_profile(const AK47Model *model, const V *outline, size_t count,
                float width, Color color, float centerX) {
  float left = centerX - width / 2, right = centerX + width / 2;
  for (size_t i = 1; i + 1 < count; ++i) {
    V a = outline[0], b = outline[i], c = outline[i + 1];
    ak_quad(model, (V){left, a.y, a.z}, (V){left, b.y, b.z},
            (V){left, c.y, c.z}, (V){left, c.y, c.z}, color, .82f);
    ak_quad(model, (V){right, a.y, a.z}, (V){right, b.y, b.z},
            (V){right, c.y, c.z}, (V){right, c.y, c.z}, color, .96f);
  }
  for (size_t i = 0; i < count; ++i) {
    V a = outline[i], b = outline[(i + 1) % count];
    float dy = b.y - a.y, dz = b.z - a.z;
    float shade = .78f + .3f * fabsf(dz) / MAX(.001f, sqrtf(dy * dy + dz * dz));
    ak_quad(model, (V){left, a.y, a.z}, (V){right, a.y, a.z},
            (V){right, b.y, b.z}, (V){left, b.y, b.z}, color, shade);
  }
}

void ak_block(const AK47Model *model, V p, V size, Color color) {
  float x = p.x, y = p.y, z = p.z;
  float X = x + size.x, Y = y + size.y, Z = z + size.z;
  ak_quad(model, (V){x, Y, z}, (V){X, Y, z}, (V){X, Y, Z}, (V){x, Y, Z}, color,
          1.18f);
  ak_quad(model, (V){x, y, z}, (V){X, y, z}, (V){X, Y, z}, (V){x, Y, z}, color,
          .72f);
  ak_quad(model, (V){x, y, Z}, (V){X, y, Z}, (V){X, Y, Z}, (V){x, Y, Z}, color,
          .88f);
  ak_quad(model, (V){x, y, z}, (V){x, y, Z}, (V){x, Y, Z}, (V){x, Y, z}, color,
          .80f);
  ak_quad(model, (V){X, y, z}, (V){X, y, Z}, (V){X, Y, Z}, (V){X, Y, z}, color,
          .98f);
  ak_quad(model, (V){x, y, z}, (V){X, y, z}, (V){X, y, Z}, (V){x, y, Z}, color,
          .62f);
}

// Faceted cylinders retain the low-poly style while making steel tubes
// and the rounded dust cover distinct from the rectangular receiver.
void ak_tube(const AK47Model *model, float z0, float z1, float centerY,
             float radiusX, float radiusY, Color color, int sides) {
  for (int i = 0; i < sides; ++i) {
    float a = 2 * PI * i / sides, b = 2 * PI * (i + 1) / sides;
    float x0 = cosf(a) * radiusX, y0 = centerY + sinf(a) * radiusY;
    float x1 = cosf(b) * radiusX, y1 = centerY + sinf(b) * radiusY;
    float shade = .84f + .28f * sinf((a + b) / 2);
    ak_quad(model, (V){x0, y0, z0}, (V){x1, y1, z0}, (V){x1, y1, z1},
            (V){x0, y0, z1}, color, shade);
    ak_quad(model, (V){0, centerY, z1}, (V){x0, y0, z1}, (V){x1, y1, z1},
            (V){x1, y1, z1}, color, .66f);
    ak_quad(model, (V){0, centerY, z0}, (V){x0, y0, z0}, (V){x1, y1, z0},
            (V){x1, y1, z0}, color, .78f);
  }
}

void ak_draw(const AK47Model *model, float magazineDrop, float recoil,
             bool muzzleFlash) {
  const Color steel = (Color){49, 55, 58}, edge = (Color){86, 92, 93},
              black = (Color){25, 29, 31};
  const Color wood = (Color){156, 73, 34}, woodLight = (Color){188, 100, 45},
              grain = (Color){104, 47, 25};
  const Color glove = (Color){53, 65, 54}, gloveDark = (Color){35, 43, 36};

  // Fixed wooden buttstock: narrow wrist, angled comb, broad dropped butt.
  ak_profile(model,
             (V[]){(V){0, .025f, -.04f}, (V){0, .025f, -.20f},
                   (V){0, -.025f, -.53f}, (V){0, -.20f, -.53f},
                   (V){0, -.18f, -.34f}, (V){0, -.065f, -.04f}},
             6, .125f, wood, 0);
  ak_block(model, (V){-.067f, -.205f, -.55f}, (V){.134f, .185f, .025f}, black);
  {
    float y_values[] = {-.065f, -.11f, -.145f};
    for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
      float y = y_values[y_index];
      float x_values[] = {-.063f, .063f};
      for (size_t x_index = 0; x_index < ARRAY_COUNT(x_values); ++x_index) {
        float x = x_values[x_index];
        ak_quad(model, (V){x, y, -.50f}, (V){x, y + .005f, -.49f},
                (V){x, y + .032f, -.29f}, (V){x, y + .026f, -.30f}, grain, 1);
      }
    }
  }
  ak_block(model, (V){-.058f, -.06f, -.065f}, (V){.116f, .105f, .075f}, steel);

  // Steel receiver, stepped trunnion, rounded removable top cover.
  ak_block(model, (V){-.057f, -.075f, 0}, (V){.114f, .12f, .43f}, steel);
  ak_tube(model, .015f, .405f, .045f, .059f, .041f, steel, 8);
  ak_block(model, (V){-.052f, -.055f, .40f}, (V){.104f, .13f, .065f}, edge);
  ak_block(model, (V){-.039f, .08f, .025f}, (V){.078f, .009f, .032f},
           edge); // cover latch
  {
    float side_values[] = {-1.f, 1.f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];

      float x = side * .058f;
      // Rivet heads and the receiver's long reinforcing seam.
      {
        float z_values[] = {.035f, .07f, .355f, .39f};
        for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
          float z = z_values[z_index];
          ak_block(model, (V){x - .003f, -.035f, z}, (V){.006f, .011f, .011f},
                   edge);
        }
      }
      ak_block(model, (V){x - .002f, -.063f, .08f}, (V){.004f, .006f, .265f},
               black);
    }
  }
  // Ejection port, bolt carrier and the protruding charging handle.
  ak_block(model, (V){.057f, .002f, .19f}, (V){.004f, .028f, .145f}, black);
  ak_block(model, (V){.060f, .008f, .205f}, (V){.006f, .012f, .108f}, edge);
  ak_block(model, (V){.059f, -.003f, .228f}, (V){.052f, .018f, .022f}, steel);
  ak_block(model, (V){.095f, -.006f, .225f}, (V){.022f, .025f, .028f}, black);
  // Selector lever on the right face.
  ak_quad(model, (V){.060f, -.033f, .10f}, (V){.060f, -.025f, .10f},
          (V){.060f, .016f, .31f}, (V){.060f, .007f, .31f}, edge, 1);

  // Pistol grip leans back, separate from the open trigger guard.
  ak_profile(model,
             (V[]){(V){0, -.075f, .085f}, (V){0, -.075f, .16f},
                   (V){0, -.31f, .095f}, (V){0, -.30f, .005f}},
             4, .076f, wood, 0);
  {
    float y_values[] = {-.17f, -.20f, -.23f, -.26f};
    for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
      float y = y_values[y_index];
      float side_values[] = {-1.f, 1.f};
      for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
           ++side_index) {
        float side = side_values[side_index];

        float z = .085f + (y + .075f) * .28f;
        ak_quad(model, (V){side * .0385f, y, z - .032f},
                (V){side * .0385f, y + .004f, z - .032f},
                (V){side * .0385f, y + .004f, z + .029f},
                (V){side * .0385f, y, z + .029f}, grain, 1);
      }
    }
  }
  ak_block(model, (V){-.031f, -.091f, .155f}, (V){.062f, .016f, .118f}, black);
  ak_block(model, (V){-.030f, -.165f, .163f}, (V){.060f, .014f, .105f}, steel);
  ak_block(model, (V){-.030f, -.165f, .254f}, (V){.060f, .084f, .014f}, steel);
  ak_profile(model,
             (V[]){(V){0, -.08f, .20f}, (V){0, -.08f, .21f},
                   (V){0, -.132f, .194f}, (V){0, -.139f, .177f},
                   (V){0, -.128f, .178f}},
             5, .013f, black, 0);

  // The signature forward-curving, ribbed 30-round steel magazine.
  for (int i = 0; i < 8; ++i) {
    float t = i / 8.f, u = (i + 1) / 8.f;
    float y0 = -.075f - .34f * t - magazineDrop;
    float y1 = -.075f - .34f * u - magazineDrop;
    float z0 = .32f + .17f * t * t, z1 = .32f + .17f * u * u;
    ak_profile(model,
               (V[]){(V){0, y0, z0 - .068f}, (V){0, y0, z0 + .068f},
                     (V){0, y1, z1 + .062f}, (V){0, y1, z1 - .062f}},
               4, .082f, steel, 0);
    // Raised longitudinal ribs follow the curvature on both broad sides.
    {
      float side_values[] = {-1.f, 1.f};
      for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
           ++side_index) {
        float side = side_values[side_index];
        float offset_values[] = {-.043f, -.014f, .015f, .044f};
        for (size_t offset_index = 0; offset_index < ARRAY_COUNT(offset_values);
             ++offset_index) {
          float offset = offset_values[offset_index];

          float x = side * .042f;
          ak_quad(model, (V){x, y0, z0 + offset},
                  (V){x, y0, z0 + offset + .005f},
                  (V){x, y1, z1 + offset + .005f}, (V){x, y1, z1 + offset},
                  edge, .85f);
        }
      }
    }
  }
  ak_block(model, (V){-.046f, -.43f - magazineDrop, .424f},
           (V){.092f, .018f, .135f}, black);
  ak_block(model, (V){-.047f, -.102f - magazineDrop, .25f},
           (V){.094f, .027f, .14f}, black);

  // Reddish laminated upper/lower handguards, divided by steel retainers.
  ak_profile(model,
             (V[]){(V){0, -.035f, .465f}, (V){0, .018f, .465f},
                   (V){0, .026f, .64f}, (V){0, .005f, .72f},
                   (V){0, -.045f, .72f}},
             5, .128f, woodLight, 0);
  ak_tube(model, .47f, .68f, .071f, .049f, .033f, wood, 8);
  ak_block(model, (V){-.07f, -.046f, .455f}, (V){.14f, .09f, .022f}, black);
  ak_block(model, (V){-.065f, -.044f, .703f}, (V){.13f, .115f, .023f}, steel);
  {
    float side_values[] = {-1.f, 1.f};
    for (size_t side_index = 0; side_index < ARRAY_COUNT(side_values);
         ++side_index) {
      float side = side_values[side_index];

      float x = side * .0645f;
      {
        float y_values[] = {-.027f, -.012f, .003f};
        for (size_t y_index = 0; y_index < ARRAY_COUNT(y_values); ++y_index) {
          float y = y_values[y_index];
          ak_quad(model, (V){x, y, .485f}, (V){x, y + .004f, .485f},
                  (V){x, y + .008f, .69f}, (V){x, y + .004f, .69f}, grain, 1);
        }
      }
      {
        float z_values[] = {.50f, .55f, .60f};
        for (size_t z_index = 0; z_index < ARRAY_COUNT(z_values); ++z_index) {
          float z = z_values[z_index];
          ak_block(model, (V){side * .050f - .003f, .059f, z},
                   (V){.006f, .013f, .028f}, black);
        }
      }
    }
  }

  // Exposed barrel, elevated gas tube, sloping gas block and muzzle nut.
  ak_tube(model, .68f, 1.10f, .012f, .018f, .018f, steel, 8);
  ak_tube(model, .67f, .86f, .078f, .021f, .021f, edge, 8);
  ak_profile(model,
             (V[]){(V){0, .006f, .82f}, (V){0, .018f, .88f},
                   (V){0, .098f, .859f}, (V){0, .098f, .822f}},
             4, .061f, steel, 0);
  ak_tube(model, 1.075f, 1.14f, .012f, .027f, .027f, black, 8);
  ak_tube(model, 1.137f, 1.143f, .012f, .019f, .019f, edge, 8);
  ak_tube(model, 1.143f, 1.146f, .012f, .012f, .012f, black, 8); // dark bore

  // Tangent rear sight with open notch; front post and protective ears.
  ak_profile(model,
             (V[]){(V){0, .073f, .355f}, (V){0, .073f, .455f},
                   (V){0, .142f, .425f}, (V){0, .142f, .365f}},
             4, .067f, black, 0);
  ak_block(model, (V){-.047f, .135f, .363f}, (V){.036f, .031f, .018f}, steel);
  ak_block(model, (V){.011f, .135f, .363f}, (V){.036f, .031f, .018f}, steel);
  ak_block(model, (V){-.041f, .167f, .363f}, (V){.025f, .004f, .018f}, edge);
  ak_block(model, (V){.016f, .167f, .363f}, (V){.025f, .004f, .018f}, edge);
  ak_block(model, (V){-.032f, .013f, 1.002f}, (V){.064f, .089f, .036f}, steel);
  ak_block(model, (V){-.0045f, .101f, 1.012f}, (V){.009f, .066f, .014f}, black);
  // The curved protective ears form an open hood around the sight post.
  for (int i = 0; i < 12; ++i) {
    float a = PI * (.22f - 1.44f * i / 12);
    float b = PI * (.22f - 1.44f * (i + 1) / 12);
    V outerA = (V){.044f * cosf(a), .139f + .05f * sinf(a), 1.006f};
    V outerB = (V){.044f * cosf(b), .139f + .05f * sinf(b), 1.006f};
    V innerA = (V){.033f * cosf(a), .139f + .039f * sinf(a), 1.006f};
    V innerB = (V){.033f * cosf(b), .139f + .039f * sinf(b), 1.006f};
    V thickness = (V){0, 0, .024f};
    ak_quad(model, outerA, outerB, innerB, innerA, edge, .88f);
    ak_quad(model, v_add(outerA, thickness), v_add(outerB, thickness),
            v_add(innerB, thickness), v_add(innerA, thickness), steel, 1);
    ak_quad(model, outerA, outerB, v_add(outerB, thickness),
            v_add(outerA, thickness), steel, 1);
    ak_quad(model, innerA, innerB, v_add(innerB, thickness),
            v_add(innerA, thickness), black, 1);
  }

  // Compact gloved hands, kept below the receiver and sight line.
  ak_block(model, (V){.03f, -.282f, .007f}, (V){.089f, .137f, .11f}, glove);
  for (int i = 0; i < 3; ++i)
    ak_block(model, (V){-.048f, -.176f - i * .025f, .04f - i * .007f},
             (V){.092f, .019f, .03f}, gloveDark);
  ak_block(model, (V){-.115f, -.13f, .55f}, (V){.075f, .105f, .13f}, glove);
  for (int i = 0; i < 3; ++i)
    ak_block(model, (V){-.071f, -.09f + i * .023f, .58f},
             (V){.027f, .018f, .078f}, gloveDark);

  if (muzzleFlash) {
    // Short irregular star at the actual muzzle, in the weapon's transform.
    float z = 1.19f + recoil * .4f;
    ak_quad(model, (V){-.014f, .012f, z}, (V){-.12f, .045f, z + .02f},
            (V){0, .042f, z + .09f}, (V){.13f, -.025f, z + .02f},
            (Color){255, 167, 52}, 1);
    ak_quad(model, (V){-.025f, .012f, z}, (V){.01f, .15f, z + .02f},
            (V){.024f, .012f, z + .06f}, (V){-.015f, -.12f, z + .02f},
            (Color){255, 213, 103}, 1);
    ak_tube(model, 1.15f, 1.22f, .012f, .025f, .025f, (Color){255, 241, 185},
            8);
  }
}

void drawAK47(float aim, float sway, float reload, float recoil,
              bool muzzleFlash) {
  float hip = 1 - aim;
  AK47Model model = {(V){.38f * hip,
                         -.205f * hip - .167f * aim + sway - .11f * reload,
                         .75f + .13f * aim - .045f * recoil},
                     -.23f * hip, -.12f * hip + .45f * reload, .025f * recoil};
  ak_draw(&model, .22f * reload, recoil, muzzleFlash);
}
