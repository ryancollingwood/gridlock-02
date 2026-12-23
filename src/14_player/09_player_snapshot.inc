  void write(Snap &s) const {
    s.mode = hero.mode;
    s.veh = hero.veh;
    s.shake = shake;
    if (hero.mode == PM_BOARD) {
      s.flags |= SNF_BOARD;
      return;
    }
    s.sk = sk;
    s.pos = hero.mode == PM_FOOT ? base() : hero.p;
    s.vel = hero.v;
    s.up = {0, 1, 0};
    s.heading = hero.yaw;
    s.flags = hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
    s.item = hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? hero.weapon | (flashT > 0 ? 16 : 0) : 0;
    s.aim = hero.mode == PM_FOOT && gunOut() ? aimDir * aimW : vec3{0, 0, 0};
    s.boardP = hero.p;
    if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
    if (hero.mode == PM_CAR && hero.veh >= 0) s.sk = seated(cars.v[hero.veh], look);
    if (hero.mode == PM_BIKE) {
      const Vehicle &c = cars.v[hero.veh];
      s.sk = riderSkel(bikeSnap(c), look, 0);
      s.flags |= bikeFlags(c);
    }
  }
};
static Player player;
