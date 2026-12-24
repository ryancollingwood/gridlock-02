// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
static Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
static Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  return l;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerp(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
static Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  return l;
}
static Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  return l;
}
static Look skaterLook() {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.top = rgb(0x155663);
  l.top2 = rgb(0x7c786e);
  l.longS = true;
  l.pants = rgb(0x33456a);
  l.shoe = rgb(0x26262b);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  l.hat = rgb(0xb02a1c);
  l.hatT = 1;
  l.topT = 0;
  l.baggy = 1.55f;
  l.beard = 3;
  return l;
}
// The first player is the skater himself; the others have clothes and colours by which they are told apart.
static const unsigned MAN_COL[8] = {0x4ac8d8, 0xffb020, 0xff5a8a, 0x7af08a, 0xb48aff, 0xff7a3a, 0xf4f0e0, 0x5a9aff};
static Look playerLook(int seat) {
  Look l = skaterLook();
  if (!seat) return l;
  static const unsigned skin[] = {0xb67f5a, 0x8a5a3a, 0xe0b090, 0x6a4228, 0xd09a70, 0xc08a62, 0x9a6a48, 0xe8bc9c},
                        pants[] = {0x33456a, 0x2a2a2e, 0x6a6048, 0x24324a, 0x4a4a50, 0x5a3a2a, 0x2e4a3a, 0x3a3a5a},
                        hair[] = {0x2c1c12, 0x14100e, 0xc89a4a, 0x1a1210, 0x7a3a1a, 0x3a2a1a, 0x9a9a94, 0x4a2a1a};
  static const int hat[] = {1, 0, 2, 1, 0, 2, 3, 0}, top[] = {0, 1, 0, 6, 1, 2, 0, 1};
  seat &= 7;
  l.skin = rgb(skin[seat]);
  l.top = rgb(MAN_COL[seat]) * .72f;
  l.pants = rgb(pants[seat]);
  l.hair = rgb(hair[seat]);
  l.hat = rgb(MAN_COL[(seat + 3) & 7]) * .7f;
  l.hatT = hat[seat];
  l.topT = top[seat];
  l.hairT = seat % 3;
  l.beard = seat % 2 ? 0 : 3;
  return l;
}
