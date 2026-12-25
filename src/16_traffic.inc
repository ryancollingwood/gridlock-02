#include "16_traffic/01_lane_survey.inc"  // lane geometry, conflicting paths at junctions, kerb spaces, init
#include "16_traffic/02_population.inc"  // how many cars, which kinds, placing and removing them
#include "16_traffic/03_traffic_tick.inc"  // sorting agents by lane, obstacles, step
#include "16_traffic/04_nearby_and_parked_cars.inc"  // which drivers and kerb spaces hold real vehicles
#include "16_traffic/05_driving.inc"  // looking ahead, junctions, think, move, sync to vehicles
#include "16_traffic/06_lane_changes_and_horns.inc"  // slower decisions: horns, lane changes, stops
#include "16_traffic/07_incidents.inc"  // shots, crashes, drivers getting out, rejoining, stolen cars
#include "16_traffic/10_placed_things.inc"  // what a level has put in the way
#include "16_traffic/11_closed_lanes.inc"  // streets that a level has blocked, and how drivers get out of them
#include "16_traffic/09_trams.inc"  // Trams: where they go, stops, lights, what is in their way
#include "16_traffic/08_distant_traffic_record.inc"  // writing down drivers without a real vehicle, for replays
