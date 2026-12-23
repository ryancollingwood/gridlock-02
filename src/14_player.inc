#include "14_player/01_player_state.inc"  // inside struct Player: fields, changing between board, foot, car and ragdoll
#include "14_player/02_ledges_and_climbing.inc"  // inside struct Player: room to stand, finding ledges, climbing them
#include "14_player/03_on_foot.inc"  // inside struct Player: falling, landing, walking, steering, footsteps
#include "14_player/04_swimming.inc"  // inside struct Player: swimming and climbing out
#include "14_player/05_fighting.inc"  // inside struct Player: aiming, fists, bat, guns, bullets
#include "14_player/06_getting_in_and_out.inc"  // inside struct Player: doors, carjacking, leaving, bailing out
#include "14_player/07_driving_injury_and_tick.inc"  // inside struct Player: driving, ragdoll, death, events, step
#include "14_player/08_body_poses.inc"  // inside struct Player: his skeleton in every situation, the carried board
#include "14_player/09_player_drawing.inc"  // inside struct Player: gun meshes, drawing, sights, writing the snapshot
#include "14_player/10_police_people.inc"  // Police: creating, moving and hurting officers and gangsters
#include "14_player/11_police_fighting.inc"  // Police: aiming, shooting, brawling, foot patrol, act(), arrest
#include "14_player/12_police_wanted_level.inc"  // Police: witnesses, crimes, stars, losing the law
#include "14_player/13_police_cars.inc"  // Police: squads, where they appear, getting out, driving
#include "14_player/14_police_dispatch.inc"  // Police: roadblocks, passing chases, answering calls, whom to send
#include "14_player/15_police_helicopter.inc"  // Police: flying the helicopter, its light and gunner
#include "14_player/16_tyre_punctures.inc"  // Police: spike strips and shot tyres, for any car
#include "14_player/17_police_tick_and_drawing.inc"  // Police: step, write to the snapshot, meshes, draw
#include "14_player/18_skater_pose.inc"  // Skater::animate: board and body from the simulation state
#include "14_player/19_harbour.inc"  // struct Harbor: ships, buoys, gulls and bridge lights
#include "14_player/20_parked_lots.inc"  // struct Lots: stealable vehicles left in lots, yards and on piers
