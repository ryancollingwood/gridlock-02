#include "05_world/02_kit_core.inc"  // inside struct Kit: fields, collision, building blocks, shape helpers, Sheet
#include "05_world/03_prop_art.inc"  // inside struct Kit: sign packing; painted art for props and the old street
#include "05_world/04_street_furniture.inc"  // inside struct Kit: lamps, benches, trees, ramps, food cart, subway stairs
#include "05_world/05_party_and_sidewalk_fixtures.inc"  // inside struct Kit: block-party dressing, kerb clutter, kiosks, stalls, laundry
#include "05_world/06_car_meshes.inc"  // inside struct Kit: car shapes, truck body, parked cars and their collision
#include "05_world/07_shop_art.inc"  // inside struct Kit: building style, shop list, painted signs and shop windows
#include "05_world/08_detailed_buildings.inc"  // inside struct Kit: facades, windows, fire escapes, storefronts, stoops, party walls
#include "05_world/09_old_street.inc"  // inside struct Kit: the original block: plaza, skate park, street, houses
#include "05_world/10_city_art.inc"  // inside struct Kit: shop, show and hotel names; painted signs and road markings
#include "05_world/11_corners_and_signals.inc"  // inside struct Kit: pads, signal housings, corner posts
#include "05_world/12_shop_parts.inc"  // inside struct Kit: colours, signs, awnings and shutters of shops, and who gets which
#include "05_world/13_ground_floors.inc"  // inside struct Kit: wall helpers; shops, lobbies, docks, garages, theatres, banks
#include "05_world/13a_shop_fronts.inc"  // inside struct Kit: the shapes a shop front can have, and which shop gets which
#include "05_world/13b_upper_fronts.inc"  // inside struct Kit: windows, cornices, bay windows and balconies of ordinary buildings, and who gets which
#include "05_world/13c_city_styles.inc"  // inside struct Kit: per city, which of all these its buildings may have and how often; New York's table
#include "05_world/14_upper_floors_and_roofs.inc"  // inside struct Kit: light fire escapes, roofs, raising a building, roof billboards
#include "05_world/15_open_lots.inc"  // inside struct Kit: plaza furniture, pocket parks, parking lots, building sites
#include "05_world/16_sidewalks_and_roads.inc"  // inside struct Kit: pavement, roadway, what stands on it
#include "05_world/17_old_street_surroundings.inc"  // inside struct Kit: lots and walls round the old street, near and far
#include "05_world/18_city_blocks_and_map_edge.inc"  // inside struct Kit: prop prototypes, whole blocks near and far, map edge
#include "05_world/18a_changed_houses.inc"  // inside struct Kit: what goes with a building that a level has changed
#include "05_world/19_west_side_toolkit.inc"  // inside struct Kit: west side walls, masses, signs, marquees, masonry, kerbs
#include "05_world/20_west_side_art.inc"  // inside struct Kit: painted billboards, theatre boards and names
#include "05_world/21_times_square.inc"  // inside struct Kit: its lots, theatres, ticker tower, islands, live screens
#include "05_world/22_thirty_fourth_street.inc"  // inside struct Kit: Empire State, department store, arena, post office
#include "05_world/23_bus_terminal.inc"  // inside struct Kit: the two wings, trusses, coaches, rooftop parking
#include "05_world/24_library_and_bryant_park.inc"  // inside struct Kit: lions, library, carousel, kiosks, the lawn
#include "05_world/25_convention_center.inc"  // inside struct Kit: glass hall by the river; picks west side landmarks
#include "05_world/26_east_side_toolkit.inc"  // inside struct Kit, struct East: finishes, massing, arches, columns, lobbies, statues, streets
#include "05_world/27_east_side_art.inc"  // inside struct Kit, struct East: painted signs, reliefs, clocks, stained glass, flags
#include "05_world/28_meridian_center.inc"  // inside struct Kit, struct East: plaza furniture; slabs, sunken rink, music hall, studios
#include "05_world/29_cathedral_and_museum.inc"  // inside struct Kit, struct East: the Fifth Avenue cathedral; the 53rd Street museum
#include "05_world/30_grand_terminal_and_park_avenue_gate.inc"  // inside struct Kit, struct East: station, raised drive, slab tower, gatehouse
#include "05_world/31_midtown_towers.inc"  // inside struct Kit, struct East: steel-crowned tower, sloping-top tower, two Park Avenue slabs
#include "05_world/32_hotel_concert_hall_and_circle.inc"  // inside struct Kit, struct East: chateau hotel, carriage, concert hall, Columbus-style circle
#include "05_world/33_park_ground_and_trees.inc"  // inside struct Kit, struct East: Central Park paths, ground, trees, rocks
#include "05_world/34_park_pond_and_terrace.inc"  // inside struct Kit, struct East: bridge, boats, birds, the Saucer, fountain terrace
#include "05_world/35_park_landmarks.inc"  // inside struct Kit, struct East: carousel, bandshell, obelisk, castle, zoo, ballfield
#include "05_world/36_park_edge_and_landmark_dispatch.inc"  // inside struct Kit, struct East: park border, tiles; East ends; Kit landmark dispatch
#include "05_world/37_riverside_toolkit.inc"  // inside struct Kit: Way lines, struts, ribbons, sloped solids, ship hulls
#include "05_world/38_hudson_bridge.inc"  // inside struct Kit: towers, deck, cables, anchorages, approach viaduct, interchange
#include "05_world/39_hudson_vessels.inc"  // inside struct Kit: pier and shed helpers, aircraft, tour boats, carrier, liner
#include "05_world/40_hudson_piers.inc"  // inside struct Kit: barge ramp, terminal, driving range, heliport, 12th Avenue shore
#include "05_world/41_jersey_land.inc"  // inside struct Kit: terrain, roads, pavements, utility poles, cliff, woods, quarry
#include "05_world/42_jersey_houses.inc"  // inside struct Kit: Palisade Heights houses, lots, home blocks, car parks
#include "05_world/43_jersey_places.inc"  // inside struct Kit: toll plaza, motel, diner, church, skate park, overpass, lookout
#include "05_world/44_jersey_tiles.inc"  // inside struct Kit: everything on one Jersey tile, near and far
#include "05_world/45_jersey_low_bank.inc"  // inside struct Kit: marina, cranes, export terminal, rail cars, distant horizon
#include "05_world/46_east_river_front.inc"  // inside struct Kit: East River shore, council building, its fountain
#include "05_world/45a_melbourne_steps.inc"  // inside struct Kit: Melbourne: steps in walls, roofs and on the ground that stand for a slanting line
#include "05_world/46a_melbourne.inc"  // inside struct Kit: Melbourne from its cells: walls, ground, deck, fences, roads, backdrop
#include "05_world/46b_melbourne_houses.inc"  // inside struct Kit: Melbourne's ordinary buildings: shop names, styles, verandahs
#include "05_world/46c_melbourne_lanes.inc"  // inside struct Kit: the backs of those buildings along the lanes: doors, pipes, hoists, murals
#include "05_world/46d_melbourne_towers.inc"  // inside struct Kit: podiums, fins, panels, sunshades, frames and balconies of its towers
#include "05_world/46e_melbourne_ironwork.inc"  // inside struct Kit: verandahs with iron lace, towers on street corners
#include "05_world/46f_level_pieces.inc"  // inside struct Kit: ramps, ledges and rails that a level adds
#include "05_world/46j_shape_fronts.inc"  // inside struct Kit: shops, doors and lobbies of the city on the sides of shapes
#include "05_world/46g_melbourne_waters.inc"  // inside struct Kit: lakes and falls that somebody has made in the editor
#include "05_world/46i_decals.inc"  // inside struct Kit: what can be stuck to a surface: pictures, letters, and cutting it out of a mesh
#include "05_world/47_jersey_and_river_art.inc"  // inside struct Kit: painted road signs and names; far water; Kit ends
#include "05_world/47a_picture_cache.inc"  // PictureCache: painted signs and decals are kept on disk for the next start
#include "05_world/48_world_streaming.inc"  // TileArt, PropArt; building, loading and dropping tiles; the global W
#include "05_world/48a_surfaces.inc"  // decals of a tile; Walls: the exact surfaces near somebody who sticks something to them
#include "05_world/49_city_drawing.inc"  // drawCity(): the loaded tiles and their props
#include "05_world/50_lantern_lights.inc"  // light pools under the lantern posts nearest the camera
