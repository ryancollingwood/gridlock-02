#include "16_traffic/01_lane_survey.inc"  // lane geometry, conflicting paths at junctions, kerb spaces, init
#include "16_traffic/02_population.inc"  // how many cars, which kinds, placing and removing them
#include "16_traffic/03_traffic_tick.inc"  // sorting agents by lane, obstacles, step
#include "16_traffic/04_nearby_and_parked_cars.inc"  // which drivers and kerb spaces hold real vehicles
#include "16_traffic/05_driving.inc"  // looking ahead, junctions, think, move, sync to vehicles
#include "16_traffic/06_lane_changes_and_horns.inc"  // slower decisions: horns, lane changes, stops
#include "16_traffic/07_incidents.inc"  // shots, crashes, drivers getting out, rejoining, stolen cars
#include "16_traffic/08_distant_traffic_drawing.inc"  // recording and showing drivers without a real vehicle
#include "16_traffic/09_traffic_signals.inc"  // lamps of traffic lights and walk signs
