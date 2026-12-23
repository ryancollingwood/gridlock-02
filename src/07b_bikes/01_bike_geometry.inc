// ---- motorcycles and the BMX: shape, moving parts and drawing ----------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.

enum BikePart {
  BP_BODY,
  BP_BARS,
  BP_LEGS,
  BP_ARM,
  BP_WHEEL_F,
  BP_WHEEL_R,
  BP_CRANK,
  BP_PEDAL,
  BP_STAND,
  BP_HEADLAMP,
  BP_TAILLAMP,
  BP_N
};  // LEGS: the half of the fork that slides with the front wheel. ARM: the rear swingarm
enum BikeX {
  BX_BARS,
  BX_WHIP,
  BX_CRANK,
  BX_TABLE,
  BX_POSE,
  BX_CROUCH,
  BX_RISE,
  BX_BACK,
  BX_TUCK,
  BX_KICK,
  BX_N
};  // VehS::ex. BARS, WHIP, CRANK: extra bar, frame and crank angles. TABLE: bike laid flat, -1..1. POSE: how far into pose VehS::pose. CROUCH, RISE (off the
    // seat), BACK (hips over the rear wheel), TUCK, KICK (stand down): 0..1
static const float BIKE_SAG = .34f;  // share of the suspension used up by standing still

// Fixed points of each bike in its own frame, metres. head and rake give the steering axis; grip and foot are the right-hand ones, straight ahead.
struct BikeGeo {
  vec3 head;
  float rake;
  vec3 grip, foot, pivot, bb;
  float crankR, susF, susR;
};
static const BikeGeo BIKE[4] = {{{.410f, .880f, 0}, .420f, {.262f, .925f, .275f}, {-.300f, .400f, .185f}, {-.235f, .425f, 0}, {}, 0, .115f, .105f},
                                {{.520f, .860f, 0}, .660f, {.140f, 1.060f, .335f}, {.420f, .330f, .235f}, {-.270f, .300f, 0}, {}, 0, .120f, .080f},
                                {{.310f, .860f, 0}, .450f, {.215f, .985f, .285f}, {.160f, .262f, .135f}, {-.250f, .300f, 0}, {}, 0, .080f, .070f},
                                {{.342f, .640f, 0}, .270f, {.300f, .955f, .315f}, {}, {-.095f, .285f, 0}, {-.095f, .285f, 0}, .172f, .050f, .046f}};
static int bikeIdx(int kind) { return kind >= VK_SPORTBIKE && kind <= VK_BMX ? kind - VK_SPORTBIKE : 0; }

struct BikeFrame {  // a rigid placement; at() takes points of the straight, unladen bike
  vec3 p;
  quat q;
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  BikeFrame turn(vec3 c, quat r) const {
    quat n = qmul(q, r);
    return {p + qrot(q, c) - qrot(n, c), n};
  }
  BikeFrame shift(vec3 d) const { return {p + qrot(q, d), q}; }
  mat4 mat() const { return mTrans(p) * mQuat(q); }
};
struct BikeRig {
  const BikeGeo *g;
  const VehSpec *s;
  vec3 axis;
  BikeFrame base, body, bars, legs, arm, wheelF, wheelR, crank;  // axis: steering axis, pointing up; base: the bike without tail whips
  explicit BikeRig(const VehS &o) {
    g = &BIKE[bikeIdx(o.kind)];
    s = &VEH[o.kind];
    const vec3 Z{0, 0, 1}, X{1, 0, 0};
    axis = {-sinf(g->rake), cosf(g->rake), 0};
    base = {o.p, o.q};
    if (o.ex[BX_KICK] > 0) base = base.turn({0, 0, 0}, qaxis(X, -.19f * o.ex[BX_KICK]));
    if (float t = o.ex[BX_TABLE]; t != 0) base = base.turn({.05f, .80f, 0}, qmul(qaxis({0, 1, 0}, .35f * t), qaxis(X, 1.25f * t)));
    body = base.turn(g->head, qaxis(axis, o.ex[BX_WHIP]));
    bars = base.turn(g->head, qaxis(axis, -(o.steer + o.ex[BX_BARS])));
    legs = bars.shift(axis * ((o.susp[0] - BIKE_SAG) * g->susF));
    vec3 af{s->axF, s->wheelR, 0}, ar{s->axR, s->wheelR, 0};
    wheelF = legs.turn(af, qaxis(Z, -fmodf(o.spinF, TAU)));
    arm = body.turn(g->pivot, qaxis(Z, -(o.susp[2] - BIKE_SAG) * g->susR / std::max(.2f, g->pivot.x - s->axR)));
    wheelR = arm.turn(ar, qaxis(Z, -fmodf(o.spinR, TAU)));
    crank = body.turn(g->bb, qaxis(Z, -o.ex[BX_CRANK]));
  }
  vec3 grip(int right) const {
    vec3 a = g->grip;
    if (!right) a.z = -a.z;
    return bars.at(a);
  }
  vec3 pedal(int right) const {
    return crank.at(g->bb + vec3{right ? g->crankR : -g->crankR, 0, right ? .135f : -.135f});
  }  // where the ball of the foot goes on the BMX
  vec3 foot(int right) const {
    if (g->crankR > 0) return pedal(right);
    vec3 a = g->foot;
    if (!right) a.z = -a.z;
    return body.at(a);
  }
};

