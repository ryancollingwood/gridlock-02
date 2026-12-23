// ============================================================================
//  CITY
//     Where everything is, and what can be touched. Uses core.h only: nothing
//     here draws, and nothing here knows who lives in the city.
//
//     The map   gMap: roads, lanes, junctions, signals, blocks; avX stZ avHW stHW;
//               terrainY terrainN waterY bridgeY; districtAt; inPark inRiver
//     Things    Solid Rail Prop Emitter Ground Puddle; SF_... surfaces;
//               PROPS: name, weight and size of each kind; gPuddles
//     Plans     CityPlan::plan(block): the buildings; furnish: what stands at the
//               kerbs; kerbSpots: parking spaces; signalHeads: lamps at a junction.
//               ParkPlan::ways(): the paths of the park. Known without loading
//     World W   ground collide ray sight clear near list: ask about what is loaded;
//               breakProp add: change it; stream: load what is near a place;
//               tile: what is loaded; version: changes whenever that does
// ============================================================================
#pragma once

#include "core.h"

#include "city/01_map.inc"  // streets, water, terrain, blocks, RoadMap gMap
#include "city/02_solids_and_props.inc"  // surfaces, solids, rails, props, puddles
#include "city/03_corners_and_signals.inc"  // struct CityPlan: outlines of blocks, corners, signal heads
#include "city/04_lot_plans.inc"  // inside struct CityPlan: building lots, ground-floor modules
#include "city/05_kerbs.inc"  // inside struct CityPlan: what stands on sidewalks, parking spaces
#include "city/06_park_paths.inc"  // struct ParkPlan
#include "city/07_world.inc"  // tiles, World: queries, props, what loading offers
