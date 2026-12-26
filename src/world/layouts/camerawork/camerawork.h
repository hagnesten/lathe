#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::follow_2d > [ ] = {

		ROWS_FIELD ( lathe::follow_2d, target, .tip = "The entity to follow" ),
		ROWS_FIELD ( lathe::follow_2d, offset, .tip = "From the target to the middle of the view, in units" ),
		ROWS_FIELD ( lathe::follow_2d, box, .tip = "How much room the target has around the middle before the camera moves, in units; 0, 0 is none" ),
		ROWS_FIELD ( lathe::follow_2d, ahead, .tip = "How many seconds ahead of a moving target the camera looks" ),
		ROWS_FIELD ( lathe::follow_2d, settle, .tip = "Seconds until the camera has nearly caught up; 0 stays on the target" ),
		ROWS_FIELD ( lathe::follow_2d, leap, .tip = "A target that jumps farther than this in one tick is cut to, in units; 0 never cuts" ),
		ROWS_FIELD ( lathe::follow_2d, passed, .tip = "Kept by the engine: how far the blend into the room is, from 0 to 1" ),
		ROWS_FIELD ( lathe::follow_2d, drift, .tip = "Kept by the engine: the target's speed, smoothed" ),
		ROWS_FIELD ( lathe::follow_2d, seen, .tip = "Kept by the engine: where the target was from the camera" ),
		ROWS_FIELD ( lathe::follow_2d, rooms, .tip = "Kept by the engine: the rooms being blended" ),
		ROWS_FIELD ( lathe::follow_2d, shares, .tip = "Kept by the engine: how much each of them counts" ),
		ROWS_FIELD ( lathe::follow_2d, held, .tip = "Kept by the engine: how many of them there are" ),
		ROWS_FIELD ( lathe::follow_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::room_2d > [ ] = {

		ROWS_FIELD ( lathe::room_2d, size, .tip = "Width and height, multiplied by the entity's scale" ),
		ROWS_FIELD ( lathe::room_2d, ease, .tip = "Seconds the view takes to move into the room; 0 cuts" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::gather_2d > [ ] = {

		ROWS_FIELD ( lathe::gather_2d, group, .tip = "The number of the group to keep in view" ),
		ROWS_FIELD ( lathe::gather_2d, edge, .tip = "Room left around the group on every side, in units" ),
		ROWS_FIELD ( lathe::gather_2d, least, .tip = "The smallest height of the view, in units" ),
		ROWS_FIELD ( lathe::gather_2d, most, .tip = "The largest height of the view, in units" ),
		ROWS_FIELD ( lathe::gather_2d, settle, .tip = "Seconds until the zoom has nearly caught up; 0 keeps up exactly" ),
		ROWS_FIELD ( lathe::gather_2d, span, .tip = "Kept by the engine: the width and height the group takes" ),
		ROWS_FIELD ( lathe::gather_2d, before, .tip = "Kept by the engine: the same one tick earlier" ),
		ROWS_FIELD ( lathe::gather_2d, held, .tip = "Kept by the engine: how many entities are in the group" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::gathered_2d > [ ] = {

		ROWS_FIELD ( lathe::gathered_2d, group, .tip = "The number of the group it belongs to" ),
		ROWS_FIELD ( lathe::gathered_2d, size, .tip = "The width and height kept in view around it, multiplied by the entity's scale" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::parallax_2d > [ ] = {

		ROWS_FIELD ( lathe::parallax_2d, share, .tip = "How fast it passes the camera across and up: 1 as the scene does, 0.5 half as fast, 0 not at all, above 1 faster, as what is close" ),
		ROWS_FIELD ( lathe::parallax_2d, from, .tip = "The point, from the entity, at which the camera sees it where it was placed" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::shot > [ ] = {

		ROWS_FIELD ( lathe::shot, rank, .tip = "The camera with the highest rank shows" ),
		ROWS_FIELD ( lathe::shot, ease, .tip = "Seconds this camera takes to take over; 0 cuts" ),
		ROWS_FIELD ( lathe::shot, live, .tip = "Kept by the engine: whether this camera is the one that shows" ),
		ROWS_FIELD ( lathe::shot, spare, .spare = true ),
		ROWS_FIELD ( lathe::shot, share, .tip = "Kept by the engine: how much it counted when the blend began" ),
		ROWS_FIELD ( lathe::shot, passed, .tip = "Kept by the engine: how far its blend is, from 0 to 1" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::parting > [ ] = {

		ROWS_FIELD ( lathe::parting, other, .tip = "The camera that gets the other part of the window" ),
		ROWS_FIELD ( lathe::parting, first, .tip = "The entity this camera is for" ),
		ROWS_FIELD ( lathe::parting, second, .tip = "The entity the other camera is for" ),
		ROWS_FIELD ( lathe::parting, near, .least = 0.0, .tip = "Up to this distance between the two, this camera fills the whole window, in units" ),
		ROWS_FIELD ( lathe::parting, far, .least = 0.0, .tip = "From this distance on, each camera has half of the window, in units" ),
		ROWS_FIELD ( lathe::parting, settle, .least = 0.0, .tip = "Seconds until the line has nearly caught up; 0 keeps up exactly" ),
		ROWS_FIELD ( lathe::parting, stacked, .tip = "Puts the other camera below instead of to the right" ),
		ROWS_FIELD ( lathe::parting, spare, .spare = true ),
		ROWS_FIELD ( lathe::parting, line, .tip = "Kept by the engine: the other camera's share of the window, from 0 for one picture to 0.5 for halves" ),
		ROWS_FIELD ( lathe::parting, held, .tip = "Kept by the engine: whether the line has been placed" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::shake > [ ] = {

		ROWS_FIELD ( lathe::shake, reach, .tip = "The farthest it moves the camera along its own axes, in units" ),
		ROWS_FIELD ( lathe::shake, turn, .tip = "The farthest it turns the camera, in radians; 2D cameras do not turn" ),
		ROWS_FIELD ( lathe::shake, speed, .tip = "How many times a second it changes direction" ),
		ROWS_FIELD ( lathe::shake, fade, .tip = "How much of the amount is lost in a second" ),
		ROWS_FIELD ( lathe::shake, amount, .least = 0.0, .most = 1.0, .tip = "How hard it shakes now; jolts add to it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::kick > [ ] = {

		ROWS_FIELD ( lathe::kick, across, .tip = "How far it moves to the right over its length" ),
		ROWS_FIELD ( lathe::kick, up, .tip = "How far it moves up over its length" ),
		ROWS_FIELD ( lathe::kick, forward, .tip = "How far it moves forward over its length" ),
		ROWS_FIELD ( lathe::kick, tilt, .tip = "How far it looks up over its length; 2D cameras do not turn" ),
		ROWS_FIELD ( lathe::kick, swing, .tip = "How far it looks to the left over its length; 2D cameras do not turn" ),
		ROWS_FIELD ( lathe::kick, roll, .tip = "How far it leans to the left over its length; 2D cameras do not turn" ),
		ROWS_FIELD ( lathe::kick, reach, .tip = "What a level of 1 moves the camera, in units" ),
		ROWS_FIELD ( lathe::kick, turn, .tip = "What a level of 1 turns the camera, in radians" ),
		ROWS_FIELD ( lathe::kick, lasts, .tip = "The length of the curves, in seconds" ),
		ROWS_FIELD ( lathe::kick, strength, .least = 0.0, .most = 1.0, .tip = "How hard it plays now; a jolt sets it and starts the curves" ),
		ROWS_FIELD ( lathe::kick, age, .tip = "Kept by the engine: seconds since it started" ),
		ROWS_FIELD ( lathe::kick, moved, .tip = "Kept by the engine: what was left of the kick before it, fading" ),
		ROWS_FIELD ( lathe::kick, turned, .tip = "Kept by the engine: the turn that was left of the kick before it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::jolt > [ ] = {

		ROWS_FIELD ( lathe::jolt, at ),
		ROWS_FIELD ( lathe::jolt, strength ),
		ROWS_FIELD ( lathe::jolt, radius )

	};

}