// ---- tricks on two wheels ----------------------------------------------------
// The bikes score through the skateboard's combo, so the same popups, banners, multipliers and Z replays work for both. The replay finds its way by TrickRec,
// counted in recorded ticks.
static void stuntTick() { gSeat->sk8->tick = gPast.count + 1; }
static void bikeNote(const char *s) { gSeat->sk8->popup(s, {1, .7f, .3f, 1}, 20, 1); }
static void bikeCue(int ev) {
  stuntTick();
  if (!gSeat->sk8->cb.on && (ev == 0 || ev == 2) && !(gSeat->sk8->rec.valid && gSeat->sk8->rec.ev.size() && gSeat->sk8->rec.ev.back().type == 0 &&
      gSeat->sk8->tick - gSeat->sk8->rec.t0 < 400)) {
    gSeat->sk8->rec = TrickRec();
    gSeat->sk8->rec.valid = true;
    gSeat->sk8->rec.t0 = std::max(gPast.oldest, gSeat->sk8->tick - (ev == 2 ? 30 : 12));
  }
  gSeat->sk8->event(ev);
}
static void bikeTrick(const std::string &name, float pts, bool fresh) {
  stuntTick();
  if (!gSeat->sk8->rec.valid) bikeCue(2);
  gSeat->sk8->trick(name, pts, fresh || !gSeat->sk8->cb.mult);
}
static bool bikeAgain(int rail) {
  bool a = gSeat->sk8->cb.on && gSeat->sk8->cb.rail == rail;
  gSeat->sk8->cb.rail = rail;
  return a;
}  // the same edge twice in one combo
static void bikeDown() {
  if (!gSeat->sk8->cb.on) return;
  stuntTick();
  gSeat->sk8->event(3);
  gSeat->sk8->saveRec(false);
}  // back on the ground after a small drop: nothing gained, but the tape knows
static void bikeHold(float ptsPerSec, float dt) {
  if (gSeat->sk8->cb.on) {
    gSeat->sk8->tired += dt;
    gSeat->sk8->cb.base += ptsPerSec * gSeat->sk8->stale() * dt;
    gSeat->sk8->cb.timer = COMBO_T;
  }
}
static void bikeLand(bool clean) {
  stuntTick();
  gSeat->sk8->event(3);
  if (!gSeat->sk8->cb.on) {
    gSeat->sk8->rec.valid = false;
    return;
  }
  gSeat->sk8->cb.timer = COMBO_T;
  if (clean) {
    gSeat->sk8->cb.base *= 1.1f;
    gSeat->sk8->popup("Clean!", {.55f, 1, .62f, 1}, 20, 1);
  } else {
    gSeat->sk8->cb.base *= .75f;
    bikeNote("Sketchy");
  }
  gSeat->sk8->saveRec(false);
}
static void bikeBail(const char *why) {
  stuntTick();
  if (!gSeat->sk8->rec.valid || !gSeat->sk8->cb.on) {
    gSeat->sk8->rec = TrickRec();
    gSeat->sk8->rec.valid = true;
    gSeat->sk8->rec.t0 = std::max(gPast.oldest, gSeat->sk8->tick - 70);
  }
  gSeat->sk8->event(4);
  gSeat->sk8->saveRec(true, why);
  if (gSeat->sk8->cb.on && gSeat->sk8->cb.base >= 50) gSeat->sk8->popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  gSeat->sk8->cb = Combo();
  gSeat->sk8->rec.valid = false;
  gSeat->sk8->banner = why;
  gSeat->sk8->bannerT = 0;
  gSeat->sk8->bannerKind = 3;
  gSeat->sk8->shake = .5f;
}
// Once per tick, before anything moves. Keeps the combo clock and the messages running while the player is off the board, and the replay's clock true in every
// mode.
static void stuntWatch(float dt);
static void stuntStep(float dt) {
  stuntWatch(dt);
  gSeat->sk8->tick = gPast.count;
  if (gSeat->hero.mode == PM_BOARD) return;
  gSeat->sk8->bannerT += dt;
  gSeat->sk8->lastBankT += dt;
  gSeat->sk8->shake = damp(gSeat->sk8->shake, 0, 5, dt);
  for (auto &p : gSeat->sk8->pops) p.t += dt;
  while (!gSeat->sk8->pops.empty() && gSeat->sk8->pops[0].t > gSeat->sk8->pops[0].life) gSeat->sk8->pops.erase(gSeat->sk8->pops.begin());
  gSeat->sk8->manual = false;
  gSeat->sk8->st = SK_GROUND;
  gSeat->sk8->pos = gSeat->hero.p;
  const Bike *b = gSeat->hero.mode == PM_BIKE && gSeat->hero.veh >= 0 &&
      gBikes[gSeat->hero.veh].gen == cars.v[gSeat->hero.veh].gen ? &gBikes[gSeat->hero.veh] : nullptr;
  bool busy = false;
  if (b) {
    if (b->mode == BM_GRIND) {
      gSeat->sk8->st = SK_GRIND;
      gSeat->sk8->bal = b->bal;
      busy = true;
    }
    if (b->man) {
      gSeat->sk8->manual = true;
      gSeat->sk8->mBal = b->man > 0 && cars.v[gSeat->hero.veh].s().cls == VC_MOTO ? b->mBal : -b->mBal;
      busy = true;
    }
    if (b->mode == BM_AIR || b->mode == BM_WALL || b->burn > .5f || b->slideD > 6) busy = true;
  }
  if (gSeat->sk8->onBike && !busy && gSeat->sk8->cb.on) {
    stuntTick();
    gSeat->sk8->event(3);
    gSeat->sk8->cb.timer = COMBO_T;
    gSeat->sk8->saveRec(false);
  }
  gSeat->sk8->onBike = b && (b->man || b->burn > .5f || b->slideD > 6);
  if (gSeat->sk8->cb.on && !busy && (gSeat->sk8->cb.timer -= dt) <= 0) {
    long v = (long)gSeat->sk8->cb.base * std::max(1, gSeat->sk8->cb.mult);
    int m = gSeat->sk8->cb.mult;
    gSeat->sk8->bank();
    gSeat->sk8->rec.valid = false;
    if (gSeat->hero.mode == PM_CAR && v >= 200) {
      gSeat->hero.earn(v / 10);
      if (m > 1) gSeat->dash.say(fmt("STYLE x%d", m), "+$" + commas(v / 10), 0x7ae0ff, 2.6f);
      snd.play(SX_CASH, .4f);
    }
    gEvents.push(EV_TRICK, gSeat->hero.p, (float)v, gSeat->hero.veh, gSeat->driver());
  }
}

