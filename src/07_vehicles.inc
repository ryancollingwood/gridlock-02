#include "07_vehicles/01_vehicle_specs.inc"  // VEH: size, mass, power and price of each kind
#include "07_vehicles/02_soft_body.inc"  // shape of the lattice, and where suspension and damage put the wheels
#include "07_vehicles/03_vehicle_state.inc"  // Vehicle: one live vehicle
#include "07_vehicles/03a_car_shapes_and_drivers.inc"  // CarShapes: measured parts; crewLook(), driverSkel(): who sits at the wheel, and how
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
#include "07_vehicles/14_car_art.inc"  // CarArt: finished car meshes on the GPU
#include "07_vehicles/15_garage.inc"  // Garage: the pool of all vehicles (global cars)
