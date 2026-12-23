#include "09_crash/01_hulls_and_contacts.inc"  // physics: car feel, skin, lattice links, finding contacts
#include "09_crash/02_bending.inc"  // physics: the lattice dents and springs back
#include "09_crash/03_wreckage.inc"  // physics: loose parts and debris, tearing off; sounds and shards
#include "09_crash/04_impulses.inc"  // physics: contact solver, street furniture that gives way
#include "09_crash/05_car_driving.inc"  // physics: grip, gears, suspension, engine and steering of cars
#include "09_crash/06_damage.inc"  // physics: parts let go, health, fire, explosions; effects and sounds
#include "09_crash/07_vehicle_tick.inc"  // physics: Garage::step and solve; Garage::write fills the Snap
#include "09_crash/08_bike_riding.inc"  // physics: bike state, controls; inside struct BikeSim: falls, bumps, rolling
#include "09_crash/09_bike_air.inc"  // physics: inside struct BikeSim: quarter pipes, flips, tricks, landing
#include "09_crash/10_bike_rails_and_walls.inc"  // physics: inside struct BikeSim: grinds, wall rides, tumbling riderless
#include "09_crash/11_bike_tick_and_snapshot.inc"  // inside struct BikeSim: pose values for drawing, run; then Snap entries
#include "09_crash/12_riders.inc"  // drawing: seated and riding poses (Player also uses them), helmets, drivers' looks
#include "09_crash/13_vehicle_drawing.inc"  // drawing: swinging parts, Garage::draw
