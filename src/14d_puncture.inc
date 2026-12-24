void FlatTyres::puncture(int car, int w, Rng &r) {
  Vehicle &c = cars.v[car];
  if (holesGen[car] != c.gen) {
    holesGen[car] = c.gen;
    holes[car] = 0;
  }
  if (holes[car] >> w & 1) return;
  holes[car] |= 1 << w;
  c.health = std::min(c.health, .97f);
  vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
  noiseAt(SX_BLOWOUT, p, .8f, r.r(.92f, 1.08f));
  fx.burst(p, {0, 1, 0}, 8, 2, {.3f, .3f, .3f}, .5f, .09f, Fx::VAPOUR, .2f, .7f);
  if (car == gSeat->hero.veh) {
    gSeat->player->shake = std::max(gSeat->player->shake, .2f);
    gSeat->dash.hint("You have a flat tire");
  }
}
