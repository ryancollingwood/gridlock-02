#include "14_player/01_player_state.inc"  // inside struct Player: fields, changing between board, foot, car and ragdoll
#include "14_player/02_ledges_and_climbing.inc"  // inside struct Player: room to stand, finding ledges, climbing them
#include "14_player/03_on_foot.inc"  // inside struct Player: falling, landing, walking, steering, footsteps
#include "14_player/04_swimming.inc"  // inside struct Player: swimming and climbing out
#include "14_player/05_fighting.inc"  // inside struct Player: aiming, fists, bat, guns, bullets
#include "14_player/06_getting_in_and_out.inc"  // inside struct Player: doors, carjacking, leaving, bailing out
#include "14_player/07_driving_injury_and_tick.inc"  // inside struct Player: driving, ragdoll, death, events, step
#include "14_player/08_body_poses.inc"  // inside struct Player: his skeleton in every situation, the carried board
#include "14_player/09_player_drawing.inc"  // inside struct Player: gun meshes, drawing, sights, writing the snapshot
