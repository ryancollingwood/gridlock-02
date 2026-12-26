// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
static void lanternLights(vec3 eye) {
  if (!gEnv.lamps()) return;
  std::vector<std::pair<float, vec3>> v;
  for (auto &e : W.emit)
    if (e.kind == 5) {
      float d = len(e.p - eye);
      if (d < 75) v.push_back({d, e.p});
    }
  size_t n = std::min<size_t>(v.size(), 12);
  std::partial_sort(v.begin(), v.begin() + n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) R.light(v[i].second, vec3{1.f, .80f, .52f} * (2.2f * smooth(75, 55, v[i].first)), 13);
}
// Lights that a level has put somewhere. They burn by day, too, where a roof keeps the sun off; their hours say when.
static void levelLights(vec3 eye) {
  static const float FAR_ = 140;
  std::vector<std::pair<float, const Emitter *>> v;
  for (size_t i = W.cityEmits; i < W.emit.size(); i++)
    if (const Emitter &e = W.emit[i]; e.kind == EM_LIGHT && e.now())
      if (const float d = len(e.p - eye); d < FAR_ + e.radius) v.push_back({d - e.radius, &e});
  const size_t n = std::min<size_t>(v.size(), 24);
  std::partial_sort(v.begin(), v.begin() + (long)n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) {
    const Emitter &e = *v[i].second;
    R.light(e.p, HUES[e.hue].c * (2.6f * e.strength * smooth(FAR_, FAR_ * .75f, v[i].first)), e.radius);
  }
}
