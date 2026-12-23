// ============================================================================
//  SNAPSHOT
//     What the simulation tells everybody who looks on: one instant of the
//     world, the last half minute of them, and messages. Uses core.h only: it
//     holds results, and does not know how they came about or how they look.
//
//     People    Joint, Skel: 23 joints; NpcS FarS BirdS RagS: people and birds
//     Vehicles  VK_... kinds, VP_... parts, VL_... lights; VehS DebS LawS;
//               gDents: the bent shapes that VehS::dent and DebS::dent number
//     Snap      all that moves, at one tick; mixSnap: a moment between two
//     Player    gSeat: the player whose turn it is; gSeat->hero: read it freely,
//               change it through its functions only
//     Messages  gSeat->dash: say talk hint blip, the job and its timer
//     Past      gPast: the last tick and the tick counter;
//               gSeat->viewer: from where he is seen, and wishes to the camera
//     Replay    recd: push(snap) each tick; sample(t, snap): any moment since
//               oldest()
//
//     What just happened, crashes and shots for example, is in gEvents (core.h).
//     Sounds go to `snd` (section 8), particles to `fx` (section 7a): both do
//     work of their own with the loaded city or the sound card.
// ============================================================================
#pragma once

#include "core.h"

#include "snapshot/01_skeleton.inc"  // Joint, Skel
#include "snapshot/02_vehicles.inc"  // kinds, parts and lights of vehicles; Dent, gDents; VehS, DebS
#include "snapshot/03_world_snapshot.inc"  // Snap: one instant of the world; mixSnap() blends two
#include "snapshot/04_hero.inc"  // Hero: the player as other systems see them; weapons
#include "snapshot/05_player_messages.inc"  // Dash: radar blips, objectives and messages to the player
#include "snapshot/06_past_and_viewer.inc"  // Past: the last tick and the tick counter; Viewer: from where he is seen
#include "snapshot/07_recorder.inc"  // struct Recorder: the tape of snapshots
#include "snapshot/08_seat.inc"  // Seat: all that belongs to one player; gSeat: the one whose turn it is
