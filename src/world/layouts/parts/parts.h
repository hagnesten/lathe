#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::camera_rig_way > [ ] = { "orbit", "trail", "watch", "rail" };

	template < >
	inline constexpr field_row rows_fields < lathe::camera_rig > [ ] = {

		ROWS_FIELD ( lathe::camera_rig, target, .tip = "What it films" ),
		ROWS_FIELD ( lathe::camera_rig, second, .tip = "A second one to keep in view; the camera moves back as they part" ),
		ROWS_FIELD ( lathe::camera_rig, rail, .tip = "For a rail: the entity whose children are its points, in order" ),
		ROWS_FIELD ( lathe::camera_rig, way, .names = rows_names < lathe::camera_rig_way > ( ), .tip = "Circles the target, swings round behind it, stays and turns to it, or rides along a rail" ),
		ROWS_FIELD ( lathe::camera_rig, swing, .tip = "How far it is turned around the target, in radians" ),
		ROWS_FIELD ( lathe::camera_rig, tilt, .tip = "How far it looks up, in radians; below 0 it looks down" ),
		ROWS_FIELD ( lathe::camera_rig, lowest, .least = -1.57, .most = 1.57, .tip = "The lowest tilt a player can look" ),
		ROWS_FIELD ( lathe::camera_rig, highest, .least = -1.57, .most = 1.57, .tip = "The highest tilt a player can look" ),
		ROWS_FIELD ( lathe::camera_rig, distance, .least = 0.0, .tip = "Meters from the target" ),
		ROWS_FIELD ( lathe::camera_rig, nearest, .least = 0.0, .tip = "How near a wall may push it, in meters" ),
		ROWS_FIELD ( lathe::camera_rig, edge, .least = 1.0, .most = 10.0, .tip = "For two targets: the room around them, 1 just fits them in" ),
		ROWS_FIELD ( lathe::camera_rig, settle, .least = 0.0, .tip = "About how many seconds it takes to catch up; 0 is at once" ),
		ROWS_FIELD ( lathe::camera_rig, turning, .least = 0.0, .tip = "About how many seconds a watching camera takes to turn; 0 is at once" ),
		ROWS_FIELD ( lathe::camera_rig, trailing, .least = 0.0, .tip = "About how many seconds a trailing camera takes to swing behind the target" ),
		ROWS_FIELD ( lathe::camera_rig, size, .least = 0.01, .most = 5.0, .tip = "How wide the camera is when it looks for walls, in meters" ),
		ROWS_FIELD ( lathe::camera_rig, about, .tip = "The point it films, from the target's place, in meters" ),
		ROWS_FIELD ( lathe::camera_rig, side, .tip = "Moves the camera over a shoulder: right, up and back, in meters" ),
		ROWS_FIELD ( lathe::camera_rig, layers, .tip = "A mask of the collider layers that keep it out" ),
		ROWS_FIELD ( lathe::camera_rig, walls, .tip = "On lets walls push it nearer" ),
		ROWS_FIELD ( lathe::camera_rig, held ),
		ROWS_FIELD ( lathe::camera_rig, spare, .spare = true ),
		ROWS_FIELD ( lathe::camera_rig, room ),
		ROWS_FIELD ( lathe::camera_rig, along ),
		ROWS_FIELD ( lathe::camera_rig, focus )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::hands_3d > [ ] = {

		ROWS_FIELD ( lathe::hands_3d, field_y, .least = 1.0, .most = 170.0, .tip = "The height of its lens in degrees, whatever the camera's is" ),
		ROWS_FIELD ( lathe::hands_3d, close, .least = 0.01, .most = 1.0, .tip = "How much nearer to the eye it is drawn, at the same size in the picture" ),
		ROWS_FIELD ( lathe::hands_3d, sway, .least = 0.0, .most = 2.0, .tip = "How much it lags behind when the view turns; 0 not at all" ),
		ROWS_FIELD ( lathe::hands_3d, bob, .least = 0.0, .most = 1.0, .tip = "How far it swings with each step, in meters; 0 not at all" ),
		ROWS_FIELD ( lathe::hands_3d, stride, .least = 0.1, .tip = "How many meters one step is" ),
		ROWS_FIELD ( lathe::hands_3d, casts, .tip = "On casts a shadow" ),
		ROWS_FIELD ( lathe::hands_3d, held ),
		ROWS_FIELD ( lathe::hands_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::hands_3d, drag ),
		ROWS_FIELD ( lathe::hands_3d, drag_before ),
		ROWS_FIELD ( lathe::hands_3d, walked ),
		ROWS_FIELD ( lathe::hands_3d, walked_before ),
		ROWS_FIELD ( lathe::hands_3d, going ),
		ROWS_FIELD ( lathe::hands_3d, going_before ),
		ROWS_FIELD ( lathe::hands_3d, was ),
		ROWS_FIELD ( lathe::hands_3d, place )

	};

	template < >
	inline constexpr const char* rows_words < lathe::effect_how > [ ] = { "mark", "add", "times", "flow" };

	template < >
	inline constexpr const char* rows_words < lathe::ability_state > [ ] = { "ready", "begins", "casts", "strikes", "lasts" };

	template < >
	inline constexpr const char* rows_words < lathe::quest_state > [ ] = { "none", "open", "ready", "done", "failed" };

	template < >
	inline constexpr field_row rows_fields < lathe::bag_slot > [ ] = {

		ROWS_FIELD ( lathe::bag_slot, what ),
		ROWS_FIELD ( lathe::bag_slot, count ),
		ROWS_FIELD ( lathe::bag_slot, worn ),
		ROWS_FIELD ( lathe::bag_slot, mark )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::bag > [ ] = {

		ROWS_FIELD ( lathe::bag, size, .least = 0.0, .most = 40.0, .tip = "How many slots it has, up to 40" ),
		ROWS_FIELD ( lathe::bag, held, .tip = "The slot that is in hand, for the game to use" ),
		ROWS_FIELD ( lathe::bag, slots )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::interface_panel > [ ] = {

		ROWS_FIELD ( lathe::interface_panel, size, .least = 0.01, .tip = "How wide and high it is in the world, in meters" ),
		ROWS_FIELD ( lathe::interface_panel, across, .least = 8.0, .most = 4096.0, .tip = "How many pixels wide the page is; more make its text smaller and sharper" ),
		ROWS_FIELD ( lathe::interface_panel, down, .least = 8.0, .most = 4096.0, .tip = "How many pixels high the page is" ),
		ROWS_FIELD ( lathe::interface_panel, curve, .least = -350.0, .most = 350.0, .step = 1.0f, .tip = "How far it bends around whoever stands before it, in degrees; less than 0 bends it away" ),
		ROWS_FIELD ( lathe::interface_panel, reach, .least = 0.0, .tip = "How far from the camera it can be clicked, in meters" ),
		ROWS_FIELD ( lathe::interface_panel, clicks, .tip = "The mouse or the middle of the view can press its buttons" ),
		ROWS_FIELD ( lathe::interface_panel, lit, .tip = "Lamps light it like paper; off glows like a screen" ),
		ROWS_FIELD ( lathe::interface_panel, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::interface_page > [ ] = {

		ROWS_FIELD ( lathe::interface_page, file, .asset = TYPES_ASSET_PAGE, .tip = "The page in the game's folder, such as hud.page" ),
		ROWS_FIELD ( lathe::interface_page, about, .tip = "Whose values it shows; its own entity when empty" ),
		ROWS_FIELD ( lathe::interface_page, order, .tip = "Pages with a higher number lie above the others" ),
		ROWS_FIELD ( lathe::interface_page, on, .tip = "On shows it" ),
		ROWS_FIELD ( lathe::interface_page, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pickup > [ ] = {

		ROWS_FIELD ( lathe::pickup, item, .tip = "The name of the item, as the game's table of items has it" ),
		ROWS_FIELD ( lathe::pickup, count, .least = 0.0, .tip = "How many there are" ),
		ROWS_FIELD ( lathe::pickup, stack, .least = 1.0, .tip = "How many of it fit in one slot of a bag" ),
		ROWS_FIELD ( lathe::pickup, again, .least = 0.0, .tip = "Seconds until it is there again; 0 removes the entity when it was picked up" ),
		ROWS_FIELD ( lathe::pickup, left, .step = 0.1f ),
		ROWS_FIELD ( lathe::pickup, touch, .tip = "On goes into the bag of whoever touches it; off waits for the game" ),
		ROWS_FIELD ( lathe::pickup, spare, .spare = true ),
		ROWS_FIELD ( lathe::pickup, whole, .tip = "How many it holds when it comes back; 0 until some of it was taken" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stat > [ ] = {

		ROWS_FIELD ( lathe::stat, what ),
		ROWS_FIELD ( lathe::stat, now ),
		ROWS_FIELD ( lathe::stat, most ),
		ROWS_FIELD ( lathe::stat, gain ),
		ROWS_FIELD ( lathe::stat, rest ),
		ROWS_FIELD ( lathe::stat, wait, .replicate = TYPES_REPLICATE_OFF )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stats > [ ] = {

		ROWS_FIELD ( lathe::stats, list )

	};

	template < >
	inline constexpr const char* rows_words < lathe::attack_shape > [ ] = { "line", "ball", "arc", "box" };

	template < >
	inline constexpr const char* rows_words < lathe::attack_order > [ ] = { "nearest", "farthest", "front", "least", "most" };

	template < >
	inline constexpr field_row rows_fields < lathe::attack_rule > [ ] = {

		ROWS_FIELD ( lathe::attack_rule, shape, .names = rows_names < lathe::attack_shape > ( ), .tip = "What it reaches: a line, a ball around it, a slice in front of it or a box in front of it" ),
		ROWS_FIELD ( lathe::attack_rule, reach, .least = 0.0, .tip = "How far it reaches; the radius of a ball or a slice" ),
		ROWS_FIELD ( lathe::attack_rule, wide, .least = 0.0, .tip = "Degrees of a slice, or the width of a box" ),
		ROWS_FIELD ( lathe::attack_rule, tall, .least = 0.0, .tip = "The height of a slice or a box in 3D" ),
		ROWS_FIELD ( lathe::attack_rule, ahead, .tip = "How far in front the shape starts" ),
		ROWS_FIELD ( lathe::attack_rule, lift, .tip = "How far above its place a target is aimed at, in 3D" ),
		ROWS_FIELD ( lathe::attack_rule, order, .names = rows_names < lathe::attack_order > ( ), .tip = "Whom it takes first when there are more than most" ),
		ROWS_FIELD ( lathe::attack_rule, most, .least = 0.0, .tip = "How many it hits at most" ),
		ROWS_FIELD ( lathe::attack_rule, layers, .tip = "A mask of the collider layers it hits" ),
		ROWS_FIELD ( lathe::attack_rule, hides, .tip = "A mask of the collider layers one can hide behind; 0 goes through walls" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::effect > [ ] = {

		ROWS_FIELD ( lathe::effect, name ),
		ROWS_FIELD ( lathe::effect, what ),
		ROWS_FIELD ( lathe::effect, how, .names = rows_names < lathe::effect_how > ( ) ),
		ROWS_FIELD ( lathe::effect, amount ),
		ROWS_FIELD ( lathe::effect, left, .step = 0.05f ),
		ROWS_FIELD ( lathe::effect, every ),
		ROWS_FIELD ( lathe::effect, next, .replicate = TYPES_REPLICATE_OFF ),
		ROWS_FIELD ( lathe::effect, count )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::effects > [ ] = {

		ROWS_FIELD ( lathe::effects, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ability > [ ] = {

		ROWS_FIELD ( lathe::ability, what ),
		ROWS_FIELD ( lathe::ability, state, .names = rows_names < lathe::ability_state > ( ) ),
		ROWS_FIELD ( lathe::ability, time, .step = 0.05f ),
		ROWS_FIELD ( lathe::ability, cast ),
		ROWS_FIELD ( lathe::ability, lasts ),
		ROWS_FIELD ( lathe::ability, rest ),
		ROWS_FIELD ( lathe::ability, left, .step = 0.05f ),
		ROWS_FIELD ( lathe::ability, used )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::abilities > [ ] = {

		ROWS_FIELD ( lathe::abilities, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::facts > [ ] = {

		ROWS_FIELD ( lathe::facts, keys ),
		ROWS_FIELD ( lathe::facts, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quest > [ ] = {

		ROWS_FIELD ( lathe::quest, what ),
		ROWS_FIELD ( lathe::quest, state, .names = rows_names < lathe::quest_state > ( ) ),
		ROWS_FIELD ( lathe::quest, left, .step = 0.1f ),
		ROWS_FIELD ( lathe::quest, hands_in ),
		ROWS_FIELD ( lathe::quest, spare, .spare = true ),
		ROWS_FIELD ( lathe::quest, words ),
		ROWS_FIELD ( lathe::quest, goals ),
		ROWS_FIELD ( lathe::quest, counts )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quests > [ ] = {

		ROWS_FIELD ( lathe::quests, own, .tip = "On counts only the words this entity sent itself; off counts everybody's" ),
		ROWS_FIELD ( lathe::quests, spare, .spare = true ),
		ROWS_FIELD ( lathe::quests, shown ),
		ROWS_FIELD ( lathe::quests, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::talk > [ ] = {

		ROWS_FIELD ( lathe::talk, line ),
		ROWS_FIELD ( lathe::talk, word, .replicate = TYPES_REPLICATE_OFF ),
		ROWS_FIELD ( lathe::talk, time, .step = 0.05f ),
		ROWS_FIELD ( lathe::talk, spare, .spare = true ),
		ROWS_FIELD ( lathe::talk, other )

	};

}