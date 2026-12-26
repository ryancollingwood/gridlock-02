// ---- the tram lines of Melbourne ---------------------------------------------
// Where the tracks lie, traced from the roads. A line has two runs, one for each way. A tram has a cab at both ends: at the end of a run it stands still for a
// while, changes direction and crosses over to the other track, so a run begins on the track on which the other one ends.
struct TramRun {
  static constexpr float OFF = 1.63f, STEP = 2, STAND = 16, CROSS = 20;  // from the middle of the road to the middle of a track; metres between points of p;
                                                                       // where a run starts to cross over, and over how many metres
  struct Stop {
    float s;
    bool end;
  };  // where the front of the tram comes to rest; end: of the line
  struct Node {
    int id, phase;
    float line, out;
  };  // a junction: the front stops at line, and its tail is clear of it when the front is at out
  std::vector<vec3> p;
  float len = 0;
  std::vector<Stop> stop;
  std::vector<Node> node;
  vec3 at(float s) const {
    const float q = clampf(s / STEP, 0, (float)p.size() - 1.001f);
    const int i = (int)q;
    return lerp(p[i], p[i + 1], q - i);
  }
};
struct TramLine {
  TramRun run[2];
  std::vector<vec3> mid;  // the middle of the road, every STEP metres
};
static const float TRAM_L = 7, TRAM_W = 1.3f;  // half the length and width of a tram
static std::vector<TramLine> gTramLines;
static const std::vector<TramLine> &tramLines() { return gTramLines; }
static void layTramLines() {  // after gMap
  gTramLines = [] {
    std::vector<TramLine> o;
    const CellMap &map = cellMap();
    const auto &road = map.road;
    for (const TramWay &names : cityDef().tram) {
      TramLine t;
      std::vector<vec3> way;
      std::vector<std::pair<int, float>> nodes;  // with their distance from the start
      float L = 0;
      for (const char *name : names.road)
        for (auto &r : road) {
          if (!r.tram || strcmp(r.name, name)) continue;
          if (nodes.empty())
            nodes.push_back({CellMap::find(map.node, r.a), 0});
          else if (nodes.back().first != CellMap::find(map.node, r.a))
            continue;
          for (vec3 q : r.p) {
            if (!way.empty()) L += len(q - way.back());
            way.push_back(q);
          }
          nodes.push_back({CellMap::find(map.node, r.b), L});
        }
      if (way.size() < 2) continue;
      auto rim = [&](int n, vec3 d) { return fabsf(d.x) > fabsf(d.z) ? gMap.node[n].rx : gMap.node[n].rz; };
      const float from = rim(nodes[0].first, way[1] - way[0]) + 7, to = L - rim(nodes.back().first, way.back() - way[way.size() - 2]) - 7;
      const int n = (int)((to - from) / TramRun::STEP);
      if (n < 60) continue;  // it needs room to cross over at both ends
      size_t k = 1;
      float d0 = 0;
      for (int i = 0; i <= n; i++) {
        const float s = from + i * TramRun::STEP;
        float e = len(way[k] - way[k - 1]);
        while (k + 1 < way.size() && d0 + e < s) d0 += e, k++, e = len(way[k] - way[k - 1]);
        t.mid.push_back(lerp(way[k - 1], way[k], e > 0 ? sat((s - d0) / e) : 0));
      }
      const float all_ = n * TramRun::STEP;
      for (int w = 0; w < 2; w++) {
        TramRun &r = t.run[w];
        r.len = all_;
        for (int i = 0; i <= n; i++) {
          const int a = w ? n - i : i, b = std::max(0, a - 1), c = std::min(n, a + 1);
          vec3 d = norm(flat(t.mid[c] - t.mid[b])) * (w ? -1.f : 1.f);
          const float side = lerp(1.f, -1.f, smooth(TramRun::STAND, TramRun::STAND + TramRun::CROSS, i * TramRun::STEP));  // they keep left, once they are over
          vec3 q = t.mid[a] + vec3{-d.z, 0, d.x} * (TramRun::OFF * side);
          q.y = cellMap().level(q.x, q.z, t.mid[a].y);
          if (fabsf(q.y - t.mid[a].y) > .3f) q.y = t.mid[a].y;  // the bank next to the end of a bridge
          r.p.push_back(q);
        }
        for (size_t i = 1; i + 1 < nodes.size(); i++) {
          const size_t j = w ? nodes.size() - 1 - i : i;
          const Junction &jn = gMap.node[nodes[j].first];
          const float s = w ? all_ - (nodes[j].second - from) : nodes[j].second - from;
          const vec3 d = r.at(s + 2) - r.at(s - 2);
          const float R = rim(nodes[j].first, d);
          if (jn.signal) r.node.push_back({nodes[j].first, fabsf(d.z) >= fabsf(d.x) ? 0 : 1, s - R - 4.2f, s + R + 1 + 2 * TRAM_L});
        }
      }
      o.push_back(t);
    }
    // They stop where they meet another line, half way when it is far to the next stop, and at the end.
    for (auto &t : o)
      for (auto &r : t.run) {
        for (auto &j : r.node) {
          bool other = false;
          for (auto &u : o)
            if (&u != &t)
              for (vec3 q : u.mid) other |= len(flat(q - gMap.node[j.id].p)) < 4;
          if (other && j.line > 45) r.stop.push_back({j.line - .6f, false});
        }
        r.stop.push_back({r.len - 1, true});
        float last = 0;
        for (size_t i = 0; i < r.stop.size(); i++) {
          const float s = r.stop[i].s;
          if (s - last > 300) {
            float m = (s + last) * .5f;
            for (auto &j : r.node)
              if (m > j.line && m < j.out + 12) m = j.line - .6f;
            r.stop.insert(r.stop.begin() + i, {m, false});
            i++;
          }
          last = s;
        }
      }
    return o;
  }();
}
