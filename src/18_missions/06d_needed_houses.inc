// ---- buildings that have to stay as they are ----
// A level may change any building but those that something needs: places that lie inside one, and doors that a player is sent to. Asked with the outline
// that it has and the one that it would get. Only the lists of the city are looked at, not the level, so the answer is always the same.
static const char *neededHouse(const Poly &was, const Poly &now) {
  auto in = [&](vec3 p, float pad) { return Houses::within(was, {p.x, p.z}, pad) || Houses::within(now, {p.x, p.z}, pad); };
  auto door = [&](vec3 p) { return in(p, 4); };
  if (door(safeHouse().p)) return "somebody lives here: the player";
  for (const Booth &b : SPRAY)
    if (door(b.p)) return "the spray shop needs it";
  for (const Booth &b : STALL)
    if (in(b.p, 2)) return "the surplus stall needs it";
  const vec3 mid{was[0].x, 0, was[0].y};
  for (bool law : {false, true})
    if (door(Player::refuge(mid, law).p)) return law ? "it is a police station" : "it is a hospital";
  for (const Pick &q : PICKS)
    if (in(q.p, .6f)) return "something lies here that can be found";
  for (vec3 q : TAPES)
    if (in(q, .6f)) return "a tape lies here";
  for (const Plywood &q : RAMPS)
    if (in(q.p, 3)) return "a ramp stands here";
  for (const Jump &j : JUMPS)
    if (in(j.p, 1)) return "a jump starts here";
  if (melbourne()) return nullptr;  // the quests there stay on the footways
  if (in(WANTED.p, 2) || in(MOTORS.p, 2)) return "somebody has his business here";
  for (const Def &d : CITY_DEF)
    if (in(d.at, 1)) return "somebody waits here with a job";
  for (const JobPlaceDef &d : JOB_PLACES)
    for (int i = 0; i < d.n; i++)
      if (in(d.at[i], 1)) return "a job leads here";
  return nullptr;
}
[[maybe_unused]] static const bool neededSaid = (Houses::needed = neededHouse, true);
