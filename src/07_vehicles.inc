#include "07_vehicles/01_vehicle_specs.inc"  // VehKind and VEH: size, mass, power and price of each kind
#include "07_vehicles/02_soft_body.inc"  // Dent lattice, and where suspension and damage put the wheels
#include "07_vehicles/03_vehicle_state.inc"  // Vehicle (one live vehicle), VehS and DebS (as recorded)
#include "07_vehicles/04_body_surfaces.inc"  // BodySkin and Pen: smooth surfaces that car panels are cut from
#include "07_vehicles/05_car_panels.inc"  // CarModel; inside struct CarBuild: doors, wings, lids, glasshouse
#include "07_vehicles/06_car_lamps_and_bumpers.inc"  // inside struct CarBuild: lamps, bumpers, fascia, grilles
#include "07_vehicles/07_car_interior_and_engine.inc"  // inside struct CarBuild: mirrors, seats, dashboard, underside, engine, far outline
#include "07_vehicles/08_car_shapes.inc"  // inside struct CarBuild: defOf(), the body outline of each kind
#include "07_vehicles/09_car_assemblies.inc"  // inside struct CarBuild: sides, hood, trunk, tailgate, seats, plates
#include "07_vehicles/10_car_models.inc"  // inside struct CarBuild: cab, police, limo, sedan, compact, sport, muscle, SUV
#include "07_vehicles/11_van_truck_bus.inc"  // inside struct CarBuild: van, truck and bus models
#include "07_vehicles/12_car_livery.inc"  // inside struct CarBuild: far-off extras, signwriting, stripes, build()
#include "07_vehicles/13_car_wheels.inc"  // tyres and wheel styles
#include "07_vehicles/14_car_art.inc"  // CarArt: finished car meshes on the GPU; seated drivers
#include "07_vehicles/15_garage.inc"  // Garage: the pool of all vehicles (global cars)
#include "07_vehicles/16_world_snapshot.inc"  // Snap: one instant of the world; mixSnap() blends two
#include "07_vehicles/17_hero.inc"  // Hero: the player as other systems see them; weapons
#include "07_vehicles/18_particle_effects.inc"  // Fx: sparks, smoke, fire, tyre marks, contact shadows
#include "07_vehicles/19_player_messages.inc"  // Dash: radar blips, objectives and messages to the player
#include "07_vehicles/20_bike_geometry.inc"  // BikeGeo and BikeRig: where the parts of a bike are
#include "07_vehicles/21_bike_kit.inc"  // BikeKit: tubes, wheels, chains, levers; printed stickers
#include "07_vehicles/22_sportbike_and_chopper.inc"  // inside struct BikeArt: init(), sports bike, chopper
#include "07_vehicles/23_scooter_and_bmx.inc"  // inside struct BikeArt: scooter, BMX, draw()
#include "07_vehicles/24_vehicle_collision.inc"  // bodies to bump into, stand on and shoot at
#include "07_vehicles/25_ragdoll.inc"  // Ragdoll: limp bodies and getting up again
#include "07_vehicles/26_npc_poses.inc"  // npcSkel(): the pose of anybody in Snap::npc
