// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  float hour = 17.1f, rain = 0, wet = 0, fog = 0, rate = .5f;  // rate: game minutes per real second
  float night() const {
    float h = fmodf(hour + 24, 24.f);
    return h > 12 ? smooth(18.6f, 20.4f, h) : 1 - smooth(5.2f, 6.8f, h);
  }
  bool lamps() const { return night() > .25f; }
  // Towards the sun (or, half a day behind it, the moon) as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
  // lags a little to the south, so that it still reaches into the cross streets.
  static vec3 orb(float hour, float dec) {
    float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
    dec *= PI / 180;
    float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
          north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
          g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
    return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
  }
};
static Env gEnv;
