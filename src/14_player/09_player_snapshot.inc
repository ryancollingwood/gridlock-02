  void write(Snap &s) const {
    s.mode = gSeat->hero.mode;
    s.veh = gSeat->hero.veh;
    s.shake = shake;
    if (gSeat->hero.mode == PM_BOARD) {
      s.flags |= SNF_BOARD;
      return;
    }
    s.sk = sk;
    s.pos = gSeat->hero.mode == PM_FOOT ? base() : gSeat->hero.p;
    s.vel = gSeat->hero.v;
    s.up = {0, 1, 0};
    s.heading = gSeat->hero.yaw;
    s.flags = gSeat->hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
    if (gSeat->hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
    s.item = gSeat->hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? gSeat->hero.weapon | (flashT > 0 ? 16 : 0) : 0;
    s.aim = gSeat->hero.mode == PM_FOOT && gunOut() ? aimDir * aimW : vec3{0, 0, 0};
    s.boardP = gSeat->hero.p;
    if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
    if (gSeat->hero.mode == PM_CAR && gSeat->hero.veh >= 0) s.sk = seated(cars.v[gSeat->hero.veh], look);
    if (gSeat->hero.mode == PM_BIKE) {
      const Vehicle &c = cars.v[gSeat->hero.veh];
      s.sk = riderSkel(bikeSnap(c), look, 0);
      s.flags |= bikeFlags(c);
    }
  }
};
static Seated<Player> gPlayers(&Seat::player);
