// ---- the dip to black, for several players at once ----
// Each has one of his own: two at the same time are both carried out, each in the turn of whoever it is done to, and only his screen goes dark.
struct DipTest {
  int stage = 0;
  float t = 0;
  int done[SEATS] = {}, wrong = 0, second = 0;
  void next() { stage++, t = 0; }
  void ask(int k) {
    const Turn turn(gSeats[k]);
    places.dip([this, k] {
      done[k]++;
      wrong += gSeat->no() != k;
    });
  }
  static float dark(int k) {
    const Turn turn(gSeats[k]);
    return places.dark();
  }
  static bool busy(int k) {
    const Turn turn(gSeats[k]);
    return places.busy();
  }
  void step(float dt) {
    if (game.mode != Game::PLAY) return;
    t += dt;
    for (Seat &s : seats())
      if (!s.hero.dead) s.hero.hp = 1;
    switch (stage) {
      case 0:  // two in the same tick, and a third a moment later
        ask(1);
        ask(2);
        {
          const Turn turn(gSeats[1]);
          places.dip([this] { second++; });
        }
        next();
        break;
      case 1:
        if (t - dt < .2f && t >= .2f) ask(4);
        if (t < .4f) break;
        check(dark(1) > .5f && dark(2) > .5f, "it gets dark for both");
        check(dark(3) == 0 && !busy(3) && dark(0) == 0, "and for nobody else");
        check(busy(1) && busy(2) && busy(4), "none of the three can drive");
        check(!done[1] && !done[2], "nothing happens before it is dark");
        {
          const Turn turn(gSeats[2]);
          SelfS a, b;  // what a guest is told about it
          a.take(host.scratch);
          const std::vector<uint8_t> w = packed(a);
          Reader r(w.data(), w.size());
          pass(r, b);
          check(!r.bad && fabsf(b.dip - places.my().dipT) < .02f, "a guest is told how dark it is around him");
        }
        next();
        break;
      case 2:
        if (t < 1.5f) break;
        check(done[1] == 1 && done[2] == 1 && done[4] == 1, "what was to be done in the dark is done for each of them, once");
        check(!wrong, "and in his own turn");
        check(!second, "whoever is in the dark already does not get another one");
        check(dark(1) == 0 && dark(2) == 0 && dark(4) == 0 && !busy(1), "then there is light again");
        next();
        break;
      case 3: {  // the one a job is waiting for leaves the city
        missions.job.start(melbourne() ? 0 : 1, 0b011000);
        const Turn turn(gSeats[3]);
        places.dip([this] { done[3] += gSeat->no() == 4; });
        next();
        break;
      }
      case 4:
        if (t < .2f) break;
        standUp(gSeats[3]);
        check(missions.job.cur >= 0 && missions.job.crew == 0b010000, "the job goes on without him");
        next();
        break;
      case 5:
        if (t < 1.5f) break;
        check(done[3] == 1, "somebody else in the job takes over what was to be done in the dark");
        next();
        break;
      case 6: {  // the last one in it leaves, and what was to be done puts him into another car
        const Turn turn(gSeats[4]);
        places.dip([this] {
          done[5]++;
          if (Vehicle *c = JobTools::mine()) c->driver = DR_NONE;
          const int i = cars.spawn(VK_SEDAN, gSeat->hero.p + vec3{0, 40, 0}, 0);
          check(i >= 0, "there is a car for him");
          if (i >= 0) gSeat->player->enter(i);
        });
        standUp(gSeats[4]);
        check(done[5] == 1, "without anybody else it is done at once");
        for (const Vehicle &c : cars.v) check(!c.on || c.driver != DR_PLAYER + 4, "nobody who has left sits in a car");
        next();
        break;
      }
      case 7: {  // the one a job is waiting for is killed
        if (missions.job.cur >= 0) break;
        missions.job.start(melbourne() ? 0 : 1, 0b000110);
        const Turn turn(gSeats[1]);
        missions.job.dip([this] { done[6] += gSeat->no() == 2 ? 1 : 100; });
        next();
        break;
      }
      case 8:
        if (t < .2f) break;
        gSeats[1].hero.hurt(9);
        next();
        break;
      case 9: {
        if (t < 1.5f) break;
        check(done[6] == 1, "it is done to somebody who still stands, and not to him");
        check(missions.job.cur >= 0 && missions.job.crew == 0b000100, "who has the job to himself now");
        const Turn turn(gSeats[2]);
        missions.job.dip([this] { done[7]++; });
        next();
        break;
      }
      case 10:
        if (t < .2f) break;
        gSeats[2].hero.hurt(9);
        next();
        break;
      case 11:
        if (t < 1.5f) break;
        check(missions.job.cur < 0 && !done[7], "with the last one down the job is over, and nothing more is done to him");
        next();
        break;
      default: break;
    }
  }
};
