// ---- tricks on two wheels ----------------------------------------------------
// The bikes score through the skateboard's combo, so the same popups, banners, multipliers and Z replays work for both. The replay finds its way by TrickRec,
// counted in recorded ticks.
static void stuntTick() { sk8.tick = gPast.count + 1; }
static void bikeNote(const char *s) { sk8.popup(s, {1, .7f, .3f, 1}, 20, 1); }
static void bikeCue(int ev) {
  stuntTick();
  if (!sk8.cb.on && (ev == 0 || ev == 2) && !(sk8.rec.valid && sk8.rec.ev.size() && sk8.rec.ev.back().type == 0 && sk8.tick - sk8.rec.t0 < 400)) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(gPast.oldest, sk8.tick - (ev == 2 ? 30 : 12));
  }
  sk8.event(ev);
}
static void bikeTrick(const std::string &name, float pts, bool fresh) {
  stuntTick();
  if (!sk8.rec.valid) bikeCue(2);
  sk8.trick(name, pts, fresh || !sk8.cb.mult);
}
static bool bikeAgain(int rail) {
  bool a = sk8.cb.on && sk8.cb.rail == rail;
  sk8.cb.rail = rail;
  return a;
}  // the same edge twice in one combo
static void bikeDown() {
  if (!sk8.cb.on) return;
  stuntTick();
  sk8.event(3);
  sk8.saveRec(false);
}  // back on the ground after a small drop: nothing gained, but the tape knows
static void bikeHold(float ptsPerSec, float dt) {
  if (sk8.cb.on) {
    sk8.tired += dt;
    sk8.cb.base += ptsPerSec * sk8.stale() * dt;
    sk8.cb.timer = COMBO_T;
  }
}
static void bikeLand(bool clean) {
  stuntTick();
  sk8.event(3);
  if (!sk8.cb.on) {
    sk8.rec.valid = false;
    return;
  }
  sk8.cb.timer = COMBO_T;
  if (clean) {
    sk8.cb.base *= 1.1f;
    sk8.popup("Clean!", {.55f, 1, .62f, 1}, 20, 1);
  } else {
    sk8.cb.base *= .75f;
    bikeNote("Sketchy");
  }
  sk8.saveRec(false);
}
static void bikeBail(const char *why) {
  stuntTick();
  if (!sk8.rec.valid || !sk8.cb.on) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(gPast.oldest, sk8.tick - 70);
  }
  sk8.event(4);
  sk8.saveRec(true, why);
  if (sk8.cb.on && sk8.cb.base >= 50) sk8.popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  sk8.cb = Combo();
  sk8.rec.valid = false;
  sk8.banner = why;
  sk8.bannerT = 0;
  sk8.bannerKind = 3;
  sk8.shake = .5f;
}
// Once per tick, before anything moves. Keeps the combo clock and the messages running while the player is off the board, and the replay's clock true in every
// mode.
static void stuntWatch(float dt);
static void stuntStep(float dt) {
  static bool held = false;
  stuntWatch(dt);
  sk8.tick = gPast.count;
  if (gSeat->hero.mode == PM_BOARD) return;
  sk8.bannerT += dt;
  sk8.lastBankT += dt;
  sk8.shake = damp(sk8.shake, 0, 5, dt);
  for (auto &p : sk8.pops) p.t += dt;
  while (!sk8.pops.empty() && sk8.pops[0].t > sk8.pops[0].life) sk8.pops.erase(sk8.pops.begin());
  sk8.manual = false;
  sk8.st = SK_GROUND;
  sk8.pos = gSeat->hero.p;
  const Bike *b = gSeat->hero.mode == PM_BIKE && gSeat->hero.veh >= 0 &&
      gBikes[gSeat->hero.veh].gen == cars.v[gSeat->hero.veh].gen ? &gBikes[gSeat->hero.veh] : nullptr;
  bool busy = false;
  if (b) {
    if (b->mode == BM_GRIND) {
      sk8.st = SK_GRIND;
      sk8.bal = b->bal;
      busy = true;
    }
    if (b->man) {
      sk8.manual = true;
      sk8.mBal = b->man > 0 && cars.v[gSeat->hero.veh].s().cls == VC_MOTO ? b->mBal : -b->mBal;
      busy = true;
    }
    if (b->mode == BM_AIR || b->mode == BM_WALL || b->burn > .5f || b->slideD > 6) busy = true;
  }
  if (held && !busy && sk8.cb.on) {
    stuntTick();
    sk8.event(3);
    sk8.cb.timer = COMBO_T;
    sk8.saveRec(false);
  }
  held = b && (b->man || b->burn > .5f || b->slideD > 6);
  if (sk8.cb.on && !busy && (sk8.cb.timer -= dt) <= 0) {
    long v = (long)sk8.cb.base * std::max(1, sk8.cb.mult);
    int m = sk8.cb.mult;
    sk8.bank();
    sk8.rec.valid = false;
    if (gSeat->hero.mode == PM_CAR && v >= 200) {
      gSeat->hero.earn(v / 10);
      if (m > 1) gSeat->dash.say(fmt("STYLE x%d", m), "+$" + commas(v / 10), 0x7ae0ff, 2.6f);
      snd.play(SX_CASH, .4f);
    }
    gEvents.push(EV_TRICK, gSeat->hero.p, (float)v, gSeat->hero.veh, 0);
  }
}

