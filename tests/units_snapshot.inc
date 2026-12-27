// ---- snapshot --------------------------------------------------------------------
static void testSnapshot(int seed) {
  Rng r((uint32_t)seed);
  static Snap a, b, o;
  a.t = 1, b.t = 2, a.pos = {0, 0, 0}, b.pos = {1, 0, 0}, a.heading = 3, b.heading = -3, a.mode = PM_FOOT, b.mode = PM_CAR;
  a.npc[0].id = b.npc[0].id = 5, b.npc[0].p = {1, 0, 0};
  a.npc[1].id = 5, b.npc[1].id = 6, b.npc[1].p = {1, 0, 0};  // somebody else has taken the slot
  a.npc[2].id = b.npc[2].id = 7, b.npc[2].p = {50, 0, 0};  // put somewhere else
  a.veh_[0].kind = b.veh_[0].kind = VK_CAB, b.veh_[0].p = {2, 0, 0};
  a.veh_[1].kind = b.veh_[1].kind = VK_CAB, b.veh_[1].p = {2, 0, 0}, b.veh_[1].gen = 1;
  mixSnap(o, a, b, .25f);
  check(near(o.t, 1.25f) && near(o.pos, {.25f, 0, 0}) && o.mode == PM_FOOT, "a quarter of the way it is a quarter on");
  check(near(fabsf(wrapPi(o.heading)), 3 + .25f * (TAU - 6), 1e-3f), "headings go the short way round");
  check(near(o.npc[0].p, {.25f, 0, 0}) && near(o.npc[1].p, b.npc[1].p) && near(o.npc[2].p, b.npc[2].p),
        "only who is the same person, and near, moves smoothly");
  check(near(o.veh_[0].p, {.5f, 0, 0}) && near(o.veh_[1].p, a.veh_[1].p), "and only the same vehicle");
  mixSnap(o, a, b, 1);
  check(near(o.pos, b.pos) && o.mode == PM_CAR && near(o.veh_[1].p, b.veh_[1].p), "at the end it is all there");

  // The tape: a minute of it, twice as much as it holds. Whoever is near is kept tick by tick, whoever is far every fourth.
  auto tape = std::make_unique<Recorder>();
  gDents.init();
  auto s = std::make_unique<Snap>();
  auto when = [&](long i) {
    s->t = i / 120.f, s->pos = {i * .01f, 0, 0}, s->mode = PM_FOOT;
    for (int k = 0; k < 6; k++) s->npc[k].id = (int16_t)k, s->npc[k].p = s->pos + vec3{k * 1.f, 0, sinf(i * .1f + k)};
    for (int k = 0; k < 4; k++) s->veh_[k].kind = VK_CAB, s->veh_[k].p = s->pos + vec3{k * 60.f, 0, 3 * sinf(i * .05f)};
  };
  long low = 0;
  for (long i = 0; i < 2 * Recorder::CAP; i++) {
    when(i);
    tape->push(*s);
    gPast.keep(*s);
    check(tape->oldest() >= low && tape->oldest() <= i, "the oldest moment only ever moves on");
    low = tape->oldest();
  }
  check(tape->count == 2 * Recorder::CAP && low >= Recorder::CAP && tape->count - low > Recorder::CAP / 2,
        fmt("it holds the last half minute: %ld ticks", tape->count - low));
  for (int n = 0; n < 300; n++) {
    // Not from the very oldest: what is far away may have been stored up to three ticks before that, and is then some centimetres off.
    const long first = low + Recorder::FAR, i = first + r.i((int)(tape->count - 2 - first));
    when(i);
    check(near(tape->head(i).pos, s->pos), "the player is where he was");
    for (int k = 0; k < 6; k++) check(near(tape->npc(i, k).p, s->npc[k].p), "and so are those beside him");
    check(near(tape->veh(i, 0).p, s->veh_[0].p), "with their cars");
    const vec3 p = s->npc[2].p, far_ = s->veh_[3].p;
    when(i + 1);
    tape->sample(i + .5, o);
    check(near(o.npc[2].p, lerp(p, s->npc[2].p, .5f), 1e-3f), "between two ticks he is between them");
    check(near(o.veh_[3].p, lerp(far_, s->veh_[3].p, .5f), .02f), "what is far away moves as evenly");
  }
  tape->forget();
  check(tape->oldest() == tape->count - 1, "after that nobody can go back");
}
