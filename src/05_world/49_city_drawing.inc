// Hands this frame's static geometry and props to the renderer.
static void drawCity(vec3 eye, vec3 fwd) {
  R.statics.clear();
  R.glassy.clear();
  R.stuck.clear();
  R.fades.clear();
  for (auto &t : W.tile) {
    const bool whole = t->state == Tile::LIVE && !t->bare;
    if (whole) {
      R.statics.push_back(&t->art->mesh);
      if (float k = (gTime - t->swap) / World::SWAP; k < 1 && t->art->far.n) {
        k = t->going ? 1 - sat(k) : sat(k);
        R.fades.push_back({&t->art->mesh, k, false});
        R.fades.push_back({&t->art->far, k, true});
      }
      if (t->art->glass.n) R.glassy.push_back(&t->art->glass);
      if (t->art->stuck.n) R.stuck.push_back(&t->art->stuck);
    } else if (t->art->far.n) {
      R.statics.push_back(&t->art->far);
      if (t->art->farStuck.n) R.stuck.push_back(&t->art->farStuck);
    }
    if (!whole) continue;
    if (gEnv.lamps())
      for (auto &l : t->art->lights)
        if (len(l.p - eye) < l.r + 160) R.light(l.p, l.c * (gEnv.night() * .5f), l.r, l.d, l.cone);
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = W.props[i];
      if (q.broken && gTime >= q.brokenAt) continue;
      vec3 d = q.p - eye;
      float L = len(d);
      if (L > 210 || (PROPS[q.kind].h < 1.6f && L > 110) || (dot(d, fwd) < -30)) continue;
      mat4 X = mAt(q.p, q.yaw);
      if (propArt.mesh[q.kind].n) R.inst(&propArt.mesh[q.kind], X);
      if (propArt.glass[q.kind].n) R.inst(&propArt.glass[q.kind], X);
      if (q.kind == PR_LAMP && gEnv.lamps()) R.lamp(xform(X, {2.32f, 7.7f, 0}));
    }
  }
  if (gEnv.lamps())
    for (auto &e : W.emit)
      if (e.kind == 6) R.lamp(e.p);
  R.statVer = W.version;
}
