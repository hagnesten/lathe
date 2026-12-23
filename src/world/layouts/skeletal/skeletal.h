#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::ik_3d_kind > [ ] = { "two_bone", "aim", "look", "body", "hold" };

	template < >
	inline constexpr const char* rows_words < lathe::tie_3d_kind > [ ] = { "follow", "point", "twist" };

	template < >
	inline constexpr field_row rows_fields < lathe::skeleton_3d > [ ] = {

		ROWS_FIELD ( lathe::skeleton_3d, pose ),
		ROWS_FIELD ( lathe::skeleton_3d, before ),
		ROWS_FIELD ( lathe::skeleton_3d, joints ),
		ROWS_FIELD ( lathe::skeleton_3d, weights ),
		ROWS_FIELD ( lathe::skeleton_3d, moved ),
		ROWS_FIELD ( lathe::skeleton_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animator_3d > [ ] = {

		ROWS_FIELD ( lathe::animator_3d, machine, .asset = TYPES_ASSET_MACHINE, .tip = "A state machine file that picks the clips; empty plays the clip below" ),
		ROWS_FIELD ( lathe::animator_3d, clip ),
		ROWS_FIELD ( lathe::animator_3d, next ),
		ROWS_FIELD ( lathe::animator_3d, time ),
		ROWS_FIELD ( lathe::animator_3d, speed ),
		ROWS_FIELD ( lathe::animator_3d, next_time ),
		ROWS_FIELD ( lathe::animator_3d, fade ),
		ROWS_FIELD ( lathe::animator_3d, faded ),
		ROWS_FIELD ( lathe::animator_3d, loop ),
		ROWS_FIELD ( lathe::animator_3d, playing ),
		ROWS_FIELD ( lathe::animator_3d, root_motion ),
		ROWS_FIELD ( lathe::animator_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::animator_3d, keys ),
		ROWS_FIELD ( lathe::animator_3d, values ),
		ROWS_FIELD ( lathe::animator_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::gesture_3d > [ ] = {

		ROWS_FIELD ( lathe::gesture_3d, gesture, .tip = "The gesture of the character's state machine that plays" ),
		ROWS_FIELD ( lathe::gesture_3d, section, .tip = "The section it starts from" ),
		ROWS_FIELD ( lathe::gesture_3d, next, .tip = "The section that follows the one playing, once" ),
		ROWS_FIELD ( lathe::gesture_3d, speed, .least = 0.0, .tip = "2 plays twice as fast" ),
		ROWS_FIELD ( lathe::gesture_3d, start, .tip = "Starts it on the next tick" ),
		ROWS_FIELD ( lathe::gesture_3d, playing ),
		ROWS_FIELD ( lathe::gesture_3d, ending, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, weight, .tip = "How far in it is, from 0 to 1" ),
		ROWS_FIELD ( lathe::gesture_3d, time, .tip = "Where it is in its clip, in seconds" ),
		ROWS_FIELD ( lathe::gesture_3d, now_gesture, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, now_section, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, left_gesture, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, left_section, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, left_time, .spare = true ),
		ROWS_FIELD ( lathe::gesture_3d, faded, .spare = true )

	};

	template < >
	inline constexpr const char* rows_words < lathe::arrive_3d_turn > [ ] = { "keep", "face", "match" };

	template < >
	inline constexpr field_row rows_fields < lathe::arrive_3d > [ ] = {

		ROWS_FIELD ( lathe::arrive_3d, target, .tip = "The entity a gesture brings the character to; with none, the place is in the world" ),
		ROWS_FIELD ( lathe::arrive_3d, place, .tip = "Where to arrive, in the target's space" ),
		ROWS_FIELD ( lathe::arrive_3d, gap, .least = 0.0, .tip = "Meters it stops short of the place" ),
		ROWS_FIELD ( lathe::arrive_3d, turn, .names = rows_names < lathe::arrive_3d_turn > ( ), .tip = "Keep its direction, face the place, or match the target's direction" ),
		ROWS_FIELD ( lathe::arrive_3d, active, .tip = "Off, gestures move the character as their clips do" ),
		ROWS_FIELD ( lathe::arrive_3d, move, .tip = "Off, it only turns" ),
		ROWS_FIELD ( lathe::arrive_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stepped_3d > [ ] = {

		ROWS_FIELD ( lathe::stepped_3d, rate, .least = 0.0, .most = 240.0, .tip = "New poses a second: 12 is on twos and 8 on threes of a 24 frame film; 0 moves smoothly" ),
		ROWS_FIELD ( lathe::stepped_3d, start, .tip = "Seconds that set this one's steps apart from the others'" ),
		ROWS_FIELD ( lathe::stepped_3d, held ),
		ROWS_FIELD ( lathe::stepped_3d, materials, .tip = "Only the surfaces with these materials of the model are held, by name with ; between them; empty holds all of it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::morph_3d > [ ] = {

		ROWS_FIELD ( lathe::morph_3d, amount, .least = 0.0, .most = 1.0, .tip = "How much of the weights set here is used over the clips' own" ),
		ROWS_FIELD ( lathe::morph_3d, keys ),
		ROWS_FIELD ( lathe::morph_3d, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::animation_event_3d > [ ] = {

		ROWS_FIELD ( lathe::animation_event_3d, who ),
		ROWS_FIELD ( lathe::animation_event_3d, clip ),
		ROWS_FIELD ( lathe::animation_event_3d, key ),
		ROWS_FIELD ( lathe::animation_event_3d, time ),
		ROWS_FIELD ( lathe::animation_event_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ik_3d > [ ] = {

		ROWS_FIELD ( lathe::ik_3d, kind, .names = rows_names < lathe::ik_3d_kind > ( ), .tip = "Two bone bends a limb, aim turns a chain of joints, look turns the joint alone, body reaches with the whole body, hold keeps the joint where the clips have it while the body reaches" ),
		ROWS_FIELD ( lathe::ik_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::ik_3d, joint, .tip = "The joint's name in the model" ),
		ROWS_FIELD ( lathe::ik_3d, target, .tip = "The entity reached for; with none, the offset is a place in the world" ),
		ROWS_FIELD ( lathe::ik_3d, offset ),
		ROWS_FIELD ( lathe::ik_3d, pole, .tip = "For two bone and body, the way the middle joint bends, in the character's space" ),
		ROWS_FIELD ( lathe::ik_3d, axis, .tip = "For aim and look, the direction in the joint's space that points at the target" ),
		ROWS_FIELD ( lathe::ik_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the solution is used" ),
		ROWS_FIELD ( lathe::ik_3d, chain, .least = 1.0, .most = 8.0, .tip = "For aim, how many joints from this one up share the turn" ),
		ROWS_FIELD ( lathe::ik_3d, weights, .least = 0.0, .most = 1.0, .tip = "For aim, each link's share of the turn, from the joint up" ),
		ROWS_FIELD ( lathe::ik_3d, limit, .tip = "For aim and look, the farthest the axis turns, in radians; 0 is no limit. For body, the farthest each joint of the trunk turns; 0 is 0.6, and 0.4 for a shoulder" ),
		ROWS_FIELD ( lathe::ik_3d, order, .tip = "Lower orders are solved first" ),
		ROWS_FIELD ( lathe::ik_3d, padding, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::feet_3d > [ ] = {

		ROWS_FIELD ( lathe::feet_3d, left, .tip = "The left foot joint's name" ),
		ROWS_FIELD ( lathe::feet_3d, right, .tip = "The right foot joint's name" ),
		ROWS_FIELD ( lathe::feet_3d, height, .tip = "How far the ankle is above the sole; 0 takes it from the rest pose" ),
		ROWS_FIELD ( lathe::feet_3d, above, .tip = "How far above the ankle the ray to the ground starts, in meters" ),
		ROWS_FIELD ( lathe::feet_3d, reach, .tip = "How far below the ankle the ray to the ground ends, in meters" ),
		ROWS_FIELD ( lathe::feet_3d, layers, .tip = "A mask of the physics layers the feet stand on" ),
		ROWS_FIELD ( lathe::feet_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the placement is used" ),
		ROWS_FIELD ( lathe::feet_3d, pole, .tip = "The way the knees bend, in the character's space" ),
		ROWS_FIELD ( lathe::feet_3d, hips, .tip = "Lowers the hips when a foot has to reach down" ),
		ROWS_FIELD ( lathe::feet_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pace_3d > [ ] = {

		ROWS_FIELD ( lathe::pace_3d, near, .tip = "Up to this far from the nearest camera it is posed on every tick, in meters" ),
		ROWS_FIELD ( lathe::pace_3d, far, .tip = "From this far on it is posed as seldom as it may be, in meters" ),
		ROWS_FIELD ( lathe::pace_3d, slowest, .least = 1.0, .most = 64.0, .tip = "The most ticks from one pose to the next" ),
		ROWS_FIELD ( lathe::pace_3d, every ),
		ROWS_FIELD ( lathe::pace_3d, since ),
		ROWS_FIELD ( lathe::pace_3d, span ),
		ROWS_FIELD ( lathe::pace_3d, passed ),
		ROWS_FIELD ( lathe::pace_3d, shown )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pace_budget > [ ] = {

		ROWS_FIELD ( lathe::pace_budget, joints, .tip = "The most joints to pose in a tick, counted over all characters; the farthest with a pace_3d wait longer to keep to it. 0 is no limit" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::legs_3d > [ ] = {

		ROWS_FIELD ( lathe::legs_3d, feet, .tip = "The foot joints' names with commas between; empty finds the ends of the legs that rest on the ground" ),
		ROWS_FIELD ( lathe::legs_3d, groups, .least = 1.0, .most = 16.0, .tip = "How many groups of legs take turns: 2 trots, as many as there are legs steps with one at a time" ),
		ROWS_FIELD ( lathe::legs_3d, stride, .tip = "How far a foot may be left behind before it steps, in meters; 0 takes it from the length of the legs" ),
		ROWS_FIELD ( lathe::legs_3d, lift, .tip = "How high a foot is lifted in a step, in meters; 0 takes it from the length of the legs" ),
		ROWS_FIELD ( lathe::legs_3d, time, .tip = "Seconds a step takes; a fast mover takes shorter ones" ),
		ROWS_FIELD ( lathe::legs_3d, above, .tip = "How far above a foot the ray to the ground starts, in meters; 0 takes it from the length of the legs" ),
		ROWS_FIELD ( lathe::legs_3d, reach, .tip = "How far below a foot the ray to the ground ends, in meters; 0 takes it from the length of the legs" ),
		ROWS_FIELD ( lathe::legs_3d, layers, .tip = "A mask of the physics layers the feet stand on" ),
		ROWS_FIELD ( lathe::legs_3d, ride, .least = 0.0, .most = 1.0, .tip = "How much the body goes up and down with the ground under the feet" ),
		ROWS_FIELD ( lathe::legs_3d, tilt, .least = 0.0, .most = 1.0, .tip = "How much the body tilts with the ground under the feet" ),
		ROWS_FIELD ( lathe::legs_3d, settle, .tip = "Seconds the body takes to follow the feet" ),
		ROWS_FIELD ( lathe::legs_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the walk is used over the clips" ),
		ROWS_FIELD ( lathe::legs_3d, pole, .tip = "The way the knees bend, in the character's space; 0 0 0 bends each as it is modeled" ),
		ROWS_FIELD ( lathe::legs_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::tie_3d > [ ] = {

		ROWS_FIELD ( lathe::tie_3d, kind, .names = rows_names < lathe::tie_3d_kind > ( ), .tip = "Follow carries the joint along with its source, point turns it toward its source, twist passes on a share of its source's twist" ),
		ROWS_FIELD ( lathe::tie_3d, order, .tip = "Lower orders are tied first" ),
		ROWS_FIELD ( lathe::tie_3d, joint, .tip = "The joint that is tied, by its name in the model" ),
		ROWS_FIELD ( lathe::tie_3d, source, .tip = "The joint it is tied to: this character's own, or the target's when that is another character" ),
		ROWS_FIELD ( lathe::tie_3d, target, .tip = "The entity it is tied to; with none, the source is a joint of this character", .shown_for = 3 ),
		ROWS_FIELD ( lathe::tie_3d, offset, .tip = "How far from the source, in the source's own directions and scale", .shown_for = 3 ),
		ROWS_FIELD ( lathe::tie_3d, turned, .tip = "How far it is turned from where the tie would put it: yaw, pitch and roll in degrees", .shown_for = 3 ),
		ROWS_FIELD ( lathe::tie_3d, across, .tip = "How much of the source's place it takes along the character's x, y and z; 0 leaves its own", .shown_for = 1 ),
		ROWS_FIELD ( lathe::tie_3d, turn, .tip = "How much of the turn it takes; below 0 a twist goes the other way" ),
		ROWS_FIELD ( lathe::tie_3d, axis, .tip = "The direction in the joint's space that points at the source, or that it twists about", .shown_for = 6 ),
		ROWS_FIELD ( lathe::tie_3d, up, .tip = "The direction in the joint's space kept as upright as it can be; 0 0 0 leaves its roll alone", .shown_for = 2 ),
		ROWS_FIELD ( lathe::tie_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the tie is used" ),
		ROWS_FIELD ( lathe::tie_3d, keep, .tip = "Keeps the place it has beside a joint of its own character in the rest pose; off puts it on the source", .shown_for = 1 ),
		ROWS_FIELD ( lathe::tie_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rig_3d > [ ] = {

		ROWS_FIELD ( lathe::rig_3d, rig, .asset = TYPES_ASSET_RIG, .tip = "The rig file in the game's folder, such as hero.rig" ),
		ROWS_FIELD ( lathe::rig_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the rig is used" ),
		ROWS_FIELD ( lathe::rig_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::rig_3d, keys ),
		ROWS_FIELD ( lathe::rig_3d, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stances_3d > [ ] = {

		ROWS_FIELD ( lathe::stances_3d, stances, .asset = TYPES_ASSET_STANCES, .tip = "The stances file in the game's folder, such as hero.stances" ),
		ROWS_FIELD ( lathe::stances_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of all the stances is used" ),
		ROWS_FIELD ( lathe::stances_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::stances_3d, keys ),
		ROWS_FIELD ( lathe::stances_3d, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::wear_3d > [ ] = {

		ROWS_FIELD ( lathe::wear_3d, keys ),
		ROWS_FIELD ( lathe::wear_3d, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rove_3d > [ ] = {

		ROWS_FIELD ( lathe::rove_3d, rove, .asset = TYPES_ASSET_ROVE, .tip = "The rove file in the game's folder, such as hero.rove" ),
		ROWS_FIELD ( lathe::rove_3d, wanted, .tip = "Which way and how fast the character should go, in meters a second in the world" ),
		ROWS_FIELD ( lathe::rove_3d, waited, .tip = "The seconds since the last search" ),
		ROWS_FIELD ( lathe::rove_3d, cost, .tip = "How far the pose it last chose was from what was asked for" ),
		ROWS_FIELD ( lathe::rove_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::sway_3d > [ ] = {

		ROWS_FIELD ( lathe::sway_3d, joint, .tip = "The topmost joint that sways, with everything below it" ),
		ROWS_FIELD ( lathe::sway_3d, pull, .tip = "How often a second it would swing about its animated place; 0 lets it hang free" ),
		ROWS_FIELD ( lathe::sway_3d, damping, .tip = "How fast the swinging dies down; 1 comes back without swinging past" ),
		ROWS_FIELD ( lathe::sway_3d, air, .least = 0.0, .most = 1.0, .tip = "The share of the damping that comes from still air, so it streams out behind a mover" ),
		ROWS_FIELD ( lathe::sway_3d, gravity, .tip = "How much of gravity pulls on it" ),
		ROWS_FIELD ( lathe::sway_3d, limit, .tip = "The farthest a joint turns from its animated pose, in radians" ),
		ROWS_FIELD ( lathe::sway_3d, weight, .least = 0.0, .most = 1.0, .tip = "How much of the swaying is used" ),
		ROWS_FIELD ( lathe::sway_3d, order, .tip = "Lower orders sway first" ),
		ROWS_FIELD ( lathe::sway_3d, clear, .tip = "Keeps it out of the character's body" ),
		ROWS_FIELD ( lathe::sway_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::sway_3d, state )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ragdoll_3d > [ ] = {

		ROWS_FIELD ( lathe::ragdoll_3d, active, .tip = "Hands the pose to physics" ),
		ROWS_FIELD ( lathe::ragdoll_3d, ragdolled ),
		ROWS_FIELD ( lathe::ragdoll_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::ragdoll_3d, recover, .tip = "Seconds the pose takes to blend back to the animators" ),
		ROWS_FIELD ( lathe::ragdoll_3d, faded ),
		ROWS_FIELD ( lathe::ragdoll_3d, mass, .tip = "Kilograms shared by the ragdoll's bodies" ),
		ROWS_FIELD ( lathe::ragdoll_3d, layer, .least = 0.0, .most = 31.0, .tip = "The physics layer of the ragdoll's bodies" ),
		ROWS_FIELD ( lathe::ragdoll_3d, react, .tip = "How hard hits turn the bones when it is not ragdolled" ),
		ROWS_FIELD ( lathe::ragdoll_3d, stiffness, .tip = "How strongly the bones spring back from a hit" ),
		ROWS_FIELD ( lathe::ragdoll_3d, damping, .tip = "How fast the bones settle after a hit" ),
		ROWS_FIELD ( lathe::ragdoll_3d, description, .asset = TYPES_ASSET_RAGDOLL, .tip = "A ragdoll file; empty makes one from the skeleton" ),
		ROWS_FIELD ( lathe::ragdoll_3d, state ),
		ROWS_FIELD ( lathe::ragdoll_3d, back ),
		ROWS_FIELD ( lathe::ragdoll_3d, reaction ),
		ROWS_FIELD ( lathe::ragdoll_3d, muscle, .least = 0.0, .most = 4.0, .tip = "How strongly the joints keep the animated pose: 0 is limp, 0.2 just holds limbs up, 1 keeps the pose" ),
		ROWS_FIELD ( lathe::ragdoll_3d, carry, .least = 0.0, .most = 4.0, .tip = "How strongly the hips are held where the animation has them: 0 falls, 1 stands and walks" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::hit_3d > [ ] = {

		ROWS_FIELD ( lathe::hit_3d, who ),
		ROWS_FIELD ( lathe::hit_3d, point ),
		ROWS_FIELD ( lathe::hit_3d, impulse )

	};

}