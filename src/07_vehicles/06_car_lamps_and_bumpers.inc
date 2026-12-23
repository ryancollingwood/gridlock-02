  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  // Headlamp: chrome bowls in a dark housing behind a clear, fluted lens. t runs round from the middle of the nose.
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0xb9bfc4, M_METAL, .22f, 0, .9f)) {
    vec3 c{};
    int nb = 0;
    for (auto &b : bulbs) {
      c += F(b.t, b.w, .02f);
      nb++;
    }
    o.head = c / (float)nb;
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      auto f = [&](float t, float w, float dp) { return F(t, w, dp); };
      if (!hi) {
        k.m.st = S(0xaab4ba, M_METAL, .10f, 0, .55f);
        k.grid(lin(t0, t1, 3), {w0, w1}, [&](float t, float w) { return F(t, w); });
        if (amber1 > amber0) {
          k.m.st = S(0xd87a1c, M_PLAIN, .2f);
          k.grid(lin(amber0, amber1, 1), {w0, w1}, [&](float t, float w) { return F(t, w, -.004f); });
        }
        return;
      }
      k.m.st = house;
      k.recess(t0, t1, w0, w1, dep, f, 6);
      for (auto &b : bulbs) {
        vec3 p = F(b.t, b.w, .012f);
        float r = b.r;
        k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
        k.turn(p - vec3{dep * .9f, 0, 0}, {1, 0, 0}, {{r * .16f, 0}, {r * .45f, dep * .12f}, {r * .75f, dep * .38f}, {r, dep * .86f}, {r * 1.06f, dep * .88f}},
               16);
        k.m.st = S(0xf2f4f6, M_PLAIN, .08f);
        k.m.ball(p - vec3{dep * .62f, 0, 0}, {.018f, .013f, .013f}, 8, 5);
      }
      if (amber1 > amber0) {
        k.m.st = S(0xd9791a, M_PLAIN, .16f);
        k.grid(lin(amber0, amber1, 5), lin(w0, w1, 1), [&](float t, float w) { return F(t, w, .006f); });
      }
    });
    if (hi)
      pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
        k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
        k.grid(lin(t0, t1, 10), lin(w0, w1, 2), [&](float t, float w) { return F(t, w, .001f + .0016f * sinf(t * 120)); });
      });
    pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
      k.m.st = S(0xfff3dc, M_GLOW, .5f, .55f);
      for (auto &b : bulbs) {
        vec3 p = F(b.t, b.w, .004f);
        k.turn(p, {1, 0, 0}, {{b.r * .92f, 0}, {.0001f, .004f}}, 12);
      }
    });
    if (amber1 > amber0)
      pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
        k.m.st = S(0xff9a1e, M_GLOW, .5f, .35f);
        k.grid(lin(amber0, amber1, 3), {w0 + .01f, w1 - .01f}, [&](float t, float w) { return F(t, w, -.005f); });
      });
  }
  // Tail lamp segment. c: 0 red (tail and brake), 1 amber (indicator), 2 white (reverse).
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true) {
    static const unsigned base[] = {0x8e0d14, 0xc46a12, 0xc9ced0};
    if (c == 0) o.tail = B((t0 + t1) * .5f, (w0 + w1) * .5f, 0);
    auto rib = [=](float t) { return ribs > 0 ? .0012f * sinf(t * ribs * 4) : 0; };
    both(o.body, [&](Pen &k) {
      k.m.st = S(base[c], M_PLAIN, .10f);
      if (hi) {
        k.grid(cuts(t0, t1, .022f), lin(w0, w1, 2), [&](float t, float w) { return B(t, w, .004f + rib(t)); });
        k.m.st = S(0x2a0608, M_PLAIN, .5f);
        k.recess(t0, t1, w0, w1, .02f, [&](float t, float w, float dp) { return B(t, w, dp); }, 3, false);
      } else
        k.grid({t0, (t0 + t1) / 2, t1}, {w0, w1}, [&](float t, float w) { return B(t, w); });
    });
    auto lit = [&](Mesh &l, Mesh &r, unsigned col, float e, float off, float sh_) {
      pair(l, r, [&](Pen &k) {
        k.m.st = S(col, M_GLOW, .5f, e);
        float mt = (t1 - t0) * sh_, mw = (w1 - w0) * sh_;
        k.grid(lin(t0 + mt, t1 - mt, 4), {w0 + mw, w1 - mw}, [&](float t, float w) { return B(t, w, -off); });
      });
    };
    if (c == 0) {
      if (low) lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, .0f, .004f, .04f);
      lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, .006f, .06f);
    } else if (c == 1)
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .30f, .006f, .05f);
    else
      lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, .006f, .05f);
  }
  // Bumper sweeping from the middle round the corner to the wheel arch. A hole is left for the intake.
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f) {
    const CarDef &c = sh.d;
    Mesh &d = o.part[rear ? VP_BUMP_R : VP_BUMP_F];
    float ax = rear ? c.axR : c.axF, L = sh.L, xe = ax + (rear ? -c.ra : c.ra), te = rear ? L - sh.uOf(xe) : sh.uOf(xe), tc = te * .72f;
    auto P = [&, rear](float t, float w, float dep) {
      if (t > tc) {
        float x = archX(w, rear, rear) + (rear ? -.006f : .006f), tt = rear ? L - sh.uOf(x) : sh.uOf(x);
        t = lerp(tc, tt, (t - tc) / (te - tc));
      }
      return rear ? B(t, w, dep - lipOut) : F(t, w, dep - lipOut);
    };
    both(d, [&](Pen &k) {
      k.m.st = f;
      Cuts U = cuts(0, te, step, {holeT, tc}), V = hi ? cuts(yb, yt, .07f, {h0, h1}) : cuts(yb, yt, .2f, {h0, h1});
      k.grid(
          U, V, [&](float t, float w) { return P(t, w, 0); }, 4 | 8 | 2,
          holeT <= 0 ? std::function<bool(int, int)>() : [&](int i, int j) { return U[i] < holeT - .001f && V[j] > h0 - .001f && V[j] < h1 - .001f; }, .05f);
      if (holeT > 0) {
        k.m.st = dark;
        k.recess(0, holeT, h0, h1, .07f, P, hi ? 5 : 2);
        if (hi) {
          k.m.st = trim;
          for (int i = 1; i < 4; i++) {
            float w = lerp(h0, h1, i / 4.f);
            k.grid(cuts(0, holeT, .2f), {w - .004f, w + .004f}, [&](float t, float ww) { return P(t, ww, .02f); });
          }
        }
      }
    });
    o.plateOn[rear] = rear ? VP_BUMP_R : VP_BUMP_F;
  }
  void chin(bool rear, float y0, float y1, Finish f) {  // dark valance under a bumper
    float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .02f;
    both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = f;
      k.grid(cuts(0, te, step), {y0, y1}, [&](float t, float w) {
        float in = .004f + .05f * (y1 - w) / (y1 - y0);
        return rear ? B(t, w, in) : this->F(t, w, in);
      });
    });
  }
  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0) {  // rubbing strip round a bumper
    if (!hi) return;
    float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .05f;
    both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = f;
      k.grid(cuts(t0, te, .16f), {0, 1, 2, 3}, [&](float t, float v) {
        static const float yy[] = {-.5f, -.34f, .34f, .5f}, oo[] = {.006f, 1, 1, .006f};
        int i = std::min(2, (int)clampf(v, 0, 3));
        float a = v - i, z = .010f + off * lerp(oo[i], oo[i + 1], a), y = w + h * lerp(yy[i], yy[i + 1], a);
        return rear ? B(t, y, -z) : this->F(t, y, -z);
      });
    });
  }
  // Panel between bumper and lid at nose or tail with rectangular openings cut in it.
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true) {  // hole: t0 t1 w0 w1
    std::vector<float> ue, we;
    for (auto &h : holes) {
      ue.push_back(h.x);
      ue.push_back(h.y);
      we.push_back(h.z);
      we.push_back(h.w);
    }
    auto mk = [&](float a, float b, float st, std::vector<float> &e) {
      std::sort(e.begin(), e.end());
      Cuts r{a};
      float at = a;
      e.push_back(b);
      for (float x : e)
        if (x > at + .002f && x <= b) {
          int m = std::max(1, (int)((x - at) / st + .5f));
          for (int i = 1; i <= m; i++) r.push_back(lerp(at, x, (float)i / m));
          at = x;
        }
      return r;
    };
    both(d, [&](Pen &k) {
      float um = rear ? sh.L - t0 : t0, y1 = sh.sh(um) - sh.d.rs, ex = PI / 2 * sh.d.rs;
      Cuts U = mk(t0, t1, step, ue), V = mk(w0, y1, hi ? .06f : .2f, we);
      float wm = w0;
      for (auto &h : holes) wm = std::max(wm, h.w);
      if (top)
        for (float a : hi ? Cuts{.33f, .66f, 1, 2} : Cuts{1, 2}) V.push_back(y1 + a);
      auto P = [&](float t, float w) {
        float u = rear ? sh.L - t : t, yy = sh.sh(u) - sh.d.rs;
        if (w > y1) {
          float a = w - y1;
          w = a <= 1 ? yy + ex * a : lerp(yy + ex, sh.wTop(u), a - 1);
        } else if (w > wm)
          w = wm + (w - wm) * (yy - wm) / (y1 - wm);
        return sh.tub(u, w);
      };
      std::vector<vec4> H(holes);
      k.m.st = f;
      k.grid(U, V, P, top ? 8 : 0, [&](int i, int j) {
        float a = (U[i] + U[i + 1]) / 2, b = (V[j] + V[j + 1]) / 2;
        for (auto &h : H)
          if (a > h.x && a < h.y && b > h.z && b < h.w) return true;
        return false;
      });
    });
  }
  // Grille in an opening: a dark box with bars. style 0 horizontal bars, 1 egg crate, 2 upright bars, 3 mesh.
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f) {
    both(o.body, [&](Pen &k) {
      k.m.st = dark;
      k.recess(t0, t1, w0, w1, dep, [&](float t, float w, float dp) { return F(t, w, dp); }, hi ? 3 : 1);
      if (!hi) {
        k.m.st = S(bar.col * .5f, bar.mat, bar.rough, 0, bar.param);
        k.grid({t0, t1}, {lerp(w0, w1, .35f), lerp(w0, w1, .65f)}, [&](float t, float w) { return F(t, w, .012f); });
        return;
      }
      k.m.st = bar;
      int nh = style == 2 ? 0 : style == 1 ? nb / 2 : nb, nv = style == 0 ? 0 : style == 2 ? nb : style == 1 ? nb : nb * 2;
      for (int i = 1; i <= nh; i++) {
        float w = lerp(w0, w1, i / (nh + 1.f)), h = .0035f;
        k.grid(lin(t0, t1, 3), {0, 1, 2}, [&](float t, float a) { return F(t, w + (a - 1) * h, a == 1 ? .008f : .016f); });
      }
      for (int i = 0; i < nv; i++) {
        float t = lerp(t0, t1, (i + .5f) / nv), h = .0035f;
        k.grid({0, 1, 2}, {w0, w1}, [&](float a, float w) { return F(t + (a - 1) * h, w, a == 1 ? .007f : .016f); });
      }
    });
  }
  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f) {  // bright frame round an opening
    if (hi)
      both(d, [&](Pen &k) {
        k.m.st = f;
        auto P = [&](float t, float w, float o_) { return rear ? B(t, w, -o_) : F(t, w, -o_); };
        for (int e = 0; e < 4; e++) {
          if (e == 2 && t0 <= 0) continue;
          bool h = e < 2;
          float a = e == 0 ? w0 - b : e == 1 ? w1 : e == 2 ? t0 - b : t1;
          k.grid(h ? lin(std::max(0.f, t0 - b), t1 + b, 6) : Cuts{0, .5f, 1}, h ? Cuts{0, .5f, 1} : lin(w0 - b, w1 + b, 2), [&](float u, float v) {
            float c = h ? v : u, z = off * (1 - 4 * (c - .5f) * (c - .5f)) + .001f;
            return h ? P(u, a + b * c, z) : P(a + b * c, v, z);
          });
        }
      });
  }

