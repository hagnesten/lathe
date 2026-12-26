#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::nav_mesh_3d_from > [ ] = { "scene", "children", "still" };

	template < >
	inline constexpr const char* rows_words < lathe::sense_how > [ ] = { "nothing", "seen", "heard", "remembered" };

	template < >
	inline constexpr const char* rows_words < lathe::nav_agent_3d_state > [ ] = { "idle", "moving", "arrived", "blocked" };

	template < >
	inline constexpr const char* rows_words < lathe::nav_way > [ ] = { "walk", "jump", "drop", "climb" };

	template < >
	inline constexpr field_row rows_fields < lathe::nav_leap > [ ] = {

		ROWS_FIELD ( lathe::nav_leap, way, .names = rows_names < lathe::nav_way > ( ), .tip = "Jump, drop or climb; walk switches this kind off" ),
		ROWS_FIELD ( lathe::nav_leap, across, .least = 0.0, .most = 100.0, .tip = "How far it goes over the ground at most, in meters, beyond the agent's own width" ),
		ROWS_FIELD ( lathe::nav_leap, up, .least = 0.0, .most = 100.0, .tip = "How far up it goes at most, in meters" ),
		ROWS_FIELD ( lathe::nav_leap, down, .least = 0.0, .most = 100.0, .tip = "How far down it goes at most, in meters" ),
		ROWS_FIELD ( lathe::nav_leap, every, .least = 0.1, .most = 100.0, .tip = "How far apart it looks for them along an edge, in meters" ),
		ROWS_FIELD ( lathe::nav_leap, cost, .least = 0.01, .tip = "How many times its length it costs to cross" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_leaps_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_leaps_3d, kinds, .tip = "Up to four kinds of jump that it looks for at the edges of the mesh" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_mesh_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_mesh_3d, agent_radius, .least = 0.0, .most = 50.0, .tip = "Meters kept clear of walls and drops" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, agent_height, .least = 0.0, .most = 100.0, .tip = "Meters of room an agent needs above the ground" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, climb, .least = 0.0, .most = 50.0, .tip = "The highest step an agent walks up or down, in meters" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, slope, .least = 0.0, .most = 89.0, .tip = "The steepest ground that is walkable, in degrees" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, cell_size, .least = 0.01, .most = 10.0, .tip = "The size of the voxels, in meters; smaller follows shapes more closely and builds slower" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, tile_cells, .least = 8.0, .most = 1024.0, .tip = "Cells across each square tile of the mesh" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, from, .names = rows_names < lathe::nav_mesh_3d_from > ( ), .tip = "The whole scene, only the entities under this one, or only those marked as still" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, layers, .tip = "A mask of the collider layers that count" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, around, .least = 0.0, .tip = "Builds only the ground this near to agents, in meters; 0 builds all of it" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, a_tick, .least = 1.0, .tip = "How many new tiles are built a tick at most with around; the tiles agents stand on are always built at once" ),
		ROWS_FIELD ( lathe::nav_mesh_3d, built ),
		ROWS_FIELD ( lathe::nav_mesh_3d, baked )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_agent_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_agent_3d, target, .tip = "Where to go, in world space" ),
		ROWS_FIELD ( lathe::nav_agent_3d, going, .tip = "On walks to the target, off slows to a stop" ),
		ROWS_FIELD ( lathe::nav_agent_3d, face, .tip = "Turns the entity the way it walks" ),
		ROWS_FIELD ( lathe::nav_agent_3d, more ),
		ROWS_FIELD ( lathe::nav_agent_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_agent_3d, speed, .tip = "Meters a second at most" ),
		ROWS_FIELD ( lathe::nav_agent_3d, acceleration, .tip = "Meters a second per second; 0 walks at full speed at once" ),
		ROWS_FIELD ( lathe::nav_agent_3d, radius, .tip = "The agent's radius, for keeping agents apart" ),
		ROWS_FIELD ( lathe::nav_agent_3d, height, .tip = "The agent's height, for keeping agents apart" ),
		ROWS_FIELD ( lathe::nav_agent_3d, stopping, .tip = "How far short of the target it stops, in meters" ),
		ROWS_FIELD ( lathe::nav_agent_3d, lift, .tip = "How far above its feet the entity's position is, in meters" ),
		ROWS_FIELD ( lathe::nav_agent_3d, ahead, .tip = "How many seconds ahead it looks to walk around other agents; 0 only keeps them apart" ),
		ROWS_FIELD ( lathe::nav_agent_3d, room, .tip = "The room it leaves between itself and agents it walks around, in meters" ),
		ROWS_FIELD ( lathe::nav_agent_3d, state, .names = rows_names < lathe::nav_agent_3d_state > ( ) ),
		ROWS_FIELD ( lathe::nav_agent_3d, corner ),
		ROWS_FIELD ( lathe::nav_agent_3d, velocity ),
		ROWS_FIELD ( lathe::nav_agent_3d, planned ),
		ROWS_FIELD ( lathe::nav_agent_3d, mesh, .tip = "The navigation mesh to walk; none walks the one made for its size" ),
		ROWS_FIELD ( lathe::nav_agent_3d, priced ),
		ROWS_FIELD ( lathe::nav_agent_3d, leap, .names = rows_names < lathe::nav_way > ( ) ),
		ROWS_FIELD ( lathe::nav_agent_3d, path )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_flyer_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_flyer_3d, target, .tip = "Where to go, in world space" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, going, .tip = "On flies to the target, off slows to a stop" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, face, .tip = "Turns the entity the way it flies" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_flyer_3d, speed, .tip = "Meters a second at most" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, acceleration, .tip = "Meters a second per second; 0 turns and stops at once" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, radius, .tip = "The room it needs around it, in meters" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, stopping, .tip = "How far short of the target it stops, in meters" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, cell, .tip = "How far apart the points are that it looks for a way through, in meters" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, reach, .tip = "How far out of the straight way it looks for one, in meters" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, layers, .tip = "The collider layers it flies around" ),
		ROWS_FIELD ( lathe::nav_flyer_3d, state, .names = rows_names < lathe::nav_agent_3d_state > ( ) ),
		ROWS_FIELD ( lathe::nav_flyer_3d, corner ),
		ROWS_FIELD ( lathe::nav_flyer_3d, wait ),
		ROWS_FIELD ( lathe::nav_flyer_3d, velocity ),
		ROWS_FIELD ( lathe::nav_flyer_3d, planned ),
		ROWS_FIELD ( lathe::nav_flyer_3d, path )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_agent_2d > [ ] = {

		ROWS_FIELD ( lathe::nav_agent_2d, target, .tip = "Where to go, in world space" ),
		ROWS_FIELD ( lathe::nav_agent_2d, going, .tip = "On walks to the target, off slows to a stop" ),
		ROWS_FIELD ( lathe::nav_agent_2d, face, .tip = "Turns the entity so its right side points the way it walks" ),
		ROWS_FIELD ( lathe::nav_agent_2d, diagonal, .tip = "Also steps from corner to corner on square and diamond maps, never past a wall's corner" ),
		ROWS_FIELD ( lathe::nav_agent_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_agent_2d, speed, .least = 0.0, .most = 100000.0, .tip = "Units a second at most" ),
		ROWS_FIELD ( lathe::nav_agent_2d, acceleration, .least = 0.0, .most = 100000.0, .tip = "Units a second per second; 0 walks at full speed at once" ),
		ROWS_FIELD ( lathe::nav_agent_2d, stopping, .least = 0.0, .most = 100000.0, .tip = "How far short of the target it stops, in units" ),
		ROWS_FIELD ( lathe::nav_agent_2d, state, .names = rows_names < lathe::nav_agent_3d_state > ( ) ),
		ROWS_FIELD ( lathe::nav_agent_2d, corner ),
		ROWS_FIELD ( lathe::nav_agent_2d, velocity ),
		ROWS_FIELD ( lathe::nav_agent_2d, planned ),
		ROWS_FIELD ( lathe::nav_agent_2d, map, .tip = "The tile map to walk; none walks the first solid one. On a solid map the open cells are the ground, on another the cells with a tile" ),
		ROWS_FIELD ( lathe::nav_agent_2d, seen ),
		ROWS_FIELD ( lathe::nav_agent_2d, path )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_area_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_area_3d, size ),
		ROWS_FIELD ( lathe::nav_area_3d, cost ),
		ROWS_FIELD ( lathe::nav_area_3d, blocked ),
		ROWS_FIELD ( lathe::nav_area_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_area_3d, kind, .least = 0.0, .most = 15.0, .tip = "What kind of ground it is, so agents with a nav_costs_3d can weigh it for themselves" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_costs_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_costs_3d, leaps, .least = 0.0, .tip = "The same for each kind of jump in the mesh's nav_leaps_3d; 0 for one it cannot do" ),
		ROWS_FIELD ( lathe::nav_costs_3d, costs, .least = 0.0, .tip = "How many times as much each kind of ground costs it; 0 closes that kind to it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_link_3d > [ ] = {

		ROWS_FIELD ( lathe::nav_link_3d, end ),
		ROWS_FIELD ( lathe::nav_link_3d, cost ),
		ROWS_FIELD ( lathe::nav_link_3d, both_ways ),
		ROWS_FIELD ( lathe::nav_link_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_link_3d, way, .names = rows_names < lathe::nav_way > ( ), .tip = "In a straight line, in an arc, over an edge and down, or up and over it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::nav_spot > [ ] = {

		ROWS_FIELD ( lathe::nav_spot, kind, .tip = "What kind of place it is, such as cover; a take step of a mind asks for one by this word" ),
		ROWS_FIELD ( lathe::nav_spot, radius, .least = 0.0, .most = 100.0, .tip = "How big the place is, in meters, for the mark in the scene view" ),
		ROWS_FIELD ( lathe::nav_spot, rest, .least = 0.0, .tip = "Seconds it stays closed after its holder leaves" ),
		ROWS_FIELD ( lathe::nav_spot, left ),
		ROWS_FIELD ( lathe::nav_spot, open, .tip = "On can be taken" ),
		ROWS_FIELD ( lathe::nav_spot, spare, .spare = true ),
		ROWS_FIELD ( lathe::nav_spot, holder )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sensed > [ ] = {

		ROWS_FIELD ( lathe::sensed, who ),
		ROWS_FIELD ( lathe::sensed, place ),
		ROWS_FIELD ( lathe::sensed, how, .names = rows_names < lathe::sense_how > ( ) ),
		ROWS_FIELD ( lathe::sensed, since ),
		ROWS_FIELD ( lathe::sensed, seconds )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::senses > [ ] = {

		ROWS_FIELD ( lathe::senses, on, .tip = "On sees and hears" ),
		ROWS_FIELD ( lathe::senses, leads, .tip = "Points the mind of this entity at what is noticed" ),
		ROWS_FIELD ( lathe::senses, flat, .tip = "For a 2D game: looks along its own right, in the plane of the picture" ),
		ROWS_FIELD ( lathe::senses, spare, .spare = true ),
		ROWS_FIELD ( lathe::senses, sight, .least = 0.0, .tip = "How far it sees, in meters" ),
		ROWS_FIELD ( lathe::senses, angle, .least = 0.0, .most = 6.2831853, .tip = "How wide it sees, in radians from edge to edge" ),
		ROWS_FIELD ( lathe::senses, around, .least = 0.0, .tip = "Notices anything this near, also behind its back, in meters" ),
		ROWS_FIELD ( lathe::senses, hearing, .least = 0.0, .tip = "1 hears a noise as far as its range says, 2 twice as far, 0 is deaf" ),
		ROWS_FIELD ( lathe::senses, memory, .least = 0.0, .tip = "Seconds until it forgets what it no longer notices" ),
		ROWS_FIELD ( lathe::senses, height, .tip = "How high its eyes are above its place, in meters" ),
		ROWS_FIELD ( lathe::senses, every, .least = 0.0, .most = 60.0, .tip = "Seconds between two looks" ),
		ROWS_FIELD ( lathe::senses, waited ),
		ROWS_FIELD ( lathe::senses, layers, .tip = "A mask of the collider layers that block its sight" ),
		ROWS_FIELD ( lathe::senses, groups, .tip = "A mask of the groups of noticed it cares about" ),
		ROWS_FIELD ( lathe::senses, how, .names = rows_names < lathe::sense_how > ( ) ),
		ROWS_FIELD ( lathe::senses, who ),
		ROWS_FIELD ( lathe::senses, place ),
		ROWS_FIELD ( lathe::senses, since ),
		ROWS_FIELD ( lathe::senses, known )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::noticed > [ ] = {

		ROWS_FIELD ( lathe::noticed, groups, .tip = "A mask of the groups it belongs to, such as 1 for players" ),
		ROWS_FIELD ( lathe::noticed, height, .tip = "How high above its place it is looked at, in meters" ),
		ROWS_FIELD ( lathe::noticed, ease, .least = 0.0, .tip = "1 is seen as far as the eye reaches, 0.5 half as far, 0 never" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::noise_made > [ ] = {

		ROWS_FIELD ( lathe::noise_made, place ),
		ROWS_FIELD ( lathe::noise_made, range ),
		ROWS_FIELD ( lathe::noise_made, who ),
		ROWS_FIELD ( lathe::noise_made, groups ),
		ROWS_FIELD ( lathe::noise_made, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::mind > [ ] = {

		ROWS_FIELD ( lathe::mind, file, .asset = TYPES_ASSET_MIND, .tip = "The mind file in the game's folder, such as guard.mind" ),
		ROWS_FIELD ( lathe::mind, thinking, .tip = "On thinks; off stops at the act it is on" ),
		ROWS_FIELD ( lathe::mind, spare, .spare = true ),
		ROWS_FIELD ( lathe::mind, every, .least = 0.0, .most = 60.0, .tip = "Seconds between thoughts; 0 thinks on every tick. An answer from game code is thought about at once" ),
		ROWS_FIELD ( lathe::mind, waited ),
		ROWS_FIELD ( lathe::mind, acts, .tip = "What it is doing now, as event_key of the names" ),
		ROWS_FIELD ( lathe::mind, answers ),
		ROWS_FIELD ( lathe::mind, times ),
		ROWS_FIELD ( lathe::mind, goal, .tip = "Where go steps lead, in world space, when about is empty" ),
		ROWS_FIELD ( lathe::mind, about, .tip = "The entity it thinks about: go steps lead to it and distance is measured to it" ),
		ROWS_FIELD ( lathe::mind, keys ),
		ROWS_FIELD ( lathe::mind, values ),
		ROWS_FIELD ( lathe::mind, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::deeds > [ ] = {

		ROWS_FIELD ( lathe::deeds, file, .asset = TYPES_ASSET_DEEDS, .tip = "The deeds file in the game's folder, such as door.deeds" ),
		ROWS_FIELD ( lathe::deeds, running, .tip = "On runs its deeds; off stops them where they are" ),
		ROWS_FIELD ( lathe::deeds, spare, .spare = true ),
		ROWS_FIELD ( lathe::deeds, keys ),
		ROWS_FIELD ( lathe::deeds, values ),
		ROWS_FIELD ( lathe::deeds, unused, .spare = true ),
		ROWS_FIELD ( lathe::deeds, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::deed_sent > [ ] = {

		ROWS_FIELD ( lathe::deed_sent, word ),
		ROWS_FIELD ( lathe::deed_sent, value ),
		ROWS_FIELD ( lathe::deed_sent, from )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::last_crash > [ ] = {

		ROWS_FIELD ( lathe::last_crash, report )

	};

}