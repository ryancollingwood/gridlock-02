// ---- decals: what is flat and stuck to something ----
// What a level can stick to a floor, a wall or a ceiling. The pictures are painted in 05_world/46i_decals.inc, where a decal is also cut out of the surface
// that it sticks to. What is here is what the rules need: which there are, their usual size, and which way up they are.
enum DecalHow { DH_TEXT, DH_PAINT, DH_PAPER, DH_STAIN };  // letters of the player's own; how the others age: paint flakes, paper tears, a stain fades
struct DecalDef {
  const char *key, *name, *group;  // key: its name in a file, which must never change; group: its heading on the shelf
  float w, h;                      // the usual size in metres
  DecalHow how;
  int ink;  // the usual colour; -1: it is painted in colours of its own, and nobody can choose
};
static const DecalDef DECALS[] = {
    {"text-tag", "Tag of your own", "Lettering", 3, .9f, DH_TEXT, 0xff3da0},
    {"text-block", "Block letters", "Lettering", 3.6f, 1, DH_TEXT, 0x3ad0e8},
    {"text-stencil", "Stencil", "Lettering", 2.6f, .6f, DH_TEXT, 0x1c1c20},
    {"text-sign", "Neat lettering", "Lettering", 2.4f, .4f, DH_TEXT, 0xf4f0e4},
    {"tag-krom", "Tag: KROM", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-zeph", "Tag: ZEPH 1", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-sk8", "Tag: SK8", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-ollie", "Tag: OLLIE", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-dusk", "Tag: DUSK", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-tre", "Tag: TRE 02", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-comply", "Tag: no comply", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"tag-rad", "Tag: RAD!", "Graffiti", 1.9f, .8f, DH_PAINT, -1},
    {"scrawl-1", "Names on names", "Graffiti", 2.6f, 1.16f, DH_PAINT, -1},
    {"scrawl-2", "Names on names 2", "Graffiti", 2.6f, 1.16f, DH_PAINT, -1},
    {"piece-flow", "Piece: FLOW", "Graffiti", 4.6f, 2, DH_PAINT, -1},
    {"piece-monster", "Piece: monster", "Graffiti", 2.2f, 2.2f, DH_PAINT, -1},
    {"piece-crown", "Crown", "Graffiti", 1, .7f, DH_PAINT, 0xf7d02c},
    {"piece-heart", "Heart", "Graffiti", .9f, .9f, DH_PAINT, 0xe23030},
    {"stencil-pigeon", "Stencil: pigeon", "Graffiti", .9f, .9f, DH_PAINT, 0x1c1c20},
    {"piece-orchard", "Wall piece: ORCHARD", "Graffiti", 8.5f, 2.6f, DH_PAINT, -1},
    {"mural-party", "Mural: block party", "Graffiti", 10.4f, 3, DH_PAINT, -1},
    {"mural-river", "Mural: the river", "Graffiti", 9, 3, DH_PAINT, -1},
    {"poster-1", "Small poster: lost cat", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-2", "Small poster: drum & bass", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-3", "Small poster: guitar", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-4", "Small poster: moving", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-5", "Small poster: open mic", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-6", "Small poster: skate jam", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-7", "Small poster: room for rent", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-8", "Small poster: punk matinee", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-9", "Small poster: DJ KROM", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-10", "Small poster: break battle", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-11", "Small poster: mixtape", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-12", "Small poster: psychic", "Posters and stickers", .58f, .8f, DH_PAPER, -1},
    {"poster-rollers", "Poster: night skate", "Posters and stickers", 1.2f, 1.8f, DH_PAPER, -1},
    {"poster-ferry", "Poster: a film", "Posters and stickers", 1.2f, 1.8f, DH_PAPER, -1},
    {"poster-brass", "Poster: brass band", "Posters and stickers", 1.2f, 1.8f, DH_PAPER, -1},
    {"flyer-cat", "Flyer: lost cat", "Posters and stickers", .3f, .42f, DH_PAPER, -1},
    {"flyer-room", "Flyer: room to let", "Posters and stickers", .3f, .42f, DH_PAPER, -1},
    {"flyer-lessons", "Flyer: guitar lessons", "Posters and stickers", .3f, .42f, DH_PAPER, -1},
    {"notice", "Notice: no bills", "Posters and stickers", .8f, .4f, DH_PAPER, -1},
    {"sticker-hello", "Sticker: hello", "Posters and stickers", .3f, .2f, DH_PAPER, -1},
    {"sticker-smile", "Sticker: smile", "Posters and stickers", .2f, .2f, DH_PAPER, -1},
    {"sticker-bolt", "Sticker: lightning", "Posters and stickers", .2f, .2f, DH_PAPER, -1},
    {"sticker-eye", "Sticker: eye", "Posters and stickers", .2f, .2f, DH_PAPER, -1},
    {"arrow-ahead", "Arrow: ahead", "Marks on the ground", 1, 3.4f, DH_PAINT, 0xf0ede2},
    {"arrow-left", "Arrow: left", "Marks on the ground", 1.6f, 3.2f, DH_PAINT, 0xf0ede2},
    {"arrow-right", "Arrow: right", "Marks on the ground", 1.6f, 3.2f, DH_PAINT, 0xf0ede2},
    {"mark-line", "Line", "Marks on the ground", 4, .15f, DH_PAINT, 0xf0ede2},
    {"mark-dashes", "Broken line", "Marks on the ground", 8, .15f, DH_PAINT, 0xf0ede2},
    {"mark-hatch", "Keep clear", "Marks on the ground", 3, 2, DH_PAINT, 0xf5b81c},
    {"mark-cross", "Cross", "Marks on the ground", 1, 1, DH_PAINT, 0xf0ede2},
    {"mark-ring", "Ring", "Marks on the ground", 2, 2, DH_PAINT, 0xf0ede2},
    {"mark-bay", "Parking bay", "Marks on the ground", 2.5f, 5, DH_PAINT, 0xf0ede2},
    {"mark-cycle", "Bicycle", "Marks on the ground", 1.4f, .9f, DH_PAINT, 0xf0ede2},
    {"mark-survey", "Marks of a survey", "Marks on the ground", 1.6f, 1, DH_PAINT, 0xff7a2a},
    {"chalk-hopscotch", "Chalk: hopscotch", "Marks on the ground", 4.2f, 2, DH_PAINT, -1},
    {"chalk-words", "Chalk: words", "Marks on the ground", 3.8f, 1.85f, DH_PAINT, -1},
    {"chalk-sun", "Chalk: sun", "Marks on the ground", 1.4f, 1.4f, DH_PAINT, -1},
    {"tyre-straight", "Tyre marks", "Marks on the ground", 1.8f, 7, DH_STAIN, 0x121214},
    {"tyre-curve", "Tyre marks: a turn", "Marks on the ground", 6, 6, DH_STAIN, 0x121214},
    {"tyre-ring", "Tyre marks: rings", "Marks on the ground", 7, 7, DH_STAIN, 0x121214},
    {"crack-long", "Crack: long", "Damage", 3, .9f, DH_STAIN, 0x18161a},
    {"crack-web", "Crack: like a web", "Damage", 1.8f, 1.8f, DH_STAIN, 0x18161a},
    {"crack-branch", "Crack: branches", "Damage", 2.2f, 2.2f, DH_STAIN, 0x18161a},
    {"pothole", "Pothole", "Damage", 1.5f, 1.2f, DH_STAIN, -1},
    {"patch", "Patch of asphalt", "Damage", 2.4f, 1.6f, DH_STAIN, -1},
    {"plaster", "Plaster gone", "Damage", 1.8f, 1.3f, DH_STAIN, -1},
    {"holes", "Holes", "Damage", 1, 1, DH_STAIN, -1},
    {"oil", "Oil", "Stains", 1.4f, 1.1f, DH_STAIN, 0x0c0b0e},
    {"damp", "Water", "Stains", 2, 1.6f, DH_STAIN, 0x2e2c28},
    {"rust", "Rust", "Stains", 1, .8f, DH_STAIN, 0x8a4418},
    {"moss", "Moss", "Stains", 1.6f, .9f, DH_STAIN, 0x4e6a24},
    {"soot", "Soot", "Stains", 1.8f, 1.8f, DH_STAIN, 0x0e0d0d},
    {"gum", "Chewing gum", "Stains", 1.4f, 1.4f, DH_STAIN, 0x2c2a2c},
    {"leak-grime", "Leak: grime", "Stains", 1.2f, 2.8f, DH_STAIN, 0x24221c},
    {"leak-rust", "Leak: rust", "Stains", .8f, 2.2f, DH_STAIN, 0x8a4418},
    {"leak-lime", "Leak: lime", "Stains", .9f, 2, DH_STAIN, 0xdedacb},
};
static const int DECAL_KINDS = sizeof DECALS / sizeof *DECALS;
static const char *const EDGE_KEY[] = {"none", "dark", "white"};  // the outline of letters
static const int EDGES = 3;

// The rules of one, without the level round it.
struct Decals {
  static const int LETTERS = 28;
  static constexpr float LEAST = .1f, LARGEST = 24;  // metres
  static int find(const std::string &key) {
    for (int i = 0; i < DECAL_KINDS; i++)
      if (key == DECALS[i].key) return i;
    return -1;
  }
  static bool farSeen(float w, float h) { return w * h >= 4; }  // large enough to be in the distant look of a tile
  static bool lettering(int what) { return what >= 0 && what < DECAL_KINDS && DECALS[what].how == DH_TEXT; }
  // What is left of a text: letters that every style of lettering has, one space at a time.
  static std::string letters(const std::string &s) {
    std::string o;
    for (char c : s)
      if (o.size() < LETTERS && c >= 32 && c < 127 && (c != ' ' || (!o.empty() && o.back() != ' '))) o += c;
    while (!o.empty() && o.back() == ' ') o.pop_back();
    return o;
  }
};
// How it lies on its surface: n is where that faces, u what is up in the picture and r its right, for somebody who looks at the surface. They always make a
// right hand, so no letter is ever mirrored. On a wall up is up. On floors and ceilings it is -z, and the turn does the rest: against the clock, for him.
struct DecalFrame {
  vec3 p, r, u, n;
  DecalFrame(vec3 at, vec3 out, float turn) : p(at), n(norm(out)) {
    const vec3 up = fabsf(n.y) < .8f ? vec3{0, 1, 0} : vec3{0, 0, -1}, u0 = norm(up - n * dot(up, n)), r0 = cross(u0, n);
    const float c = cosf(turn), s = sinf(turn);
    r = r0 * c + u0 * s, u = u0 * c - r0 * s;
  }
  // The turn with which `up` is up in the picture, as far as that is possible on the surface.
  static float turnFor(vec3 out, vec3 up) {
    const DecalFrame f({0, 0, 0}, out, 0);
    return atan2f(-dot(up, f.r), dot(up, f.u));
  }
  // How far it reaches along each axis of the world, for the box round it.
  vec3 reach(float w, float h) const {
    auto k = [&](float a, float b) { return fabsf(a) * w * .5f + fabsf(b) * h * .5f; };
    return {k(r.x, u.x), k(r.y, u.y), k(r.z, u.z)};
  }
};
