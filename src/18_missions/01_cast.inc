// ============================================================================
//  18. MISSIONS
//      Twelve jobs that lead into one another, and the machinery they share:
//      the cast, talking scenes, mission cars, computer rivals and races.
// ============================================================================

enum CastId { C_DEX, C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_BEA, C_DOT, C_FAY, C_FARE,
              C_GIO, C_PRIYA, C_ROSA, C_BAZ, C_SHAZ, C_JESS, C_KEV, C_NORM, C_ROLES };  // from C_GIO on: Melbourne
static const char *CAST_NAME[C_ROLES] = {"DEX", "MINA", "MURRAY", "LORRAINE", "MO", "VIC LAZLO", "CHIP", "PRESTON LOTT", "BEA", "DOT", "FAY", "FARE",
                                          "GIO", "PRIYA", "ROSA", "BAZ", "SHAZ", "JESS", "KEV", "NORM"};
static Look castLook(int who, uint32_t seed = 0) {
  Rng r(100 + who);
  if (who == C_FARE) {
    Rng q(seed);
    return randomLook(q);
  }
  Look l = citizenLook(r);
  l.bag = l.hold = l.hatT = l.beard = l.wear = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = l.glasses = l.fem = false;
  l.longS = true;
  l.belly = 0;
  l.scale = 1;
  l.shoeT = 1;
  l.sole = rgb(0x1c1a18);
  switch (who) {
    case C_MINA:
      l.fem = true;
      l.skin = rgb(0xb07a54);
      l.topT = 1;
      l.top = rgb(0xe8467c);
      l.pants = rgb(0x2a2c38);
      l.baggy = 1.3f;
      l.hatT = 1;
      l.hat = rgb(0xf5b52a);
      l.hairT = 1;
      l.hair = rgb(0x1a1210);
      l.shoeT = 0;
      l.shoe = rgb(0xf0ece0);
      l.sole = rgb(0xe8e0d0);
      l.scale = .95f;
      l.phones = true;
      break;
    case C_MURRAY:
      l.skin = rgb(0xd8a888);
      l.topT = 2;
      l.top = rgb(0x7a5a34);
      l.top2 = rgb(0xd8d0b8);
      l.open = true;
      l.pants = rgb(0x4a4238);
      l.hatT = 2;
      l.hat = rgb(0xf2b21a);
      l.hairT = 8;
      l.hair = rgb(0xb8b4ac);
      l.beard = 3;
      l.belly = .85f;
      l.shoe = rgb(0x2a1c14);
      l.glasses = true;
      break;
    case C_LORRAINE:
      l.fem = true;
      l.skin = rgb(0xe0b494);
      l.topT = 3;
      l.top = rgb(0x8a2a5a);
      l.pants = rgb(0x1c1a20);
      l.hairT = 5;
      l.hair = rgb(0xc8482a);
      l.shoe = rgb(0x18141a);
      l.wear = WR_SCARF;
      l.trim = rgb(0xe8c84a);
      l.glasses = true;
      l.scale = 1.02f;
      break;
    case C_MO:
      l.skin = rgb(0x6a4430);
      l.topT = 6;
      l.top = rgb(0x1a9a8a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x2a3a4a);
      l.hairT = 7;
      l.hair = rgb(0x120e0c);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d8d0);
      l.bag = 4;
      l.bagC = rgb(0xe86a1a);
      l.wear = WR_SHORTS | WR_POUCH;
      break;
    case C_VIC:
      l.skin = rgb(0xdcb090);
      l.topT = 3;
      l.top = rgb(0xc8b080);
      l.pants = rgb(0x2c2826);
      l.hatT = 4;
      l.hat = rgb(0x3a2c24);
      l.hairT = 4;
      l.hair = rgb(0xd0ccc4);
      l.beard = 2;
      l.wear = WR_SCARF | WR_CAMERA;
      l.trim = rgb(0xa82a2a);
      l.shoe = rgb(0x3a2418);
      l.glasses = true;
      break;
    case C_CHIP:
      l.skin = rgb(0xe8bc9c);
      l.topT = 2;
      l.top = rgb(0xf5c518);
      l.pants = rgb(0x26282c);
      l.hatT = 7;
      l.hat = rgb(0xf5c518);
      l.wear = WR_VEST | WR_BELT;
      l.shoeT = 2;
      l.shoe = rgb(0xe8b81a);
      l.beard = 1;
      l.bulk = 1.15f;
      break;
    case C_LOTT:
      l.skin = rgb(0xecc4a8);
      l.topT = 4;
      l.top = rgb(0xe8e2d0);
      l.pants = rgb(0xe8e2d0);
      l.hairT = 8;
      l.hair = rgb(0xe8dcc0);
      l.wear = WR_TIE;
      l.trim = rgb(0xf5c518);
      l.shoe = rgb(0xf4f0e4);
      l.belly = .5f;
      break;
    case C_BEA:
    case C_DOT:
    case C_FAY:
      l.fem = true;
      l.skin = rgb(who == C_DOT ? 0x8a5a3c : 0xe8c4a8);
      l.topT = who == C_FAY ? 2 : 3;
      l.top = rgb(who == C_BEA ? 0x5a7ab8 : who == C_DOT ? 0xb84a6a : 0x6a9a5a);
      l.pants = rgb(0x54504a);
      l.hairT = who == C_DOT ? 9 : 5;
      l.hair = rgb(who == C_FAY ? 0xc8b8e0 : 0xe4e0dc);
      l.glasses = true;
      l.scale = .92f;
      l.wear = WR_SCARF;
      l.trim = rgb(0xf0e0c0);
      l.bag = 2;
      l.bagC = rgb(0xd8b0c0);
      l.shoe = rgb(0x6a4a3a);
      break;
    case C_GIO:
      l.topT = 0;
      l.top = rgb(0x1c1c20);
      l.wear = WR_APRON;
      l.trim = rgb(0x6a4a30);
      l.hairT = 4;
      l.hair = rgb(0x1a1210);
      l.beard = 2;
      l.hold = 2;
      break;
    case C_PRIYA:
      l.fem = true;
      l.skin = rgb(0x9a6a48);
      l.topT = 2;
      l.top = rgb(0x1a4a8a);
      l.pants = rgb(0x20242c);
      l.wear = WR_VEST | WR_BADGE;
      l.hairT = 4;
      l.hair = rgb(0x120e0c);
      break;
    case C_ROSA:
      l.fem = true;
      l.skin = rgb(0xe0b898);
      l.topT = 3;
      l.top = rgb(0x4a2a3a);
      l.pants = rgb(0x2a2428);
      l.hairT = 9;
      l.hair = rgb(0xe4e0dc);
      l.wear = WR_SCARF;
      l.trim = rgb(0xd83a3a);
      l.bag = 2;
      l.bagC = rgb(0xe8c84a);
      l.scale = .88f;
      break;
    case C_BAZ:
      l.topT = 0;
      l.top = rgb(0x2a4a8a);
      l.longS = false;
      l.pants = rgb(0x6a6450);
      l.wear = WR_SHORTS;
      l.shoeT = 2;
      l.shoe = rgb(0x8a6a40);
      l.hatT = 3;
      l.hat = rgb(0x7a7a50);
      l.beard = 2;
      l.belly = .9f;
      break;
    case C_SHAZ:
      l.fem = true;
      l.topT = 6;
      l.top = rgb(0xd8201a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x18181c);
      l.hairT = 4;
      l.hair = rgb(0xe8d070);
      l.hatT = 2;
      l.hat = rgb(0x18181c);
      l.glasses = true;
      break;
    case C_JESS:
      l.fem = true;
      l.topT = 4;
      l.top = rgb(0x5a6a5a);
      l.pants = rgb(0x5a6a5a);
      l.hairT = 5;
      l.hair = rgb(0xa84a2a);
      l.glasses = true;
      l.bag = 3;
      l.bagC = rgb(0x3a2a20);
      break;
    case C_KEV:
      l.topT = 2;
      l.top = rgb(0x1c2a4a);
      l.pants = rgb(0x1c2030);
      l.wear = WR_BADGE | WR_BELT | WR_PATCH;
      l.hatT = 6;
      l.hat = rgb(0x1c2a4a);
      l.shoeT = 2;
      l.shoe = rgb(0x141414);
      l.belly = .4f;
      break;
    case C_NORM:
      l.topT = 2;
      l.top = rgb(0x2f6a40);
      l.pants = rgb(0x2a2c30);
      l.wear = WR_TIE;
      l.trim = rgb(0xe8c84a);
      l.hatT = 6;
      l.hat = rgb(0x2f6a40);
      l.hairT = 8;
      l.hair = rgb(0xd8d4cc);
      l.beard = 2;
      break;
    default:
      break;
  }
  return l;
}

// Somebody with a part to play. He keeps a short diary of where he was, so that replays show him there.
struct CastMember {
  struct Past {
    float t;
    vec3 p;
    float yaw, sp, ph;
  };
  bool on = false, vanish = false;
  int who = 0;
  Look look;
  vec3 p, to, home;
  float yaw = 0, face = 0, sp = 0, ph = 0, pace = 1.7f, stuck = 0;
  std::vector<Past> past;
  int tick = 0;
  void put(int w, vec3 at, float y, uint32_t seed = 0) {
    *this = CastMember();
    on = true;
    who = w;
    look = castLook(w, seed);
    p = to = home = onLand(at);
    yaw = face = y;
  }
  void walk(vec3 q, float v = 1.7f, bool gone = false) {
    to = q;
    pace = v;
    vanish = gone;
    stuck = 0;
  }
  bool there() const { return len(flat(to - p)) < .5f; }
  void step(float dt) {
    if (!on) return;
    vec3 w = flat(to - p);
    float d = len(w), want = d > .35f ? pace : 0;
    for (auto &c : cars.v)
      if (c.on && c.mode == VM_SIM && len2(c.p - p) < 64) {
        vec3 l = c.local(p + vec3{0, .8f, 0});
        float s = c.speed();
        if (fabsf(l.z) < c.s().half.z + .7f && l.x * sgn(s) > 0 && fabsf(l.x) < c.s().half.x + .8f + fabsf(s) * .8f && fabsf(s) > 2) {
          w = c.right() * (l.z >= 0 ? 1.f : -1.f);
          want = 4.5f;
          d = 9;
          if (tick % 90 == 0) snd.play(SX_SHOUT, .5f, 0, look.fem ? 1.6f : 1);
        }
      }  // out of the way of cars
    sp = damp(sp, want, 8, dt);
    if (d > .35f) {
      vec3 dir = norm(w), was = p, n;
      face = atan2f(dir.z, dir.x);
      p += dir * (std::min(sp, d * 4) * dt);
      W.collide(p, .27f, .42f, 1.6f, n);
      p.y = W.ground(p.x, p.z, p.y + .45f).y;
      if (len(p - was) < sp * dt * .3f) {
        if ((stuck += dt) > 1.2f) {
          p += vec3{-dir.z, 0, dir.x} * (dt * 2);
        }
        if (stuck > 5) p = onLand(to + vec3{0, .5f, 0});
      }
    } else if (vanish)
      on = false;
    yaw = lerpAng(yaw, face, 1 - expf(-9 * dt));
    ph += sp * dt * TAU / strideOf(std::max(.5f, sp));
    if (tick++ % 6 == 0) {
      if (past.size() > 600) past.erase(past.begin(), past.begin() + 200);
      past.push_back({gTime, p, yaw, sp, ph});
    }
  }
};

