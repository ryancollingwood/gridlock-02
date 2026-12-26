// With the keys and the mouse of a player, inside struct BlocksTest.
void ware(const char *name) {
  tabKey(true), T.frames(1);
  const auto goods = editor.goods();
  for (size_t i = 0; i < goods.size(); i++)
    if (goods[i].name == name) check(clickOn(T, Tray::GOODS + (int)i), std::string("a click on ") + name);
  tabKey(false), T.frames(1);
  check(editor.chosenName() == name, std::string("the catalogue has ") + name);
}
void drag(Key key, vec3 a, vec3 b, vec3 from, int n) {  // the button goes down at a, and the cross moves to b
  T.aim(a, from);
  const vec3 eye = editor.eye;
  gSeat->in.hit[key] = gSeat->in.down[key] = true;
  for (int i = 0; i <= n; i++) {
    T.aim(lerp(a, b, (float)i / n), eye - lerp(a, b, (float)i / n));
    settle();
  }
  gSeat->in.down[key] = false;
  T.frames(2), settle();
}
void keys(vec3 p) {
  MapTool &k = editor.map;
  const uint32_t sum0 = MapRoom::sum();
  mapRoom.forget();
  T.swap();
  check(game.mode == Game::EDIT, "he builds");
  T.tool(Editor::BLOCKS);
  check(editor.mapping() && k.single() && editor.chosenName() == "Single blocks", "7 begins with single blocks: " + editor.chosenName());
  auto offers = [&](const char *key) {
    const Panel q = editor.panel();
    return std::any_of(q.strip.begin(), q.strip.end(), [&](const KeyRow &s) { return !strcmp(s.k, key); });
  };
  wait(p);
  // One block on the ground, another on it, a third at its side.
  const int i0 = m().cx(p.x), j0 = m().cz(p.z), foot = half(p.y);
  auto has = [&](int i, int j, int h) {
    const int c = j * m().GX + i;
    for (uint32_t e = m().stand.first[c]; e < m().stand.first[c + 1]; e++)
      if (h >= m().stand.run[e].a && h < m().stand.run[e].b) return (int)m().stand.run[e].m;
    return -1;
  };
  const float y0 = m().Y0 + foot * .5f;
  T.aim(p, {-6, 5, 1});
  check(k.target.on && !k.target.block && k.target.add == Blocks::Spot{i0, j0, foot}, "on the ground a block is offered where the cross is");
  check(offers("CLICK") && offers("X") && offers("F"), "the strip has the keys");
  for (int n = 0; n < 40 && k.stuff != MM_BRICK; n++) T.stroke(30);
  check(k.stuff == MM_BRICK, "] goes through the materials");
  T.stroke(33), T.stroke(30);
  check(k.stuff == MM_BRICK, "and [ back");
  T.tap(K_FIRE), settle();
  check(has(i0, j0, foot) == MM_BRICK && has(i0, j0, foot + 1) == MM_BRICK && has(i0, j0, foot + 2) < 0, "a click puts a cube of a metre there: " + editor.say);
  T.aim({p.x, y0 + 1, p.z}, {-6, 5, 1});
  check(k.target.block && k.target.axis == 1 && k.target.add == Blocks::Spot{i0, j0, foot + 2}, "at once the cross finds it, and the next one goes on it");
  gSeat->in.down[K_MANUAL] = true;
  T.tap(K_FIRE);
  gSeat->in.down[K_MANUAL] = false;
  settle();
  check(has(i0, j0, foot + 2) == MM_BRICK && has(i0, j0, foot + 3) < 0, "with SHIFT it is half as high");
  T.aim({p.x - .5f, y0 + .4f, p.z}, {-6, 3, 1});
  check(k.target.block && k.target.axis == 0 && k.target.side == -1, "from the side the cross points to the side");
  T.tap(K_FIRE), settle();
  check(has(i0 - 1, j0, foot) == MM_BRICK, "where the next one goes: " + editor.say);
  T.aim({p.x - .5f, y0 + 1, p.z}, {-6, 5, 1});
  T.look("blocks-1-single");
  check(mapRoom.done[0].size() == 3, "three clicks are three steps");
  T.aim({p.x, y0 + 1.5f, p.z}, {-6, 5, 1});
  T.tap(K_X), settle();
  check(has(i0, j0, foot + 2) < 0, "X takes the block under the cross away, and no more: " + editor.say);
  check(has(i0, j0, foot + 1) < 0 && has(i0, j0, foot) == MM_BRICK, fmt("a cube of a metre from its top down (%d %d)", has(i0, j0, foot + 1), has(i0, j0, foot)));
  for (int n = 0; n < 4; n++) T.tap(K_T), settle();
  check(MapRoom::sum() == sum0, "T four times, and nothing is left: " + editor.say);

  // A wall: a row on the ground, and then along its face.
  drag(K_FIRE, p + vec3{0, 0, -4}, p + vec3{0, 0, 4}, {-9, 9, 0}, 12);
  int row = 0;
  for (int j = -4; j <= 4; j++) row += has(i0, j0 + j, foot) == MM_BRICK;
  check(row == 9 && mapRoom.done[0].size() == 1, fmt("one pull lays a row of nine: %d, in %d steps", row, (int)mapRoom.done[0].size()));
  T.tap(K_T), settle();
  check(MapRoom::sum() == sum0, "and T takes all of it back at once");
  T.tap(K_RESET), settle();
  for (int n = 1; n < 4; n++) drag(K_FIRE, {p.x, y0 + n, p.z - 4}, {p.x, y0 + n, p.z + 4}, {-9, 9, 0}, 12);
  int all = 0;
  for (int j = -4; j <= 4; j++)
    for (int h = 0; h < 8; h++) all += has(i0, j0 + j, foot + h) == MM_BRICK;
  check(all == 72, fmt("four rows make a wall: %d of 72 half metres", all));
  wait(p);
  T.aim({p.x - .5f, y0 + 2, p.z}, {-9, 3, 5});
  T.look("blocks-2-wall");
  const uint32_t wall = MapRoom::sum();
  // A hole into it, with X held, along its face; and closed again with the material that F takes from beside it.
  drag(K_X, {p.x - .5f, y0 + 1.5f, p.z - 1}, {p.x - .5f, y0 + 1.5f, p.z + 1}, {-7, 2, 1}, 8);
  int gone = 0;
  for (int j = -4; j <= 4; j++)
    for (int h = 0; h < 8; h++) gone += has(i0, j0 + j, foot + h) < 0;
  check(gone == 6, fmt("X held makes a hole of three blocks: %d half metres", gone));
  wait(p);
  T.look("blocks-3-hole");
  for (int n = 0; n < 5; n++) T.stroke(30);
  check(k.stuff != MM_BRICK, "another material");
  T.aim({p.x - .5f, y0 + 1.5f, p.z - 3}, {-7, 2, 1}), T.tap(K_ENTER);
  check(k.stuff == MM_BRICK, "F takes the material under the cross");
  drag(K_FIRE, {p.x, y0 + 1, p.z - 1}, {p.x, y0 + 1, p.z + 1}, {-7, 4, 0}, 8);  // on the sill of the hole
  check(MapRoom::sum() == wall, "and the hole is closed without a trace: " + editor.say);

  // A box and something round.
  ware("Add a box");
  T.aim(p + vec3{5, 0, 0}, {-9, 14, 0});
  for (int n = 0; n < 60 && k.cut.x > 5; n++) T.tap(K_TRE);
  for (int n = 0; n < 60 && k.cut.y > 3; n++) T.tap(K_HEEL);
  check(fabsf(k.cut.x - 5) < .01f && fabsf(k.cut.z - 5) < .01f && fabsf(k.cut.y - 3) < .01f, fmt("5 by 3 by 5 m: %.1f %.1f %.1f", k.cut.x, k.cut.y, k.cut.z));
  T.aim(p + vec3{5, 0, 0}, {-9, 14, 0});
  const std::string told = [&] {
    for (const PanelRow &q : editor.panel().row)
      if (q.name.find("New blocks") == 0) return q.value;
    return std::string();
  }();
  check(told == "150", "the inspector says how many blocks will be added: " + told);
  T.look("blocks-4-box");
  const size_t runs = m().stand.run.size();
  T.tap(K_FIRE), settle();
  check(m().stand.run.size() == runs + 25, fmt("a click fills it: %d runs more; ", (int)(m().stand.run.size() - runs)) + editor.say);
  wait(p);
  T.look("blocks-5-filled");
  T.aim({p.x + 5, y0 + 3, p.z}, {-9, 14, 0});
  k.cutLift = -3;
  T.frames(1);
  const Panel full = editor.panel();
  const uint32_t filled = MapRoom::sum();
  check(full.bad && full.worry.find("no air") != std::string::npos, "where all is full he is told so beforehand: " + full.worry);
  T.tap(K_FIRE), settle();
  check(MapRoom::sum() == filled, "and a click does nothing");
  k.cutLift = 0;
  T.tap(K_OLLIE);
  check(k.set, "SPACE keeps it in its place");
  T.tap(K_AIM);
  check(!k.set && editor.mapping(), "and the right button lets go of it");
  T.tap(K_T), settle();
  check(MapRoom::sum() == wall, "T takes the box away: " + editor.say);
  T.tap(K_FIRE), settle(), T.aim(p + vec3{5, 0, 0}, {-9, 14, 0});
  ware("Add a round");
  T.aim(p + vec3{5, 0, 5}, {-9, 14, 0}), T.tap(K_FIRE), settle();
  wait(p);
  T.look("blocks-6-round");
  tabKey(true), T.frames(2), T.photo("blocks-7-catalogue"), tabKey(false), T.frames(1);
  T.stroke(44, "?"), T.look("blocks-8-keys"), T.stroke(44, "?");
  while (now(undo)) {}
  check(MapRoom::sum() == sum0, "all of it can be taken back");
  paint(p);
  check(MapRoom::sum() == sum0, "and nothing is left of the painting");
  // Into a street: he is told why not.
  for (int n = 0; n < 60 && editor.chosenName() != "Single blocks"; n++) T.tap(K_CAM);  // round the shelf with C
  check(k.single() && !k.paints(), "C comes round to the first tool again: " + editor.chosenName());
  const MapRoad &road = m().road[0];
  const vec3 way = lerp(road.p[0], road.p[1], .5f);
  wait(way);
  T.aim(way, {-4, 9, 0});
  T.tap(K_FIRE), settle();
  check(MapRoom::sum() == sum0 && editor.say.find("street") != std::string::npos, "nothing is built into a street, and he is told: " + editor.say);
  repair();
  check(MapRoom::sum() == sum0, "and nothing is left of that either");
}
// A wall is built, and painted in each of the ways.
void paint(vec3 p) {
  MapTool &k = editor.map;
  const int i0 = m().cx(p.x), j0 = m().cz(p.z), foot = half(p.y);
  const float y0 = m().Y0 + foot * .5f;
  Blocks::Region q = box(p, 1, 4, 9);
  check(now(MapStep::blocks(MapStep::ADD, q, MM_BRICK)), "a wall to be painted: " + why);
  wait(p);
  const CellRect all = CellRect{i0, j0, i0, j0}.wider(12).on(m());
  const std::vector<uint8_t> was = grid(all);
  auto painted = [&](int stuff) {  // how many half metres have it now; -1: something else has changed too
    const std::vector<uint8_t> is = grid(all);
    int n = 0;
    for (size_t e = 0; e < is.size(); e++)
      if (is[e] != was[e]) {
        if (was[e] != MM_BRICK + 1 || is[e] != stuff + 1) return -1;
        n++;
      }
    return n;
  };
  auto choose = [&](int stuff) {
    for (int n = 0; n < 40 && k.stuff != stuff; n++) T.stroke(30);
    check(k.stuff == stuff, "the material can be chosen");
  };
  auto back = [&](const char *what) {
    const size_t had = mapRoom.done[0].size();
    T.tap(K_T), settle();
    check(!painted(0) && mapRoom.done[0].size() + 1 == had, std::string("T takes back at once ") + what);
  };
  ware("Paint blocks");
  choose(MM_STONE);
  const vec3 face{p.x - .5f, y0 + 2.4f, p.z}, from{-8, 2, 2};
  T.aim(face, from);
  T.tap(K_FIRE), settle();
  check(painted(MM_STONE) == 2, fmt("a click paints one block: %d; ", painted(MM_STONE)) + editor.say);
  T.tap(K_X), settle();
  check(painted(MM_STONE) == 2 && editor.say.find("only paints") != std::string::npos, "X takes nothing away with this tool: " + editor.say);
  back("one block");
  drag(K_FIRE, face - vec3{0, 0, 3}, face + vec3{0, 0, 3}, from, 14);
  check(painted(MM_STONE) == 14, fmt("a pull paints a stripe: %d of 14", painted(MM_STONE)));
  wait(p);
  T.look("paint-1-stripe");
  back("the stripe");
  T.aim({p.x + 5, y0, p.z}, {-9, 14, 0}), T.tap(K_FIRE), settle();
  check(!painted(MM_STONE), "on the ground there is nothing to paint: " + editor.say);
  ware("Paint a box");
  k.cut = {3, 1, 3}, k.cutLift = 0, k.cutYaw = 0;
  T.aim(face, from);
  const Panel panel = editor.panel();
  check(std::any_of(panel.row.begin(), panel.row.end(), [](const PanelRow &r) { return r.name.find("To paint") == 0 && r.value == "6"; }), "the inspector says how many blocks get paint");
  T.look("paint-2-box");
  T.tap(K_FIRE), settle();
  check(painted(MM_STONE) == 6, fmt("a box paints what is in it: %d of 6", painted(MM_STONE)));
  back("the box");
  ware("Everywhere on the map");
  choose(MM_STONE);
  const auto a = amounts();
  T.aim(face, from), T.tap(K_FIRE), settle();
  check(!painted(MM_STONE) && k.swapping == MM_BRICK && k.swapN == a[MM_BRICK], fmt("the first click only asks, and says how many: %d of %d", (int)k.swapN, (int)a[MM_BRICK]));
  check(editor.panel().worry.find("Click again") != std::string::npos, "it says so: " + editor.panel().worry);
  T.look("paint-3-everywhere");
  T.tap(K_AIM);
  check(!k.swapping && editor.mapping() && k.now().kind == MapTool::SWAP, "the right button leaves it");
  T.tap(K_FIRE), T.tap(K_FIRE), settle();
  const auto b = amounts();
  check(painted(MM_STONE) == 72 && !b[MM_BRICK] && b[MM_STONE] == a[MM_STONE] + a[MM_BRICK], fmt("the second does it: %d of 72; ", painted(MM_STONE)) + editor.say);
  wait(p);
  T.look("paint-4-done");
  back("the whole map");
  ware("Stone");
  T.aim(face, from), T.tap(K_FIRE), settle();
  check(painted(MM_STONE) == 72, fmt("and all that touch, as before: %d of 72; ", painted(MM_STONE)) + editor.say);
  back("all that touch");
  tabKey(true), T.frames(2), T.photo("paint-5-catalogue"), tabKey(false), T.frames(1);
  check(now(undo), "the wall goes: " + why);
  wait(p);
}
// A wall of the city itself: a hole is made in it, and closed as a player does it, from the outside, with the material of the wall.
void repair() {
  const uint32_t sum0 = MapRoom::sum();
  MapTool &k = editor.map;
  vec3 at{0, 0, 0};
  auto stuff = [&](int i, int j, int h) {
    const int c = j * m().GX + i;
    for (uint32_t e = m().stand.first[c]; e < m().stand.first[c + 1]; e++)
      if (h >= m().stand.run[e].a && h < m().stand.run[e].b) return (int)m().stand.run[e].m;
    return -1;
  };
  int found = 0;  // a flat piece of brick wall that looks to the east, with room before it
  for (size_t c = 0; c < m().y.size() && !found; c++) {
    const int i = (int)(c % m().GX), j = (int)(c / m().GX), h = half(m().y[c]) + 8;
    if (i < 30 || j < 30 || i > m().GX - 30 || j > m().GZ - 30 || m().outsideAt(i, j) || stuff(i, j, h) != MM_BRICK) continue;
    bool ok = true;
    for (int b = -4; b <= 4 && ok; b++)
      for (int k = -3; k <= 3 && ok; k++) {
        ok = stuff(i, j + b, h + k) == MM_BRICK;
        for (int a = 1; a <= 12 && ok; a++) ok = stuff(i + a, j + b, h + k) < 0 && m().thin.first[(j + b) * m().GX + i + a] == m().thin.first[(j + b) * m().GX + i + a + 1];
      }
    if (ok) found = 1, at = {m().X0 + i + .5f, m().Y0 + h * .5f + .5f, m().Z0 + j + .5f};
  }
  check(found, "there is a flat brick wall");
  wait(at);
  T.aim(at + vec3{.5f, 0, 0}, {8, 2, 2});
  check(k.target.block && k.target.axis == 0, fmt("the cross points to its side: at %.1f %.1f %.1f, from %.1f %.1f %.1f", at.x, at.y, at.z, editor.eye.x, editor.eye.y, editor.eye.z));
  T.tap(K_ENTER);
  const Blocks::Spot s = k.target.hit;
  at = {m().X0 + s.i + .5f, m().Y0 + s.lo * .5f + .5f, m().Z0 + s.j + .5f};
  const vec3 out = k.target.axis == 0 ? vec3{(float)k.target.side, 0, 0} : vec3{0, 0, (float)k.target.side}, along{fabsf(out.z), 0, fabsf(out.x)};
  const vec3 a = at + out * .5f - along, b = at + out * .5f + along, from = out * 8.f + along * 2.f + vec3{0, 2, 0};
  T.aim(at + out * .5f, from), T.look("repair-1-before");
  drag(K_X, a, b, from, 10);
  wait(at);
  const uint32_t hole = MapRoom::sum();
  check(hole != sum0, "there is a hole in it: " + editor.say);
  T.aim(at + out * .5f, from), T.look("repair-2-hole");
  drag(K_FIRE, a - out, b - out, from, 10);
  wait(at);
  T.aim(at + out * .5f, from), T.look("repair-3-closed");
  check(MapRoom::sum() == sum0, "and it is closed without a trace: " + editor.say);
  T.tap(K_T), settle();
  check(MapRoom::sum() == hole, "T opens it again");
  T.tap(K_T), settle();
}
