// With the keys and the mouse of a player, inside struct PartsTest.
void ware(const char *name) {
  if (editor.chosenName() == name) return;
  for (int n = 0; n < 60 && editor.chosenName() != name; n++) T.tap(K_CAM);
  check(editor.chosenName() == name, std::string("C goes to ") + name);
}
void type(const char *s, int code = 0) {
  for (const char *c = s; *c; c++) {
    const char one[2] = {*c, 0};
    DeskEvent e;
    e.kind = DeskEvent::KEY_DOWN, e.code = code, e.text = one;
    check(editor.naming.event(e), "what he types goes into the name");
  }
}
void keys(vec3 p) {
  MapTool &k = editor.map;
  PartHand &h = k.hand;
  build(p + vec3{-9, 0, -6});
  mapRoom.forget();
  const uint32_t built = MapRoom::sum();
  const auto had = stuff();
  const vec3 a = p + vec3{-9, 0, -6};
  const int i = m().cx(a.x), j = m().cz(a.z), foot = half(a.y);
  T.swap();
  T.tool(Editor::BLOCKS);
  auto offers = [&](const char *key) {
    const Panel q = editor.panel();
    return std::any_of(q.strip.begin(), q.strip.end(), [&](const KeyRow &s) { return !strcmp(s.k, key); });
  };
  auto value = [&](const char *name) {
    for (const PanelRow &q : editor.panel().row)
      if (q.name == name) return q.value;
    return std::string("-");
  };
  wait(p);
  ware("Copy a structure");
  T.aim({a.x + 2, a.y + 1, a.z + 1}, {-5, 9, 9});
  check(k.over.kind == Structure::BLOCKS, "the structure under the cross is shown");
  T.look("parts-1-structure");
  T.tap(K_FIRE);
  check(h.on && h.part.blocks() == 42 && h.kept < 0, "a click takes it into the hand: " + editor.say);
  check(MapRoom::sum() == built, "which changes nothing yet");
  check(offers("CLICK") && offers("F") && offers("V") && offers(";") && offers("SPACE") && offers("RMB"), "the strip has the keys");
  const vec3 b = p + vec3{4, 0, 3};
  T.aim(b, {-9, 12, 14});
  check(value("Blocks (0.5 m)") == "42", "the inspector counts: " + value("Blocks (0.5 m)"));
  T.look("parts-2-in-hand");
  T.tap(K_SHOVE), T.tap(K_V);
  check(h.turn == 3 && h.mirror && value("Turned") == "270 deg, mirrored", "L turns it and V mirrors it: " + value("Turned"));
  T.tap(K_V), T.tap(K_KICK);
  check(!h.turn && !h.mirror && h.now == h.part, "and back");
  T.tap(K_HORN), T.tap(K_HORN);
  check(h.up == 2 && value("Above the cross") == "1.0 m", "H lifts it by half metres");
  T.tap(K_BOARD), T.tap(K_BOARD);
  T.aim(b, {-9, 12, 14});
  const Put q = k.put(editor.at);
  T.tap(K_FIRE), settle();
  check(stands(h.part, q.x, q.z, q.lo) && q.lo == half(m().y[(size_t)(q.z + 1) * m().GX + q.x + 2]) && h.on, "a click copies it where the outline was, and it stays in the hand: " + editor.say);
  T.aim(b, {-9, 12, 14});
  check(k.target.block, "the cross is on the copy now");
  T.tap(K_FIRE), settle();
  check(stands(h.part, k.put(editor.at).x, k.put(editor.at).z, foot) || mapRoom.done[0].size() >= 1, "another click: " + editor.say);
  while (now(undo)) {}
  wait(p);
  // SPACE keeps it where it is, F moves it there.
  T.aim(b, {-9, 12, 14});
  T.tap(K_OLLIE);
  T.aim(b + vec3{6, 0, 2}, {-9, 12, 14});
  check(h.set && k.put(editor.at).x == q.x && k.put(editor.at).z == q.z, "SPACE keeps it where it is");
  T.tap(K_AIM);
  check(!h.set && h.on, "the right button lets go of it");
  T.aim(b, {-9, 12, 14});
  T.tap(K_ENTER), settle();
  check(stands(h.part, q.x, q.z, q.lo) && stuff() == had && !h.on, "F moves it: " + editor.say);
  check(mapRoom.done[0].size() == 1, "in one step");
  T.look("parts-3-moved");
  T.tap(K_T), settle();
  check(MapRoom::sum() == built, "and T brings it back");
  // A row.
  T.aim({a.x + 2, a.y + 1, a.z + 1}, {-5, 9, 9}), T.tap(K_FIRE);
  for (int n = 0; n < 3; n++) T.tap(K_IMP);
  T.tap(K_METHOD), T.tap(K_HARD);
  check(h.times == 4 && h.way == 1 && h.gap == 1 && value("In a row to the") == "South", "four of them to the south, a metre apart: " + value("In a row to the"));
  T.aim(p + vec3{4, 0, -7}, {-14, 14, 9});
  check(!offers("F"), "a row cannot be moved");
  T.look("parts-4-row");
  const Put row = k.put(editor.at);
  T.tap(K_FIRE), settle();
  int stand = 0;
  for (int n = 0; n < 4; n++) stand += stands(h.part, row.x, row.z + n * 4, row.lo);
  check(stand == 4 && mapRoom.done[0].size() == 1, fmt("a click builds all of them in one step: %d; ", stand) + editor.say);
  wait(p);
  T.look("parts-5-row-built");
  // On one of them it does not fit, unless in pieces.
  for (int n = 0; n < 3; n++) T.tap(K_TRE);
  T.aim({m().X0 + row.x + 2.5f, a.y, m().Z0 + row.z - .2f}, {0, 6, -14});
  const uint32_t rows = MapRoom::sum();
  check(!h.pieces && editor.panel().bad && editor.panel().worry.find("does not fit") != std::string::npos, "he is told that it does not fit: " + editor.panel().worry);
  T.look("parts-6-refused");
  T.tap(K_FIRE), settle();
  check(MapRoom::sum() == rows, "and then nothing is done: " + editor.say);
  T.stroke(30), T.frames(1);
  check(h.pieces && !editor.panel().bad && editor.panel().worry.find("left out") != std::string::npos, "] puts down what fits: " + editor.panel().worry);
  T.tap(K_FIRE), settle();
  check(MapRoom::sum() != rows, "a click does that: " + editor.say);
  T.tap(K_T), settle();
  T.stroke(33);
  // Kept under a name, and taken from there.
  T.stroke(41);
  check(editor.naming.open && editor.naming.part, "; asks for a name");
  while (!editor.naming.text.empty()) type("x", 51);
  type("my tower");
  T.look("parts-7-name");
  T.tap(K_OK);
  check(!editor.naming.open && partFiles.all.size() == 1 && partFiles.all[0].name == "MY TOWER" && partFiles.all[0].part == h.part, "it is kept: " + editor.say);
  partFiles.keep("OTHER", ReshapeTest::kept());
  T.tap(K_AIM);
  check(!h.on && editor.mapping(), "the right button puts it away");
  while (now(undo)) {}
  wait(p);
  ware("Kept parts");
  check(h.on && h.kept == 0 && editor.panel().title == "MY TOWER", "the kept ones come into the hand by themselves: " + editor.panel().title);
  T.aim(b, {-9, 12, 14});
  const Put c = k.put(editor.at);
  T.tap(K_FIRE), settle();
  check(stands(h.part, c.x, c.z, c.lo) && mapRoom.done[0].size() == 1, "a click puts it down: " + editor.say);
  wait(p);
  T.look("parts-8-kept");
  now(undo), mapRoom.forget();  // as when somebody new has come
  wait(p);
  T.tap(K_FIRE), settle();
  check(stands(h.part, c.x, c.z, c.lo), "it is sent again if the others do not have it any more: " + editor.say);
  T.tap(K_ENTER);
  check(h.on, "it cannot be moved: " + editor.say);
  T.stroke(47), T.frames(1);
  check(h.kept == 1 && editor.panel().title == "OTHER", ". takes the next one");
  now(undo);
  T.tap(K_AIM);
  // With a box, a part of it; copied next to itself again and again, so that the original grows.
  ware("Copy a box");
  k.cut = {3, 1, 3}, k.cutLift = 0, k.cutYaw = 0;
  T.aim({a.x + 1, a.y + 1, a.z + 1}, {-5, 9, 9});
  k.cutLift = -1;
  T.frames(1);
  T.look("parts-9-box");
  T.tap(K_FIRE);
  check(h.on && h.part.w == 3 && h.part.d == 3 && h.part.blocks() == 18, fmt("a box takes what is in it: %d x %d, %d; ", h.part.w, h.part.d, (int)h.part.blocks()) + editor.say);
  T.aim(b, {-9, 12, 14}), T.tap(K_FIRE), settle();
  now(MapStep::blocks(MapStep::TINT, {{i, j, foot}}, false, ++pulls, MM_STONE));
  const size_t steps = mapRoom.done[0].size();
  T.aim(b + vec3{6, 0, 0}, {-9, 12, 14}), T.tap(K_FIRE), settle();
  check(mapRoom.done[0].size() == steps + 1, "a copy is what he took, also when the original has changed: " + editor.say);
  T.tap(K_AIM);
  T.stroke(44, "?"), T.look("parts-10-keys"), T.stroke(44, "?");
  tabKey(true), T.frames(2), T.photo("parts-11-catalogue"), tabKey(false), T.frames(1);
  while (now(undo)) {}
  check(MapRoom::sum() == built, "all of it can be taken back");
  T.swap();
}
