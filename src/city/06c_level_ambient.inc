// ---- effects of a level in the city --------------------------------------------
// Where the effect of an edit comes out. Not for those that are none: their kind is -1.
static Emitter emitterOf(const Edit &e) {
  const AmbientDef &d = AMBIENTS[e.what];
  Emitter o{d.emits, e.p + vec3{0, d.above, 0} + yawDir(e.yaw) * d.ahead};
  o.id = e.id ? e.id : -1;  // what is in somebody's hand has no number yet
  o.from = e.from, o.to = e.to, o.hue = e.hue;
  o.yaw = e.yaw, o.strength = d.hi ? e.amount * .01f : 1, o.radius = e.radius;
  return o;
}
// An effect that the city has, as an edit of the level would put it there. False for those that belong to something else, like the smoke of a food cart.
static bool cityEffect(const Emitter &q, Edit &e) {
  e = Edit();
  e.kind = ED_AMBIENT;
  if (q.id || (q.kind != 0 && q.kind != 1 && q.kind != 2 && q.kind != 4)) return false;
  e.what = q.kind == 0 ? AM_HYDRANT : q.kind == 2 ? AM_STEAM : AM_FOUNTAIN;
  const AmbientDef &d = AMBIENTS[e.what];
  if (q.kind == 0) e.yaw = PI / 2;  // those of the city all spray the same way
  e.p = Level::neat(q.p - vec3{0, d.above, 0} - yawDir(e.yaw) * d.ahead);
  e.amount = d.amount, e.radius = d.radius;
  return true;
}
// Whether an ED_HIDE_AMBIENT means this one. within: how many metres from it.
static bool hidesEffect(const Edit &e, const Emitter &q, float within) {
  if (q.id) return false;
  const bool same = e.what == AM_HYDRANT ? q.kind == 0 : e.what == AM_STEAM ? q.kind == 2 : q.kind == 1 || q.kind == 4;
  return same && len(q.p - e.p) < within;
}
