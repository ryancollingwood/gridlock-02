#include "07a_shared_state/01_world_snapshot.inc"  // Snap: one instant of the world; mixSnap() blends two
#include "07a_shared_state/02_hero.inc"  // Hero: the player as other systems see them; weapons
#include "07a_shared_state/03_particle_effects.inc"  // Fx: sparks, smoke, fire, tyre marks, rings in puddles
#include "07a_shared_state/04_player_messages.inc"  // Dash: radar blips, objectives and messages to the player
#include "07a_shared_state/05_past_and_viewer.inc"  // Past: the last tick and the tick counter; Viewer: from where he is seen
