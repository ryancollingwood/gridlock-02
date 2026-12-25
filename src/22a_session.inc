// ============================================================================
//  22a. PLAYING TOGETHER
//     One game is the host: it runs the city and all rules, for everybody. The
//     others are guests: they send their keys, are told what there is to see
//     and hear, and draw it. A guest runs no rules at all. What he is told is
//     put where drawing, sound and HUD look for it, so these do not know the
//     difference; that is what 02 is for.
//
//     The outside world is not trusted, on either side: see net.h. The host
//     believes what a guest says about his own money and weapons.
// ============================================================================
#include "22a_session/01_messages.inc"  // what is said besides pictures of things, and how
#include "22a_session/02_likeness.inc"  // who sits where; SelfS, RoadS, CastS: what drawing, HUD and cameras read live, copied out and in
#include "22a_session/02a_building.inc"  // struct Building: who may change the level, who holds what, undo for each, asking and answering
#include "22a_session/03_host.inc"  // struct Host: lets guests in, hears their keys, tells them the city
#include "22a_session/04_guest.inc"  // struct Guest: finds a game, joins it, shows what he is told
