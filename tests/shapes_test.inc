// ---- shapes ----------------------------------------------------------------------
static Edit shapeAt(int ready, vec3 p) {
  Edit e;
  e.kind = ED_SHAPE, e.p = p, e.size = READY[ready].size, e.shape = readyShape(ready);
  return e;
}
// Any outline and any profile. Most of what comes out can be built; the rest has to be refused, and with a reason.
static Edit anyShape(Rng &r, vec3 around, float R) {
  Edit e = shapeAt(r.i(RS_N), around + vec3{r.r(-R, R), r.r(0, 5), r.r(-R, R)});
  e.yaw = r.r(-9, 9);
  e.size = {r.r(.5f, 16), r.r(.2f, 12), r.r(.5f, 16)};
  Shape &s = e.shape;
  s.wear(r.i(SHAPE_LOOK_N));
  s.colour = r.i(1 << 24);
  if (r.i(2)) {
    s.corners = 3 + r.i(8);
    const float a0 = r.r(0, TAU);
    for (int i = 0; i < s.corners; i++) {
      const float a = a0 + (i + r.r(-.3f, .3f)) * TAU / s.corners, d = r.r(500, 1000);
      s.corner[i] = {(int16_t)lroundf(cosf(a) * d), (int16_t)lroundf(sinf(a) * d), (int16_t)(r.i(3) ? 0 : r.i(700) - 250)};
    }
  }
  if (r.i(2)) {
    s.rises = 1 + r.i(4);
    int h = 0;
    for (int i = 0; i < s.rises; i++) {
      h = i + 1 == s.rises ? 1000 : std::min(1000, h + r.i(3) * r.i(400));
      s.rise[i] = {(int16_t)(r.i(8) ? 200 + r.i(1000) : 0), (int16_t)h, (int16_t)(r.i(2) ? 0 : r.i(900) - 300)};
      if (!s.rise[i].w && i + 1 < s.rises) s.rise[i].w = 700;
    }
    s.across = r.i(3) == 0;
  }
  return e;
}
static std::string levelWith(const std::string &lines) { return "gridlock-level 1\nid 00000000000000a1\nname T\ncity newyork\nnext 1100\n" + lines + "\nend\n"; }

// What is drawn, asked from above and from any side.
struct Drawn {
  const Mesh &m;
  float ray(vec3 o, vec3 d, float best) const {
    for (size_t i = 0; i + 2 < m.i.size(); i += 3) {
      const vec3 a = m.v[m.i[i]].p, e = m.v[m.i[i + 1]].p - a, f = m.v[m.i[i + 2]].p - a, p = cross(d, f), t = o - a, q = cross(t, e);
      const float k = dot(e, p);
      if (fabsf(k) < 1e-9f) continue;
      const float u = dot(t, p) / k, v = dot(d, q) / k, w = dot(f, q) / k;
      if (u >= -1e-5f && v >= -1e-5f && u + v <= 1.00001f && w > 0) best = std::min(best, w);
    }
    return best;
  }
};
static void testShapeModel(int seed) {
  Rng r((uint32_t)seed);
  std::string why;
  Edit d;
  for (int i = 0; i < RS_N; i++) {
    Edit e = shapeAt(i, {1, 2, 3});
    const char *no = Level::check(e);
    check(!no && e.solids > 0, std::string(READY[i].name) + " can be built: " + (no ? no : ""));
    e.id = 1000 + i;
    check(Level::one(Level::line(e), d, why) && d == e, "and comes back from its line: " + Level::line(e));
    printf("%-7s %3d solids  %s\n", READY[i].name, e.solids, Level::line(e).c_str());
  }
  // From the file and back.
  int good = 0, bad = 0;
  std::map<std::string, int> reason;
  size_t longest = 0;
  std::vector<Edit> all;
  for (int i = 0; i < 4000; i++) {
    Edit e = anyShape(r, {0, 3, 0}, 60);
    e.id = 1000 + i;
    if (const char *no = Level::check(e)) {
      bad++, reason[no]++;
      continue;
    }
    good++;
    Edit q = e;
    check(!Level::check(q) && q == e, "what has been checked stays as it is");
    const std::string s = Level::line(e);
    longest = std::max(longest, s.size());
    check(Level::one(s, d, why) && d == e && d.reach.x == e.reach.x && d.solids == e.solids, "a shape comes back from its line: " + s + " " + why);
    all.push_back(e);
  }
  printf("%d shapes can be built, %d cannot; the longest line has %d letters\n", good, bad, (int)longest);
  for (auto &q : reason) printf("  %4d %s\n", q.second, q.first.c_str());
  check(good > 1500 && bad > 50, "there are both");
  const std::string dome = "shape 1041 1.000 2.000 3.000 yaw 0.000 size 14.000 7.000 14.000 look copper 6f9a86 plan round rise 0,1000,414";
  check(Level::one(dome, d, why) && Level::line(d) == dome, "the example of the plan is one: " + why);
  for (const char *no : {"shape 1041 1 2 3 yaw 0 size 14 7 14 look gold 6f9a86 plan round", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a8 plan round",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan 0,0 1,1",
                         "shape 1041 1 2 3 yaw 0 size 41 7 14 look stone 6f9a86 plan round", "shape 1041 1 2 3 yaw 0 size 14 nan 14 look stone 6f9a86 plan round",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round rise", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round rise 0,900",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round rise 500,900 400,800 0,1000",
                         "shape 1041 1 2 3 yaw 0 size 30 7 30 look stone 6f9a86 plan round rise 1500,1000", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round rise 0,1000,1001",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round across", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round rise 0,1000 over",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -1000,-1000 1000,1000 1000,-1000 -1000,1000",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -1000,-1000 -1000,1000 1000,1000 1000,-1000",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -1000,-1000 1000,-1000 1000,1000,5,5 -1000,1000",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -1000,-1000 1000,-1000 1000,-1000 -1000,1000",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -1000,-1000 1000,-1000 1001,1000 -1000,1000", "shape 1041 1 2 3 yaw 0 size 14 7 14",
                         "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan round , rise 0,1000", "shape 1041 1 2 3 yaw 0 size 14 7 14 look stone 6f9a86 plan -"})
    check(!Level::one(no, d, why), std::string("this is no shape: ") + no);
  Edit l = shapeAt(RS_BOX, {0, 0, 0});  // an L, which cannot be drawn together to a point
  l.shape.corners = 6;
  const int16_t c[6][2] = {{-1000, -1000}, {1000, -1000}, {1000, 0}, {0, 0}, {0, 1000}, {-1000, 1000}};
  for (int i = 0; i < 6; i++) l.shape.corner[i] = {c[i][0], c[i][1], 0};
  check(!Level::check(l) && l.solids == 2, fmt("an L is two pieces (%d)", l.solids));
  l.shape.rises = 1, l.shape.rise[0] = {500, 1000, 0};
  const char *no = Level::check(l);
  check(no && !strcmp(no, "it cannot get narrower in this form"), "and it cannot get narrower");
  // Rubbish.
  for (int i = 0; i < 40000; i++) {
    std::string s = Level::line(all[(size_t)r.i((int)all.size())]);
    for (int k = 1 + r.i(4); k > 0; k--) {
      const size_t at = (size_t)r.i((int)s.size());
      if (const int what = r.i(3); what == 0)
        s[at] = (char)(32 + r.i(95));
      else if (what == 1)
        s.erase(at, 1 + (size_t)r.i(6));
      else
        s.insert(at, 1, " ,-0123456789"[r.i(13)]);
      if (s.empty()) s = " ";
    }
    if (Level::one(s, d, why)) {
      Edit q;
      check(Level::one(Level::line(d), q, why) && q == d, "what is taken is as good as any other");
    }
  }
  // Written again by a version that does not know shapes: their lines come last.
  Level a, b;
  const std::string box = "put 1050 block 40.000 2.000 3.000 yaw 0.000 size 4.000 0.500 1.000";
  check(Level::parse(levelWith(box + "\n" + dome), a, why) && a.list.size() == 2 && a.list[0].id == 1041 && a.list[1].id == 1050, "a level that an older version has written: " + why);
  check(Level::parse(levelWith(dome + "\n" + box), b, why) && b.list == a.list && a.text() == b.text(), "is the same level");
  check(!Level::parse(levelWith(dome + "\n" + box + "\n" + dome), b, why) && why.find("twice") != std::string::npos, "but no number is there twice: " + why);
  // Limits.
  std::string full;
  int fit = 0;
  Level most;
  most.id = 1, most.name = "FULL";
  for (int i = 0; i < 60; i++) {
    Edit e = shapeAt(RS_DOME, {10.f + i % 8, 0, 10.f + i / 8});
    e.size = {14, 7, 14};
    if (Level::check(e)) break;
    if (most.room(e)) break;
    e.id = most.next++, most.set(e), fit++;
  }
  check(fit * most.list[0].solids <= Level::SOLIDS && (fit + 1) * most.list[0].solids > Level::SOLIDS, fmt("a tile takes %d domes of %d pieces", fit, most.list[0].solids));
  check(Level::parse(most.text(), b, why), "and what fits can be read: " + why);
  Edit more = most.list[0];
  more.id = most.next++, more.p.x += .5f, most.set(more);
  check(!Level::parse(most.text(), b, why), "and one more cannot: " + why);
}
// Is the picture where the solids are?
static void testShapeFacets(int seed) {
  Rng r((uint32_t)seed + 99);
  double worst = 0, off = 0;
  int points = 0, rays = 0, holes = 0, shapes = 0, inward = 0;
  while (points < 10000) {
    Edit e = anyShape(r, {r.r(-800, 800), 5, r.r(-800, 800)}, 9);
    if (Level::check(e)) continue;
    shapes++;
    Kit k;
    k.apart = true;
    k.shape(e);
    check((int)k.sol.size() == e.solids, "it has as many pieces as it counts");
    const Edit::Box b = e.box();
    const vec3 f = yawDir(e.yaw), rt{-f.z, 0, f.x};
    const Drawn see{k.mesh};
    auto solid = [&](vec3 o, vec3 d, float best) {
      for (const Solid &s : k.sol) best = s.hit(o, d, best);
      return best;
    };
    for (size_t i = 0; i + 2 < k.mesh.i.size(); i += 3) {  // the light comes from outside
      const Vtx &p = k.mesh.v[k.mesh.i[i]], &q = k.mesh.v[k.mesh.i[i + 1]], &w = k.mesh.v[k.mesh.i[i + 2]];
      const vec3 n = cross(q.p - p.p, w.p - p.p);
      if (len(n) > 1e-3f && dot(n, p.n) < 0 && ++inward < 4)
        printf("  %s: a triangle of %.5f m2 faces (%.2f %.2f %.2f), the light (%.2f %.2f %.2f)\n", Level::line(e).c_str(), len(n) * .5f, norm(n).x, norm(n).y, norm(n).z, p.n.x, p.n.y, p.n.z);
    }
    for (int i = 0; i < 50; i++) {
      const vec3 at = b.p + f * (b.hx * r.r(-1.02f, 1.02f)) + rt * (b.hz * r.r(-1.02f, 1.02f)), o{at.x, b.y1 + 1, at.z};
      float top = -1e9f, u, v;
      for (const Solid &s : k.sol)
        if (s.local(at.x, at.z, u, v)) top = std::max(top, s.top(u, v, nullptr));
      const float drawn = o.y - see.ray(o, {0, -1, 0}, 1e9f);
      bool rim = false;  // right at the edge both answers are right
      for (int q = 0; q < 8 && !rim; q++) {
        const vec3 a = o + vec3{cosf(q * TAU / 8), 0, sinf(q * TAU / 8)} * .004f;
        rim = fabsf(o.y - see.ray(a, {0, -1, 0}, 1e9f) - drawn) > .06f;
      }
      if (rim) continue;
      points++;
      if (top < -1e6f && fabsf(drawn - e.p.y) < .01f) continue;  // so flat there that it is the ground
      if ((drawn < -1e6f) != (top < -1e6f)) {
        if (++holes < 4) printf("  %s at %.3f %.3f: drawn %.2f, solid %.2f\n", Level::line(e).c_str(), at.x, at.z, drawn, top);
      } else if (drawn > -1e6f) {
        if (fabs(drawn - top) > .01 && worst <= .01) printf("  %s at %.3f %.3f: drawn %.3f, solid %.3f\n", Level::line(e).c_str(), at.x, at.z, drawn, top);
        worst = std::max(worst, (double)fabsf(drawn - top));
      }
    }
    for (int i = 0; i < 20; i++) {  // and from the side; under a rim that leans the solids may be lower than the picture
      const vec3 o = b.p + vec3{cosf(i * .3f) * 40, r.r(0, 30), sinf(i * .3f) * 40}, to = b.p + vec3{0, r.r(.1f, .9f) * e.size.y, 0}, d = norm(to - o);
      const float s = solid(o, d, 1e9f), t = see.ray(o, d, 1e9f);
      if (t > 1e8f) continue;
      rays++;
      if (s > 1e8f || s > t + .05f) {
        if (++holes < 4) printf("  %s: a ray is seen at %.2f and stopped at %.2f\n", Level::line(e).c_str(), t, s);
      }
      if (e.shape.rises == 0) off = std::max(off, (double)fabsf(s - t));
    }
  }
  printf("%d shapes: %d points, the picture and the solids are %.4f m apart; %d rays, %.4f m\n", shapes, points, worst, rays, off);
  check(worst < .01, "one stands on what one sees");
  check(!holes, fmt("%d points and rays fell through", holes));
  check(!inward, fmt("%d triangles face the wrong way", inward));
}
static void testShapes(int seed) {
  testShapeModel(seed);
  testShapeFacets(seed);
}
