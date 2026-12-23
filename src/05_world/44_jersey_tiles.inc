  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine) {
    const float Y = NJ_Y, HW = NJ_HW, xe = NjLand::CX0, ZN = NJ_ST[0] - HW, ZS = NJ_ST[9] + HW;
    bank(t, fine);
    lowBank(t, fine);
    noiseWall(t, fine);
    if (t.x0 >= xe) return;
    const float px1 = std::min(t.x1, xe);
    MB m = mb();
    const Finish pave = S(0xb0a99c, M_SIDEWALK, .92f);
    // open country north and south of the town, and round the quarry
    auto land = [&](float a, float b, float c, float d) { grass(std::max(a, t.x0), std::min(b, px1), std::max(c, t.z0), std::min(d, t.z1), Y); };
    land(-1960, xe, -1500, ZN);
    if (t.z1 > ZS) {
      land(-1960, xe, ZS, PIT_Z0);
      land(-1960, PIT_X0, PIT_Z0, PIT_Z1);
      land(PIT_X1, xe, PIT_Z0, PIT_Z1);
      land(-1960, xe, PIT_Z1, 1200);
      quarry(t, fine);
      m.st = S(0x9a7448, M_ROOF, .95f);
      if (t.has(-1790, 425)) {
        m.quad({-1806, Y + .02f, 453}, {-1794, Y + .02f, 453}, {-1735, Y + .02f, 412}, {-1747, Y + .02f, 405});
        m.quad({-1747, Y + .02f, 405}, {-1735, Y + .02f, 412}, {-1733.5f, Y + .02f, 400}, {-1746.5f, Y + .02f, 400});
      }
    }
    woods(t, -1960, -1392, -1500, ZN - 5, Y, 12, fine);
    woods(t, -1960, -1392, 775, 1200, Y, 12, fine);
    woods(t, -1560, -1392, ZS + 8, 775, Y, 11, fine);
    woods(t, -1960, -1826, ZS + 8, 775, Y, 11, fine);
    if (fine && t.meets(-1960, -1392, ZS, PIT_Z1 + 4)) {
      auto pf = [&](vec3 a, vec3 b) {
        vec3 d = norm(b - a);
        float L = len(b - a);
        for (float s = 0; s < L; s += 24) {
          vec3 p = a + d * s, q = a + d * std::min(L, s + 24);
          vec3 c = (p + q) * .5f;
          if (t.has(c.x, c.z)) {
            fence(p, q, 1.8f);
          }
        }
      };
      pf({PIT_X0 + 24, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z0 - 2});
      pf({PIT_X1 + 2, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z1 + 2});
    }
    // the street grid
    std::vector<float> avs(NJ_AV, NJ_AV + 3), sts(NJ_ST, NJ_ST + 10);
    for (int i = 0; i < 3; i++) street_(t, {NJ_AV[i], Y, ZN}, {NJ_AV[i], Y, ZS}, HW, sts, fine);
    for (int k = 0; k < 10; k++) {
      for (int i = 0; i < 2; i++) {
        bool toll = k == 2 && i == 0;
        street_(t, {NJ_AV[i + 1] + HW, Y, NJ_ST[k]}, {NJ_AV[i] - HW, Y, NJ_ST[k]}, toll ? TOLL_HW : HW, {NJ_AV[i], NJ_AV[i + 1]}, fine);
      }
    }
    street_(t, {-1960, Y, BR_Z}, {NJ_AV[2] - HW, Y, BR_Z}, 8, {NJ_AV[2]}, fine);
    street_(t, {NJ_AV[0] + HW, Y, BR_Z}, {BR_X2 + 1, Y, BR_Z}, BR_HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[8]}, {xe, Y, NJ_ST[8]}, HW, {}, false);
    street_(t, {NJ_AV[0] + HW, Y, NJ_ST[4]}, {xe, Y, NJ_ST[4]}, 5, {}, false);
    for (int i = 0; i < 3; i++)
      for (int k = 0; k < 10; k++) {
        vec3 n{NJ_AV[i], Y, NJ_ST[k]};
        if (!t.has(n.x, n.z) || !fine) continue;
        bool sig = (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5));
        if (sig) {
          float e = k != 2 ? HW + 5 : i == 0 ? 19 : i == 1 ? TOLL_HW : HW + 5, w = k == 2 && i == 0 ? TOLL_HW : k == 2 && i == 2 ? 8 : HW;
          prop(PR_SIGNAL, {n.x + HW + .8f, Y, n.z + e + .8f}, PI);
          prop(PR_SIGNAL, {n.x - HW - .8f, Y, n.z - w - .8f}, 0);
        } else {
          for (float s : {-1.f, 1.f}) {
            vec3 q{n.x + s * (HW + 1.2f), Y + CURB, n.z - s * (HW + 5)};
            if (i == 0 && s > 0 && q.x > NJ_AV[0]) continue;
            m.st = S(0x9aa0a2, M_METAL, .5f);
            m.cyl(q, q + vec3{0, 2.6f, 0}, .035f, .035f, 6);
            decal(m, q + vec3{-.38f * -s, 1.85f, s * .05f}, {-s * .76f, 0, 0}, {0, .76f, 0}, tStop);
            solid(SOL_CYL, q, {.05f, 0, .05f}, 0, q.y, q.y + 2.6f, q.y + 2.6f, SF_METAL, true);
          }
        }
      }
    // blocks
    struct Bk {
      int c, k;
      Rect r;
    };
    std::vector<Bk> bk;
    for (int k = 0; k < 9; k++) {
      float a = NJ_ST[k] + HW, b = NJ_ST[k + 1] - HW;
      bk.push_back({0, k, {NJ_AV[1] + HW, NJ_AV[0] - HW, k == 2 ? BR_Z + TOLL_HW : a, k == 1 ? BR_Z - TOLL_HW : b}});
      bk.push_back({1, k, {NJ_AV[2] + HW, NJ_AV[1] - HW, a, b}});
      bk.push_back({2,
                    k,
                    {-1960, NJ_AV[2] - HW,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + 8
                     : k == 1 ? NJ_ST[1]
                              : NJ_ST[k],
                     k == 1   ? BR_Z - 8
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
      bk.push_back({3,
                    k,
                    {NJ_AV[0] + HW, xe,
                     k == 0   ? ZN
                     : k == 2 ? BR_Z + BR_HW
                     : k == 4 ? NJ_ST[4] + 5
                     : k == 8 ? NJ_ST[8] + HW
                              : NJ_ST[k],
                     k == 1   ? BR_Z - BR_HW
                     : k == 3 ? NJ_ST[4] - 5
                     : k == 7 ? NJ_ST[8] - HW
                     : k == 8 ? ZS
                              : NJ_ST[k + 1]}});
    }
    for (auto &q : bk) {
      const Rect &b = q.r;
      if (!t.meets(b.x0 - 3, b.x1 + 3, b.z0 - 3, b.z1 + 3)) continue;
      const float y = Y + CURB;
      int id = q.c * 10 + q.k;
      const bool lotted = id == 2 || id == 11 || id == 12 || id == 17 || id == 18;
      Rect bed{b.x0 + 3.4f, b.x1 - 3.4f, b.z0 + 3.4f, b.z1 - 3.4f};
      if (q.c == 2) bed = {b.x0, b.x1 - 3.4f, b.z0 + (q.k == 0 || q.k == 2 ? 3.4f : 0), b.z1 - (q.k == 1 || q.k == 8 ? 3.4f : 0)};
      if (q.c == 3) bed = {b.x0 + 4.4f, b.x1, b.z0 + 1, b.z1 - 1};
      slabIn(t, b.x0, b.x1, b.z0, b.z1, Y, pave, fine, &bed, lotted ? S(0x48484a, M_ASPHALT, .95f) : S(q.k & 1 ? 0x62723e : 0x64763e, M_GRASS, .95f));
      vec3 c{(b.x0 + b.x1) * .5f, y, (b.z0 + b.z1) * .5f};
      switch (id) {
        case 1:
          motel(t, {b.x0 + 40, y, b.z0 + 24}, fine);
          homes(t, {b.x0, b.x0 + 76, b.z0 + 62, b.z1}, id, fine, 4 | 8);
          homes(t, {b.x0 + 78, b.x1, b.z0, b.z0 + 42}, id + 50, fine, 1);
          gasStation(t, {b.x1 - 25, y, b.z1 - 21}, fine);
          break;
        case 2:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 4, b.z1 - 50}, y, .35f, 7, fine, {b.z0 + 40, b.z0 + 54});
          diner(t, {b.x1 - 30, y, b.z0 + 22}, fine);
          carWash(t, {b.x0 + 26, y, b.z0 + 16}, fine);
          homes(t, {b.x0, b.x1, b.z1 - 45, b.z1}, id, fine, 2);
          break;
        case 5:
          church(t, {b.x1 - 24, y, b.z0 + 32}, fine);
          homes(t, {b.x0, b.x1, b.z0 + 60, b.z1}, id, fine, 2 | 4 | 8);
          homes(t, {b.x0, b.x0 + 62, b.z0, b.z0 + 60}, id + 50, fine, 1);
          break;
        case 7:
          ballPark(t, b, fine);
          break;
        case 11:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 28, b.z1 - 4}, y, .42f, 11, fine, {b.z0 + 44, b.z0 + 56, b.z0 + 74, b.z0 + 86, b.z0 + 104, b.z0 + 116});
          stripMall(t, {c.x, y, b.z0 + 24}, 126, fine);
          if (t.has(b.x1 - 12, b.z1 - 10)) poleSign({b.x1 - 12, y, b.z1 - 10}, 0, 6, 7, tTown[22], 6, fine);
          if (fine) {
            for (float x = b.x0 + 24; x < b.x1; x += 38)
              for (float z : {b.z0 + 65, b.z0 + 95})
                if (t.has(x, z)) prop(PR_LAMP, {x, Y, z}, PI / 2);
            if (t.has(c.x + 30, b.z0 + 95)) kicker(c.x + 30, b.z0 + 95, PI / 2, 2.6f, 1.8f, 1.2f, y + .03f);
          }
          break;
        case 12:
          mainStreet(t, {b.x0 + 3.4f, y, b.z0 + 5}, {0, 0, 1}, {-1, 0, 0}, b.z1 - b.z0 - 10, 21, fine);
          mainStreet(t, {b.x1 - 3.4f, y, b.z1 - 5}, {0, 0, -1}, {1, 0, 0}, b.z1 - b.z0 - 10, 33, fine);
          mainStreet(t, {b.x0 + 24, y, b.z1 - 3.4f}, {1, 0, 0}, {0, 0, 1}, b.x1 - b.x0 - 48, 47, fine);
          carPark(t, {b.x0 + 24, b.x1 - 24, b.z0 + 4, b.z1 - 24}, y, .5f, 12, fine, {b.z0 + 20, b.z0 + 34, b.z0 + 58, b.z0 + 72});
          break;
        case 14:
          if (t.has(b.x0 + 34, b.z0 + 40)) townTower({b.x0 + 34, y, b.z0 + 40}, fine);
          fireHouse(t, {b.x1 - 30, y, b.z1 - 20}, fine);
          skatePark(t, {b.x1 - 21.6f, y, b.z0 + 79}, fine);
          homes(t, {b.x0 + 66, b.x1, b.z0, b.z0 + 60}, id, fine, 1);
          homes(t, {b.x0, b.x1 - 62, b.z0 + 80, b.z1}, id + 50, fine, 2);
          break;
        case 17:
          bodyShop(t, b, fine);
          break;
        case 18:
          carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 60, b.z0 + 84}, y, .4f, 18, fine, {b.z0 + 66, b.z0 + 78});
          for (int s = 0; s < 2; s++) {
            float z0 = s ? b.z0 + 90 : b.z0 + 8, z1 = z0 + 48;
            vec3 mid{c.x, y, (z0 + z1) * .5f};
            if (t.has(mid.x, mid.z)) {
              shed(b.x0 + 12, b.x1 - 12, z0, z1, y, 9.5f, s ? 0x7a8a8c : 0xb0a088, 0x4a4a48, fine, true);
              docks({s ? b.x1 - 14 : b.x0 + 14, y, s ? z0 : z1}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f}, b.x1 - b.x0 - 28, 10, 4.4f, 4.2f,
                    fine ? 2 : -1);
              say(32 + s, {b.x0 + 30, y + 6.4f, z1 + .1f}, {18, 0, 0}, 3);
              billboard({c.x, y + 9.5f, mid.z}, 16, 7, s ? PI / 2 : -PI / 2, 3 + s, 2.4f);
            }
          }
          homes(t, {b.x0, b.x1, b.z1 - 42, b.z1}, id, fine, 2);
          break;
        default:
          if (q.c == 2) {
            homes(t, {b.x0, b.x1, b.z0, b.z1}, id, fine, 8);
            if (q.k != 2 && q.k != 3)
              homes(t, {-1960, -1826, b.z0, b.z1}, id + 50, fine, 8);
            else {
              woods(t, -1960, -1834, b.z0 + 2, b.z1 - 2, y, 11, fine);
              site(t, fine);
            }
          } else if (q.c == 3) {
            for (float z = b.z0 + 6; z < b.z1 - 4; z += fine ? 10.f : 15.f) {
              Rng r((int)(z * 13));
              float gx = -1392 - r.r(0, 12);
              if (t.has(gx, z) && fabsf(z + 560) > 30) grove(gx, y, z, r.r(6, 9.5f), fall(r), (int)(z * 3) & 1023, fine);
            }
          } else
            homes(t, b, id, fine);
      }
    }
    tollPlaza(t, fine);
    overpass(t, fine);
    lookout(t, fine);
    greenGantry(t, fine);
    // railing along the brink, with one gap where Duer Place runs out over the edge
    if (px1 > -1400) {
      std::vector<vec3> p;
      auto put = [&]() {
        if (p.size() > 1) {
          Way w(p);
          if (fine) {
            MB q = mb();
            for (size_t i = 0; i + 1 < p.size(); i++) {
              q.st = S(0x2c3a34, M_METAL, .5f, 0, .3f);
              strut(q, p[i] + vec3{0, 1.05f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, .08f, .06f);
              strut(q, p[i] + vec3{0, .25f, 0}, p[i + 1] + vec3{0, .25f, 0}, .04f, .05f);
              for (int k = 0; k < 6; k++) q.box(lerp(p[i], p[i + 1], k / 6.f) + vec3{0, .54f, 0}, {.018f, .52f, .018f}, 12);
              slope(p[i], p[i + 1], .06f, .2f, 1.06f, SF_METAL, true);
            }
            std::vector<vec3> e;
            for (vec3 v : p) e.push_back(v + vec3{0, 1.09f, 0});
            rail(e, SF_METAL, "Palisade Railing");
          } else {
            MB q = mb();
            q.st = S(0x2c3a34, M_METAL, .5f);
            for (size_t i = 0; i + 1 < p.size(); i++)
              q.quad(p[i] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, p[i] + vec3{0, 1.05f, 0});
          }
        }
        p.clear();
      };
      const float st = fine ? 2.5f : 15.f;
      for (float z = t.z0; z <= t.z1 + .01f; z += st) {
        bool gap = fabsf(z - BR_Z) < 17 || fabsf(z - NJ_ST[4]) < 5.5f || (z > 188 && z < 212) || z < ZN || z > ZS;
        if (gap) {
          put();
          continue;
        }
        p.push_back({std::min(brink(z) - .8f, -1377.f), Y, z});
      }
      put();
    }
    if (t.has(-1384, NJ_ST[4])) {
      float bx = brink(NJ_ST[4]);
      MB q = mb();
      vec3 a{bx - 15, Y + .02f, NJ_ST[4]}, b{bx + .6f, Y + 3.4f, NJ_ST[4]};
      Way w({a, b});
      ribbon(w, 0, 1, -4, 4, .02f, S(0xc49a62, M_PLY, .6f));
      q.st = S(0x8d6a40, M_WOOD, .8f);
      for (float s : {-4.f, 4.f}) q.quad({a.x, Y, a.z + s}, {b.x, Y, b.z + s}, {b.x, b.y, b.z + s}, {a.x, a.y, a.z + s});
      q.quad({b.x, Y - 2, b.z + 4}, {b.x, Y - 2, b.z - 4}, {b.x, b.y, b.z - 4}, {b.x, b.y, b.z + 4});
      for (int k = 0; k < 7; k++) {
        q.st = S(k & 1 ? 0xf2efe8 : 0xd8301f, M_PLAIN, .6f);
        q.quad({b.x - .5f, b.y + .02f - .11f, b.z - 4 + (k + 1) * 8 / 7.f}, {b.x, b.y + .03f, b.z - 4 + (k + 1) * 8 / 7.f},
               {b.x, b.y + .03f, b.z - 4 + k * 8 / 7.f}, {b.x - .5f, b.y + .02f - .11f, b.z - 4 + k * 8 / 7.f});
      }
      if (fine) {
        slope(a, b, 4, 2, .02f, SF_WOOD);
        for (float s : {-5.5f, 5.5f}) {
          prop(PR_SAWHORSE, {-1405, Y, NJ_ST[4] + s}, 0);
          prop(PR_CONE, {a.x, Y, a.z + s * .9f});
        }
      }
    }
    if (!fine) return;
    for (int i = 0; i < 3; i++) {
      poleLine(t, {NJ_AV[i] - HW - .7f, Y + CURB, ZN + 6}, {NJ_AV[i] - HW - .7f, Y + CURB, ZS - 6}, 0, i * 50, sts);
    }
    for (int k = 0; k < 10; k++)
      for (int i = 0; i < 2; i++) {
        float a = NJ_AV[i + 1] + HW + 12, b = NJ_AV[i] - HW - 12, hw = k == 2 && i == 0 ? TOLL_HW : HW;
        Rng r(k * 7 + i);
        for (float x = a; x < b; x += 14) {
          float z = NJ_ST[k] + hw + 1.3f;
          if (t.has(x, z)) {
            if ((int)((x - a) / 14) % 3 == 0)
              prop(PR_LAMP, {x, Y, z - .7f}, -PI / 2);
            else if (hw < 10)
              grove(x, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x + z) & 1023, true);
          }
          z = NJ_ST[k] - hw - 1.3f;
          if (t.has(x + 7, z)) {
            if (r.chance(.2f))
              prop(PR_HYDRANT, {x + 7, Y + CURB, z + .4f});
            else if (hw < 10)
              grove(x + 7, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x - z) & 1023, true);
          }
        }
      }
    for (float z = ZN + 20; z < ZS; z += 36)
      if (t.has(-1408, z) && fabsf(z - BR_Z) > 14 && fabsf(z - NJ_ST[8]) > 9 && fabsf(z - NJ_ST[4]) > 9) {
        prop(PR_LAMP, {NJ_AV[0] + HW + .5f, Y, z}, PI);
        prop(PR_BENCH, {-1389, Y + CURB, z + 12}, PI / 2);
      }
  }
  void jerseyNear(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, true); }
  void jerseyFar(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, false); }
