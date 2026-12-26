#pragma once

#include "world/layouts/rows/rows.h"
#include "world/layouts/own/own.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::body_kind > [ ] = { "dynamic", "kinematic", "static" };

	template < >
	inline constexpr const char* rows_words < lathe::collider_shape > [ ] = { "box", "sphere", "capsule", "cylinder", "cone", "model", "wrap", "pieces", "heights" };

	template < >
	inline constexpr const char* rows_words < lathe::collider_2d_shape > [ ] = { "box", "circle", "capsule", "outline" };

	template < >
	inline constexpr const char* rows_words < lathe::collision_kind > [ ] = { "begin", "end" };

	template < >
	inline constexpr const char* rows_words < lathe::joint_kind > [ ] = { "fixed", "hinge", "slider", "ball", "distance", "spring", "cone", "pull", "gear", "wheel", "per_axis" };

	template < >
	inline constexpr const char* rows_words < lathe::joint_2d_kind > [ ] = { "fixed", "pin", "slider", "distance", "spring", "gear", "wheel", "pull", "rub", "follow" };

	template < >
	inline constexpr const char* rows_words < lathe::walker_moment > [ ] = { "left", "jumped", "landed", "bumped", "swim_began", "swim_ended", "climb_began", "climb_ended" };

	template < >
	inline constexpr const char* rows_words < lathe::vehicle_kind > [ ] = { "wheels", "tracks", "hover" };

	template < >
	inline constexpr const char* rows_words < lathe::vehicle_split > [ ] = { "open", "limited", "locked" };

	template < >
	inline constexpr const char* rows_words < lathe::cloth_hold > [ ] = { "loose", "top", "corners", "side", "round" };

	template < >
	inline constexpr const char* rows_words < lathe::break_hold > [ ] = { "loose", "bottom", "top", "sides", "round" };

	template < >
	inline constexpr const char* rows_words < lathe::carve_form > [ ] = { "ball", "box", "capsule" };

	template < >
	inline constexpr const char* rows_words < lathe::broken_shape > [ ] = { "cube", "sphere", "cylinder", "cone", "model" };

	template < >
	inline constexpr const char* rows_words < lathe::take_after > [ ] = { "stay", "again", "return", "let_go" };

	template < >
	inline constexpr const char* rows_words < lathe::taken_kind > [ ] = { "body", "piece", "soft" };

	template < >
	inline constexpr const char* rows_words < lathe::soft_shape > [ ] = { "ball", "box", "model" };

	template < >
	inline constexpr const char* rows_words < lathe::enclosure_gravity > [ ] = { "around", "own" };

	template < >
	inline constexpr const char* rows_words < lathe::zone_kind > [ ] = { "push", "draw", "water", "climb" };

	template < >
	inline constexpr const char* rows_words < lathe::zone_fade > [ ] = { "none", "distance", "square" };

	template < >
	inline constexpr const char* rows_words < lathe::axis_hold > [ ] = { "loose", "ranged", "held" };

	template < >
	inline constexpr field_row rows_fields < lathe::rigid_body_3d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_3d, kind, .names = rows_names < lathe::body_kind > ( ), .tip = "Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves" ),
		ROWS_FIELD ( lathe::rigid_body_3d, mass, .tip = "Kilograms" ),
		ROWS_FIELD ( lathe::rigid_body_3d, linear_damping, .tip = "How fast moving dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_damping, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, gravity_scale, .tip = "0 floats, 2 falls twice as hard" ),
		ROWS_FIELD ( lathe::rigid_body_3d, velocity, .tip = "Meters a second" ),
		ROWS_FIELD ( lathe::rigid_body_3d, angular_velocity, .tip = "Radians a second about each axis" ),
		ROWS_FIELD ( lathe::rigid_body_3d, sleep_time, .tip = "How long the body has been still, in seconds" ),
		ROWS_FIELD ( lathe::rigid_body_3d, can_sleep, .tip = "Off keeps the body awake" ),
		ROWS_FIELD ( lathe::rigid_body_3d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_3d, lock_rotation, .tip = "Keeps the body from turning, as for a character" ),
		ROWS_FIELD ( lathe::rigid_body_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_3d > [ ] = {

		ROWS_FIELD ( lathe::collider_3d, shape, .names = rows_names < lathe::collider_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_3d, size, .tip = "A box's full size, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, radius, .tip = "A sphere's, capsule's, cylinder's or cone's radius, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, height, .tip = "The full height of a capsule, cylinder or cone, in meters" ),
		ROWS_FIELD ( lathe::collider_3d, center, .tip = "Where the shape sits from the entity's origin" ),
		ROWS_FIELD ( lathe::collider_3d, friction, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::collider_3d, bounce, .tip = "Two colliders bounce with the larger bounce" ),
		ROWS_FIELD ( lathe::collider_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::collider_3d, sensor, .tip = "Reports what enters and leaves it and pushes nothing" ),
		ROWS_FIELD ( lathe::collider_3d, part, .tip = "Belongs to the body above it in the hierarchy" ),
		ROWS_FIELD ( lathe::collider_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::collider_3d, pieces, .least = 1.0, .most = 64.0, .tip = "The most pieces the model is split into" ),
		ROWS_FIELD ( lathe::collider_3d, slack, .least = 0.0, .most = 1.0, .tip = "How deep a hollow may be filled, as a share of the model's longest side" ),
		ROWS_FIELD ( lathe::collider_3d, surface, .tip = "What it is made of, such as steel; queries give it" ),
		ROWS_FIELD ( lathe::collider_3d, model, .tip = "The file a model, wrap or pieces shape is made from; empty takes the entity's own" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::heights_3d > [ ] = {

		ROWS_FIELD ( lathe::heights_3d, picture, .asset = TYPES_ASSET_GROUND, .tip = "A picture, or a height file such as .r16, .hgt or .asc. Black is the lowest ground, white the highest; the top of the picture is toward -z, and where it is clear there is a hole" ),
		ROWS_FIELD ( lathe::heights_3d, size, .tip = "How wide it is, how high white stands above black, and how deep it is, in meters" ),
		ROWS_FIELD ( lathe::heights_3d, shown, .tip = "Draws the ground, in the entity's material; off when a model shows it" ),
		ROWS_FIELD ( lathe::heights_3d, shadows, .tip = "The drawn ground throws shadows" ),
		ROWS_FIELD ( lathe::heights_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rigid_body_2d > [ ] = {

		ROWS_FIELD ( lathe::rigid_body_2d, kind, .names = rows_names < lathe::body_kind > ( ), .tip = "Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves" ),
		ROWS_FIELD ( lathe::rigid_body_2d, mass, .tip = "Kilograms" ),
		ROWS_FIELD ( lathe::rigid_body_2d, linear_damping, .tip = "How fast moving dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_damping, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, gravity_scale, .tip = "0 floats, 2 falls twice as hard" ),
		ROWS_FIELD ( lathe::rigid_body_2d, velocity, .tip = "Units a second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, angular_velocity, .tip = "Radians a second" ),
		ROWS_FIELD ( lathe::rigid_body_2d, sleep_time, .tip = "How long the body has been still, in seconds" ),
		ROWS_FIELD ( lathe::rigid_body_2d, can_sleep, .tip = "Off keeps the body awake" ),
		ROWS_FIELD ( lathe::rigid_body_2d, asleep ),
		ROWS_FIELD ( lathe::rigid_body_2d, lock_rotation, .tip = "Keeps the body from turning, as for a character" ),
		ROWS_FIELD ( lathe::rigid_body_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::outline_2d > [ ] = {

		ROWS_FIELD ( lathe::outline_2d, points, .tip = "The corners, in the entity's frame" ),
		ROWS_FIELD ( lathe::outline_2d, count, .least = 2.0, .most = 32.0, .tip = "How many of the points are used" ),
		ROWS_FIELD ( lathe::outline_2d, closed, .tip = "Joins the last point to the first and fills the inside; off for a line of ground, which holds what is on its left as it is drawn" ),
		ROWS_FIELD ( lathe::outline_2d, round, .tip = "Bends the sides into a smooth curve through the points" ),
		ROWS_FIELD ( lathe::outline_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collider_2d > [ ] = {

		ROWS_FIELD ( lathe::collider_2d, shape, .names = rows_names < lathe::collider_2d_shape > ( ) ),
		ROWS_FIELD ( lathe::collider_2d, size, .tip = "A box's full size, in units" ),
		ROWS_FIELD ( lathe::collider_2d, radius, .tip = "A circle's or capsule's radius, in units" ),
		ROWS_FIELD ( lathe::collider_2d, height, .tip = "The full height of a capsule, in units" ),
		ROWS_FIELD ( lathe::collider_2d, center, .tip = "Where the shape sits from the entity's origin" ),
		ROWS_FIELD ( lathe::collider_2d, friction, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::collider_2d, bounce, .tip = "Two colliders bounce with the larger bounce" ),
		ROWS_FIELD ( lathe::collider_2d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::collider_2d, sensor, .tip = "Reports what enters and leaves it and pushes nothing" ),
		ROWS_FIELD ( lathe::collider_2d, part, .tip = "Belongs to the body above it in the hierarchy" ),
		ROWS_FIELD ( lathe::collider_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::collider_2d, surface, .tip = "What it is made of, such as steel; queries give it" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collision_3d > [ ] = {

		ROWS_FIELD ( lathe::collision_3d, a ),
		ROWS_FIELD ( lathe::collision_3d, b ),
		ROWS_FIELD ( lathe::collision_3d, point ),
		ROWS_FIELD ( lathe::collision_3d, normal ),
		ROWS_FIELD ( lathe::collision_3d, speed ),
		ROWS_FIELD ( lathe::collision_3d, sliding ),
		ROWS_FIELD ( lathe::collision_3d, kind, .names = rows_names < lathe::collision_kind > ( ) ),
		ROWS_FIELD ( lathe::collision_3d, sensor ),
		ROWS_FIELD ( lathe::collision_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::collision_2d > [ ] = {

		ROWS_FIELD ( lathe::collision_2d, a ),
		ROWS_FIELD ( lathe::collision_2d, b ),
		ROWS_FIELD ( lathe::collision_2d, point ),
		ROWS_FIELD ( lathe::collision_2d, normal ),
		ROWS_FIELD ( lathe::collision_2d, speed ),
		ROWS_FIELD ( lathe::collision_2d, sliding ),
		ROWS_FIELD ( lathe::collision_2d, kind, .names = rows_names < lathe::collision_kind > ( ) ),
		ROWS_FIELD ( lathe::collision_2d, sensor ),
		ROWS_FIELD ( lathe::collision_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_3d, body, .tip = "The body it holds; none for the entity it is on" ),
		ROWS_FIELD ( lathe::joint_3d, to, .tip = "The body it is joined to; none for the world" ),
		ROWS_FIELD ( lathe::joint_3d, kind, .names = rows_names < lathe::joint_kind > ( ), .tip = "What it leaves free" ),
		ROWS_FIELD ( lathe::joint_3d, anchor, .tip = "Where the two meet, in the frame of the entity the joint is on" ),
		ROWS_FIELD ( lathe::joint_3d, axis, .tip = "The joint's axis, in the frame of its entity" ),
		ROWS_FIELD ( lathe::joint_3d, side, .tip = "The direction its angles are measured from" ),
		ROWS_FIELD ( lathe::joint_3d, far_end, .tip = "The other end of a distance, spring or pull, in the frame of the other body or in the world" ),
		ROWS_FIELD ( lathe::joint_3d, collide, .tip = "The two bodies still collide with each other" ),
		ROWS_FIELD ( lathe::joint_3d, limited, .tip = "Keeps the free motion between lower and upper" ),
		ROWS_FIELD ( lathe::joint_3d, motor, .tip = "Drives the free motion" ),
		ROWS_FIELD ( lathe::joint_3d, broken, .tip = "Set when it breaks; turn it off to join the bodies again where they are" ),
		ROWS_FIELD ( lathe::joint_3d, exact, .tip = "Solves it together with the exact joints it is linked to, so long chains and heavy loads neither stretch nor sag" ),
		ROWS_FIELD ( lathe::joint_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::joint_3d, lower, .tip = "The least it may go: degrees for turning, meters for moving" ),
		ROWS_FIELD ( lathe::joint_3d, upper, .tip = "The most it may go: degrees for turning, meters for moving" ),
		ROWS_FIELD ( lathe::joint_3d, swing, .tip = "How far a cone tips about side and across it, in degrees" ),
		ROWS_FIELD ( lathe::joint_3d, motor_speed, .tip = "Degrees or meters a second" ),
		ROWS_FIELD ( lathe::joint_3d, motor_strength, .tip = "The most the motor pushes, in newton meters or newtons" ),
		ROWS_FIELD ( lathe::joint_3d, length, .tip = "The length a distance or spring holds; -1 for the length it is made with" ),
		ROWS_FIELD ( lathe::joint_3d, hertz, .tip = "How stiff a spring, pull or wheel is" ),
		ROWS_FIELD ( lathe::joint_3d, damping, .tip = "How fast a spring settles; 1 without swinging past" ),
		ROWS_FIELD ( lathe::joint_3d, teeth, .tip = "The teeth of a gear's two wheels" ),
		ROWS_FIELD ( lathe::joint_3d, strength, .tip = "The force that breaks it, in newtons; 0 never breaks" ),
		ROWS_FIELD ( lathe::joint_3d, turn_strength, .tip = "The torque that breaks it, in newton meters; 0 never breaks" ),
		ROWS_FIELD ( lathe::joint_3d, force, .tip = "The force it carries, in newtons" ),
		ROWS_FIELD ( lathe::joint_3d, torque, .tip = "The torque it carries, in newton meters" ),
		ROWS_FIELD ( lathe::joint_3d, moved, .tip = "How far it has turned in degrees, or slid or stretched" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_2d > [ ] = {

		ROWS_FIELD ( lathe::joint_2d, body, .tip = "The body it holds; none for the entity it is on" ),
		ROWS_FIELD ( lathe::joint_2d, to, .tip = "The body it is joined to; none for the world" ),
		ROWS_FIELD ( lathe::joint_2d, kind, .names = rows_names < lathe::joint_2d_kind > ( ), .tip = "What it leaves free" ),
		ROWS_FIELD ( lathe::joint_2d, anchor, .tip = "Where the two meet, in the frame of the entity the joint is on" ),
		ROWS_FIELD ( lathe::joint_2d, axis, .tip = "The direction a slider moves or a wheel's spring works" ),
		ROWS_FIELD ( lathe::joint_2d, far_end, .tip = "The other end of a distance, spring, pull or follow, in the frame of the other body or in the world" ),
		ROWS_FIELD ( lathe::joint_2d, collide, .tip = "The two bodies still collide with each other" ),
		ROWS_FIELD ( lathe::joint_2d, limited, .tip = "Keeps the free motion between lower and upper" ),
		ROWS_FIELD ( lathe::joint_2d, motor, .tip = "Drives the free motion" ),
		ROWS_FIELD ( lathe::joint_2d, broken, .tip = "Set when it breaks; turn it off to join the bodies again where they are" ),
		ROWS_FIELD ( lathe::joint_2d, exact, .tip = "Solves it together with the exact joints it is linked to, so long chains and heavy loads neither stretch nor sag" ),
		ROWS_FIELD ( lathe::joint_2d, spare, .spare = true ),
		ROWS_FIELD ( lathe::joint_2d, lower, .tip = "The least it may go: degrees for turning, units for moving" ),
		ROWS_FIELD ( lathe::joint_2d, upper, .tip = "The most it may go: degrees for turning, units for moving" ),
		ROWS_FIELD ( lathe::joint_2d, motor_speed, .tip = "Degrees or units a second" ),
		ROWS_FIELD ( lathe::joint_2d, motor_strength, .tip = "The most the motor pushes, in newton meters or newtons; for pull, rub and follow, the most they pull with in newtons" ),
		ROWS_FIELD ( lathe::joint_2d, length, .tip = "The length a distance or spring holds; -1 for the length it is made with" ),
		ROWS_FIELD ( lathe::joint_2d, hertz, .tip = "How stiff a spring, pull, follow or wheel is" ),
		ROWS_FIELD ( lathe::joint_2d, damping, .tip = "How fast a spring settles; 1 without swinging past" ),
		ROWS_FIELD ( lathe::joint_2d, teeth, .tip = "The teeth of a gear's two wheels" ),
		ROWS_FIELD ( lathe::joint_2d, strength, .tip = "The force that breaks it, in newtons; 0 never breaks" ),
		ROWS_FIELD ( lathe::joint_2d, turn_strength, .tip = "The torque that breaks it, in newton meters; 0 never breaks" ),
		ROWS_FIELD ( lathe::joint_2d, angle, .tip = "For follow, the angle it is turned to, in degrees from the other body or the world" ),
		ROWS_FIELD ( lathe::joint_2d, turn_most, .tip = "The most a rub or follow turns with, in newton meters; 0 leaves turning free" ),
		ROWS_FIELD ( lathe::joint_2d, force, .tip = "The force it carries, in newtons" ),
		ROWS_FIELD ( lathe::joint_2d, torque, .tip = "The torque it carries, in newton meters" ),
		ROWS_FIELD ( lathe::joint_2d, moved, .tip = "How far it has turned in degrees, or slid or stretched" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_axes_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_axes_3d, move_side, .names = rows_names < lathe::axis_hold > ( ), .tip = "Moving along side" ),
		ROWS_FIELD ( lathe::joint_axes_3d, move_across, .names = rows_names < lathe::axis_hold > ( ), .tip = "Moving across side and the axis" ),
		ROWS_FIELD ( lathe::joint_axes_3d, move_along, .names = rows_names < lathe::axis_hold > ( ), .tip = "Moving along the axis" ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_side, .names = rows_names < lathe::axis_hold > ( ), .tip = "Turning about side" ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_across, .names = rows_names < lathe::axis_hold > ( ), .tip = "Turning across side and the axis" ),
		ROWS_FIELD ( lathe::joint_axes_3d, turn_along, .names = rows_names < lathe::axis_hold > ( ), .tip = "Turning about the axis" ),
		ROWS_FIELD ( lathe::joint_axes_3d, lower, .tip = "The least a ranged move may go, in meters" ),
		ROWS_FIELD ( lathe::joint_axes_3d, upper, .tip = "The most a ranged move may go, in meters" ),
		ROWS_FIELD ( lathe::joint_axes_3d, target, .tip = "Where the springs draw to, in meters" ),
		ROWS_FIELD ( lathe::joint_axes_3d, hertz, .tip = "How stiff the spring of each move is; 0 for none" ),
		ROWS_FIELD ( lathe::joint_axes_3d, damping, .tip = "How fast each spring settles; 1 without swinging past" ),
		ROWS_FIELD ( lathe::joint_axes_3d, strength, .tip = "The most each spring pushes, in newtons; 0 for no limit" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_pose_3d > [ ] = {

		ROWS_FIELD ( lathe::joint_pose_3d, target, .tip = "The turn to hold, from where the joint was made" ),
		ROWS_FIELD ( lathe::joint_pose_3d, spin, .tip = "How fast the target itself turns, in radians a second" ),
		ROWS_FIELD ( lathe::joint_pose_3d, hertz, .tip = "How stiffly it holds" ),
		ROWS_FIELD ( lathe::joint_pose_3d, damping, .tip = "How fast it settles; 1 without swinging past" ),
		ROWS_FIELD ( lathe::joint_pose_3d, strength, .tip = "The most it turns with, in newton meters; 0 for no limit" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::servo > [ ] = {

		ROWS_FIELD ( lathe::servo, target, .tip = "Where to hold the joint: degrees for a hinge, meters or units for a slider" ),
		ROWS_FIELD ( lathe::servo, speed, .least = 0.0, .tip = "How fast it goes there, in degrees or meters a second; 0 for at once" ),
		ROWS_FIELD ( lathe::servo, hertz, .least = 0.0, .tip = "How stiffly it holds, whatever weight hangs on it" ),
		ROWS_FIELD ( lathe::servo, damping, .least = 0.0, .tip = "How fast it settles; 1 without swinging past" ),
		ROWS_FIELD ( lathe::servo, strength, .least = 0.0, .tip = "The most it pushes, in newton meters or newtons; 0 for no limit" ),
		ROWS_FIELD ( lathe::servo, lift, .tip = "Carries the weight beyond the joint, so it does not sag" ),
		ROWS_FIELD ( lathe::servo, started, .tip = "Set once it has begun from where the joint was" ),
		ROWS_FIELD ( lathe::servo, spare, .spare = true ),
		ROWS_FIELD ( lathe::servo, goal, .tip = "Where it is holding the joint now, on its way to target" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::servo_reach > [ ] = {

		ROWS_FIELD ( lathe::servo_reach, to, .tip = "The entity to reach for; none for a place in the world" ),
		ROWS_FIELD ( lathe::servo_reach, goal, .tip = "The place to reach, in the frame of the entity it reaches for or in the world" ),
		ROWS_FIELD ( lathe::servo_reach, tip, .tip = "The point of this part that should get there" ),
		ROWS_FIELD ( lathe::servo_reach, on, .tip = "Sets the targets of the servos between this part and the first one that is fixed" ),
		ROWS_FIELD ( lathe::servo_reach, turns, .tip = "Also turns this part as the entity it reaches for is turned" ),
		ROWS_FIELD ( lathe::servo_reach, spare, .spare = true ),
		ROWS_FIELD ( lathe::servo_reach, left, .tip = "How far the tip is from its goal, in meters or units" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::breakable_3d > [ ] = {

		ROWS_FIELD ( lathe::breakable_3d, pieces, .least = 2.0, .most = 256.0, .tip = "The pieces it can break into" ),
		ROWS_FIELD ( lathe::breakable_3d, seed, .tip = "Another number breaks it another way" ),
		ROWS_FIELD ( lathe::breakable_3d, crowd, .least = 0.0, .most = 1.0, .tip = "How much the pieces crowd around the first hit, as in glass: 0 cuts it beforehand, anything more when it is hit" ),
		ROWS_FIELD ( lathe::breakable_3d, strength, .least = 0.0, .tip = "The hit it withstands, in newton seconds: 10 kg at 5 m/s hit with 50" ),
		ROWS_FIELD ( lathe::breakable_3d, reach, .least = 0.001, .tip = "How far from a hit, in meters, half of it arrives; harder hits break more off" ),
		ROWS_FIELD ( lathe::breakable_3d, hold, .names = rows_names < lathe::break_hold > ( ), .tip = "Where a static thing is fixed; pieces no longer joined to it there fall" ),
		ROWS_FIELD ( lathe::breakable_3d, density, .least = 0.001, .tip = "What the pieces of a static thing weigh, in kilograms a cubic meter; a moving one shares out its mass" ),
		ROWS_FIELD ( lathe::breakable_3d, keep, .least = 0.0, .tip = "Seconds until loose pieces shrink away; 0 keeps them" ),
		ROWS_FIELD ( lathe::breakable_3d, inside_color, .color = true, .tip = "The color of the broken sides" ),
		ROWS_FIELD ( lathe::breakable_3d, inside, .asset = TYPES_ASSET_PICTURE, .tip = "The picture on the broken sides, a meter wide" ),
		ROWS_FIELD ( lathe::breakable_3d, cuts, .tip = "How it was cut in the Cuts view, one cut after another; with any, pieces, seed and crowd are not used" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::broken_3d > [ ] = {

		ROWS_FIELD ( lathe::broken_3d, since, .tip = "The tick it came loose at; 0 while it is held" ),
		ROWS_FIELD ( lathe::broken_3d, model, .asset = TYPES_ASSET_MODEL ),
		ROWS_FIELD ( lathe::broken_3d, shape, .names = rows_names < lathe::broken_shape > ( ), .tip = "What it was before it broke" ),
		ROWS_FIELD ( lathe::broken_3d, color, .color = true ),
		ROWS_FIELD ( lathe::broken_3d, metal ),
		ROWS_FIELD ( lathe::broken_3d, rough ),
		ROWS_FIELD ( lathe::broken_3d, hit, .tip = "Where it was first hit, from the middle of what broke" ),
		ROWS_FIELD ( lathe::broken_3d, middle, .tip = "Where this part sits in what broke" ),
		ROWS_FIELD ( lathe::broken_3d, held, .tip = "Its pieces, a bit each" ),
		ROWS_FIELD ( lathe::broken_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::broken_3d, from, .tip = "What it came off, when it is a part of its own" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::break_3d > [ ] = {

		ROWS_FIELD ( lathe::break_3d, whole ),
		ROWS_FIELD ( lathe::break_3d, by ),
		ROWS_FIELD ( lathe::break_3d, point ),
		ROWS_FIELD ( lathe::break_3d, impulse ),
		ROWS_FIELD ( lathe::break_3d, loose ),
		ROWS_FIELD ( lathe::break_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::voxels_3d > [ ] = {

		ROWS_FIELD ( lathe::voxels_3d, kinds, .asset = TYPES_ASSET_CELLS, .tip = "A .cells file that says what the cells can be made of; empty uses the engine's own kinds" ),
		ROWS_FIELD ( lathe::voxels_3d, start, .tip = "Kept by the editor: the cells it starts with; none fills it with one kind" ),
		ROWS_FIELD ( lathe::voxels_3d, cells, .replicate = TYPES_REPLICATE_OFF, .tip = "Kept by the engine: the cells as they are now" ),
		ROWS_FIELD ( lathe::voxels_3d, size, .least = 0.001, .tip = "How large it is, in meters, around its middle" ),
		ROWS_FIELD ( lathe::voxels_3d, cell, .least = 0.001, .tip = "How wide a cell is, in meters; at most 1024 fit along a side" ),
		ROWS_FIELD ( lathe::voxels_3d, kind, .least = 0.0, .most = 255.0, .tip = "The kind it is filled with, counted from 1 in the order of the kinds; 0 leaves it empty" ),
		ROWS_FIELD ( lathe::voxels_3d, hold, .names = rows_names < lathe::break_hold > ( ), .tip = "Where a still one is fixed; cells no longer joined to it there fall" ),
		ROWS_FIELD ( lathe::voxels_3d, keep, .least = 1.0, .tip = "The fewest cells a loose piece needs to fall as a body; smaller ones are gone at once" ),
		ROWS_FIELD ( lathe::voxels_3d, most, .least = 0.0, .tip = "The most loose pieces of it at a time; the ones that have been loose longest go first" ),
		ROWS_FIELD ( lathe::voxels_3d, since, .tip = "Kept by the engine: the tick it came loose at; 0 for a whole one" ),
		ROWS_FIELD ( lathe::voxels_3d, from, .tip = "Kept by the engine: the volume it came off" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::carve_3d > [ ] = {

		ROWS_FIELD ( lathe::carve_3d, into, .tip = "The volume to cut; none cuts every one it reaches" ),
		ROWS_FIELD ( lathe::carve_3d, at, .tip = "The middle of the cut in the world, or one end of a capsule" ),
		ROWS_FIELD ( lathe::carve_3d, to, .tip = "The other end of a capsule" ),
		ROWS_FIELD ( lathe::carve_3d, turn, .tip = "How a box is turned" ),
		ROWS_FIELD ( lathe::carve_3d, half, .tip = "Half the size of a box, in meters" ),
		ROWS_FIELD ( lathe::carve_3d, radius, .tip = "The radius of a ball or capsule, in meters" ),
		ROWS_FIELD ( lathe::carve_3d, shape, .names = rows_names < lathe::carve_form > ( ), .tip = "What is cut out" ),
		ROWS_FIELD ( lathe::carve_3d, power, .tip = "How hard it cuts, in newton seconds, falling to nothing at the rim of a ball or capsule; cells stronger than that stay. 0 cuts them all" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::fill_3d > [ ] = {

		ROWS_FIELD ( lathe::fill_3d, into, .tip = "The volume to fill; none fills every one it reaches" ),
		ROWS_FIELD ( lathe::fill_3d, at, .tip = "The middle of the filling in the world, or one end of a capsule" ),
		ROWS_FIELD ( lathe::fill_3d, to, .tip = "The other end of a capsule" ),
		ROWS_FIELD ( lathe::fill_3d, turn, .tip = "How a box is turned" ),
		ROWS_FIELD ( lathe::fill_3d, half, .tip = "Half the size of a box, in meters" ),
		ROWS_FIELD ( lathe::fill_3d, radius, .tip = "The radius of a ball or capsule, in meters" ),
		ROWS_FIELD ( lathe::fill_3d, shape, .names = rows_names < lathe::carve_form > ( ), .tip = "What is filled" ),
		ROWS_FIELD ( lathe::fill_3d, kind, .tip = "The kind its cells become, counted from 1" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::carved_3d > [ ] = {

		ROWS_FIELD ( lathe::carved_3d, from, .tip = "The volume that lost cells" ),
		ROWS_FIELD ( lathe::carved_3d, middle, .tip = "The middle of the cells that are gone, in the world" ),
		ROWS_FIELD ( lathe::carved_3d, cells, .tip = "How many cells are gone, without those of loose pieces" ),
		ROWS_FIELD ( lathe::carved_3d, loose, .tip = "How many pieces came loose as bodies" ),
		ROWS_FIELD ( lathe::carved_3d, weight, .tip = "What the cells that are gone weighed, in kilograms" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::take_3d > [ ] = {

		ROWS_FIELD ( lathe::take_3d, take, .asset = TYPES_ASSET_TAKE, .tip = "A recording of this entity and what is below it" ),
		ROWS_FIELD ( lathe::take_3d, start, .least = 0.0, .tip = "Where in the take it begins, in seconds" ),
		ROWS_FIELD ( lathe::take_3d, end, .least = 0.0, .tip = "Where it ends, in seconds; 0 plays to the end of the take" ),
		ROWS_FIELD ( lathe::take_3d, speed, .tip = "1 is as it was recorded, 0.5 half as fast, -1 backward" ),
		ROWS_FIELD ( lathe::take_3d, after, .names = rows_names < lathe::take_after > ( ), .tip = "At its end: stays as it is, plays again, returns the way it came, or is let go to the physics" ),
		ROWS_FIELD ( lathe::take_3d, at, .tip = "Where in the take it is, in seconds" ),
		ROWS_FIELD ( lathe::take_3d, playing ),
		ROWS_FIELD ( lathe::take_3d, begun, .tip = "Set once it plays; clear it to play from the beginning" ),
		ROWS_FIELD ( lathe::take_3d, back, .tip = "On its way back" ),
		ROWS_FIELD ( lathe::take_3d, jumped, .tip = "It began again in this tick" ),
		ROWS_FIELD ( lathe::take_3d, place, .tip = "Where it stood when it began" ),
		ROWS_FIELD ( lathe::take_3d, turn )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::taken_3d > [ ] = {

		ROWS_FIELD ( lathe::taken_3d, by, .tip = "The take that moves it" ),
		ROWS_FIELD ( lathe::taken_3d, track ),
		ROWS_FIELD ( lathe::taken_3d, kind, .names = rows_names < lathe::taken_kind > ( ) )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::take_event > [ ] = {

		ROWS_FIELD ( lathe::take_event, one, .tip = "The take that came to its end" ),
		ROWS_FIELD ( lathe::take_event, at ),
		ROWS_FIELD ( lathe::take_event, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::joint_break > [ ] = {

		ROWS_FIELD ( lathe::joint_break, joint ),
		ROWS_FIELD ( lathe::joint_break, force ),
		ROWS_FIELD ( lathe::joint_break, torque )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rope_3d > [ ] = {

		ROWS_FIELD ( lathe::rope_3d, to, .tip = "What its far end is tied to; none leaves that end free" ),
		ROWS_FIELD ( lathe::rope_3d, along, .tip = "An entity with a path_3d it is laid along when it first appears, from its start over every point; none lets it hang" ),
		ROWS_FIELD ( lathe::rope_3d, start, .tip = "Where it is tied, in the frame of its own entity" ),
		ROWS_FIELD ( lathe::rope_3d, end, .tip = "Where its far end is tied, in the frame of the other entity" ),
		ROWS_FIELD ( lathe::rope_3d, color, .color = true ),
		ROWS_FIELD ( lathe::rope_3d, length, .tip = "Its full length, in meters; -1 for the distance it starts with. Change it to reel the rope in or out" ),
		ROWS_FIELD ( lathe::rope_3d, pieces, .least = 1.0, .most = 256.0, .tip = "How many straight pieces it bends between; changing it lays the rope again" ),
		ROWS_FIELD ( lathe::rope_3d, radius, .least = 0.001, .tip = "Half its thickness, in meters" ),
		ROWS_FIELD ( lathe::rope_3d, mass, .least = 0.001, .tip = "What the whole rope weighs, in kilograms" ),
		ROWS_FIELD ( lathe::rope_3d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::rope_3d, bend, .least = 0.0, .tip = "How hard it is to bend, in newton square meters; 0 for a limp rope, 10 for a steel cable a centimeter thick" ),
		ROWS_FIELD ( lathe::rope_3d, damping, .least = 0.0, .tip = "The share of its speed it loses each second" ),
		ROWS_FIELD ( lathe::rope_3d, strength, .least = 0.0, .tip = "The pull that snaps it where it is tightest, in newtons; 0 never snaps" ),
		ROWS_FIELD ( lathe::rope_3d, cut_at, .least = -1.0, .most = 1.0, .tip = "Cuts it this far along, from 0 at the start to 1 at the end; -1 leaves it whole" ),
		ROWS_FIELD ( lathe::rope_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::rope_3d, force, .tip = "The pull it carries where it is tightest, in newtons" ),
		ROWS_FIELD ( lathe::rope_3d, collide, .tip = "Rests on and wraps around other bodies, except the two it is tied to" ),
		ROWS_FIELD ( lathe::rope_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::rope_2d > [ ] = {

		ROWS_FIELD ( lathe::rope_2d, to, .tip = "What its far end is tied to; none leaves that end free" ),
		ROWS_FIELD ( lathe::rope_2d, start, .tip = "Where it is tied, in the frame of its own entity" ),
		ROWS_FIELD ( lathe::rope_2d, end, .tip = "Where its far end is tied, in the frame of the other entity" ),
		ROWS_FIELD ( lathe::rope_2d, color, .color = true ),
		ROWS_FIELD ( lathe::rope_2d, length, .tip = "Its full length, in units; -1 for the distance it starts with. Change it to reel the rope in or out" ),
		ROWS_FIELD ( lathe::rope_2d, pieces, .least = 1.0, .most = 256.0, .tip = "How many straight pieces it bends between; changing it lays the rope again" ),
		ROWS_FIELD ( lathe::rope_2d, radius, .least = 0.001, .tip = "Half its thickness, in units" ),
		ROWS_FIELD ( lathe::rope_2d, mass, .least = 0.001, .tip = "What the whole rope weighs, in kilograms" ),
		ROWS_FIELD ( lathe::rope_2d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::rope_2d, bend, .least = 0.0, .tip = "How hard it is to bend, in newton square meters; 0 for a limp rope, 10 for a steel cable a centimeter thick" ),
		ROWS_FIELD ( lathe::rope_2d, damping, .least = 0.0, .tip = "The share of its speed it loses each second" ),
		ROWS_FIELD ( lathe::rope_2d, strength, .least = 0.0, .tip = "The pull that snaps it where it is tightest, in newtons; 0 never snaps" ),
		ROWS_FIELD ( lathe::rope_2d, cut_at, .least = -1.0, .most = 1.0, .tip = "Cuts it this far along, from 0 at the start to 1 at the end; -1 leaves it whole" ),
		ROWS_FIELD ( lathe::rope_2d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::rope_2d, force, .tip = "The pull it carries where it is tightest, in newtons" ),
		ROWS_FIELD ( lathe::rope_2d, collide, .tip = "Rests on and wraps around other bodies, except the two it is tied to" ),
		ROWS_FIELD ( lathe::rope_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::conveyor_3d > [ ] = {

		ROWS_FIELD ( lathe::conveyor_3d, speed, .tip = "How fast the collider's surface runs, in meters a second, turned with the entity" ),
		ROWS_FIELD ( lathe::conveyor_3d, turn, .tip = "How fast the surface turns about the entity's own up, in degrees a second" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::conveyor_2d > [ ] = {

		ROWS_FIELD ( lathe::conveyor_2d, speed, .tip = "How fast the collider's surface runs, in units a second, turned with the entity" ),
		ROWS_FIELD ( lathe::conveyor_2d, turn, .tip = "How fast the surface turns about the entity's middle, in degrees a second" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::one_way_3d > [ ] = {

		ROWS_FIELD ( lathe::one_way_3d, open, .tip = "The side that holds, turned with the entity; bodies pass from every other side" ),
		ROWS_FIELD ( lathe::one_way_3d, spread, .least = 0.0, .most = 89.0, .tip = "How far from open a surface may lean and still hold, in degrees" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::one_way_2d > [ ] = {

		ROWS_FIELD ( lathe::one_way_2d, open, .tip = "The side that holds, turned with the entity; bodies pass from every other side" ),
		ROWS_FIELD ( lathe::one_way_2d, spread, .least = 0.0, .most = 89.0, .tip = "How far from open a surface may lean and still hold, in degrees" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vehicle > [ ] = {

		ROWS_FIELD ( lathe::vehicle, kind, .names = rows_names < lathe::vehicle_kind > ( ), .tip = "What carries it: wheels, tracks that turn by running apart, or air under its wheels" ),
		ROWS_FIELD ( lathe::vehicle, throttle, .replicate = TYPES_REPLICATE_ON, .step = 0.001f, .least = -1.0f, .most = 1.0f, .tip = "How far the pedal is down; below 0 backs up" ),
		ROWS_FIELD ( lathe::vehicle, steer, .replicate = TYPES_REPLICATE_ON, .step = 0.001f, .least = -1.0f, .most = 1.0f, .tip = "1 steers fully right, -1 fully left" ),
		ROWS_FIELD ( lathe::vehicle, brake, .replicate = TYPES_REPLICATE_ON, .step = 0.001f, .least = 0.0f, .most = 1.0f, .tip = "How hard every wheel is braked" ),
		ROWS_FIELD ( lathe::vehicle, hold, .replicate = TYPES_REPLICATE_ON, .step = 0.001f, .least = 0.0f, .most = 1.0f, .tip = "How far the hand brake is pulled" ),
		ROWS_FIELD ( lathe::vehicle, steer_rate, .tip = "How fast it steers, in full turns of the wheels from straight a second" ),
		ROWS_FIELD ( lathe::vehicle, steer_ease, .tip = "The speed at which it steers half as far, in meters a second; 0 steers fully at any speed" ),
		ROWS_FIELD ( lathe::vehicle, torque, .tip = "The engine's greatest torque, in newton meters" ),
		ROWS_FIELD ( lathe::vehicle, idle, .tip = "Turns a minute with the pedal up" ),
		ROWS_FIELD ( lathe::vehicle, peak, .tip = "Turns a minute at the greatest torque" ),
		ROWS_FIELD ( lathe::vehicle, limit, .tip = "The most turns a minute" ),
		ROWS_FIELD ( lathe::vehicle, engine_inertia, .tip = "How slowly the engine changes speed, in kilogram square meters" ),
		ROWS_FIELD ( lathe::vehicle, engine_drag, .tip = "How hard it slows the car with the pedal up, as a share of its torque" ),
		ROWS_FIELD ( lathe::vehicle, gears, .least = 1, .most = 12, .tip = "How many gears drive it forward" ),
		ROWS_FIELD ( lathe::vehicle, low_gear, .tip = "Turns of the engine for one of the axle in first" ),
		ROWS_FIELD ( lathe::vehicle, high_gear, .tip = "The same in the highest gear; the others are spread evenly by speed" ),
		ROWS_FIELD ( lathe::vehicle, reverse_gear, .tip = "The same in reverse" ),
		ROWS_FIELD ( lathe::vehicle, final_gear, .tip = "Turns of the axle for one of the wheels" ),
		ROWS_FIELD ( lathe::vehicle, shift_up, .tip = "Turns a minute above which it takes the next gear" ),
		ROWS_FIELD ( lathe::vehicle, shift_down, .tip = "Turns a minute below which it takes the one before" ),
		ROWS_FIELD ( lathe::vehicle, shift_time, .tip = "Seconds without drive while it shifts" ),
		ROWS_FIELD ( lathe::vehicle, split, .names = rows_names < lathe::vehicle_split > ( ), .tip = "How driven wheels share the torque: open gives each the same, limited holds their speeds together up to split torque, locked always" ),
		ROWS_FIELD ( lathe::vehicle, split_torque, .tip = "The torque a limited split can hold, in newton meters" ),
		ROWS_FIELD ( lathe::vehicle, assist, .least = 0.0f, .most = 1.0f, .tip = "How far it eases the engine and the brakes to keep the wheels from slipping" ),
		ROWS_FIELD ( lathe::vehicle, drag, .tip = "The force of the air at 1 meter a second, in newtons; it grows with the square of speed" ),
		ROWS_FIELD ( lathe::vehicle, press, .tip = "How hard the air presses it down at 1 meter a second, in newtons" ),
		ROWS_FIELD ( lathe::vehicle, lean, .least = 0.0f, .most = 1.0f, .tip = "How far cornering tips it: 1 as its mass and height say, 0 not at all" ),
		ROWS_FIELD ( lathe::vehicle, sway, .tip = "How stiffly the bar between two wheels of an axle holds it level, as a share of their springs" ),
		ROWS_FIELD ( lathe::vehicle, balance, .least = 0.0f, .most = 1.0f, .tip = "Holds it upright and leans it into curves as a rider does, for two wheels" ),
		ROWS_FIELD ( lathe::vehicle, turn_torque, .tip = "What turns tracks and hovers, in newton meters" ),
		ROWS_FIELD ( lathe::vehicle, turn_speed, .tip = "How fast tracks and hovers turn, in degrees a second" ),
		ROWS_FIELD ( lathe::vehicle, thrust, .tip = "What drives a hover, in newtons" ),
		ROWS_FIELD ( lathe::vehicle, glide, .tip = "How fast a hover loses speed sideways, per second" ),
		ROWS_FIELD ( lathe::vehicle, automatic, .tip = "Picks its own gears and brakes with the pedal before it backs up" ),
		ROWS_FIELD ( lathe::vehicle, spare, .spare = true ),
		ROWS_FIELD ( lathe::vehicle, gear, .replicate = TYPES_REPLICATE_ON, .tip = "0 is neutral, -1 reverse; it picks its own while automatic is on" ),
		ROWS_FIELD ( lathe::vehicle, engine_speed, .replicate = TYPES_REPLICATE_ON, .step = 1.0f, .tip = "Turns a minute; written every tick" ),
		ROWS_FIELD ( lathe::vehicle, shifting, .replicate = TYPES_REPLICATE_ON, .step = 0.001f ),
		ROWS_FIELD ( lathe::vehicle, steered, .replicate = TYPES_REPLICATE_ON, .step = 0.001f ),
		ROWS_FIELD ( lathe::vehicle, carried ),
		ROWS_FIELD ( lathe::vehicle, speed, .tip = "Meters a second forward; written every tick" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::vehicle_wheel > [ ] = {

		ROWS_FIELD ( lathe::vehicle_wheel, radius, .tip = "In meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, width, .tip = "In meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, mass, .tip = "In kilograms; heavy wheels take longer to spin up" ),
		ROWS_FIELD ( lathe::vehicle_wheel, up, .tip = "How far the spring lets it rise above where it was placed, in meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, down, .tip = "How far it drops below where it was placed, in meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, hertz, .tip = "How often a second the body swings on its spring; higher is stiffer" ),
		ROWS_FIELD ( lathe::vehicle_wheel, damping, .tip = "0 swings on and on, 1 settles without swinging" ),
		ROWS_FIELD ( lathe::vehicle_wheel, turn, .tip = "How far it turns at full steering, in degrees; below 0 turns the other way" ),
		ROWS_FIELD ( lathe::vehicle_wheel, brake, .tip = "The brake's torque, in newton meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, hold, .tip = "The hand brake's torque, in newton meters" ),
		ROWS_FIELD ( lathe::vehicle_wheel, grip, .tip = "The most it pushes along, as a share of the weight on it" ),
		ROWS_FIELD ( lathe::vehicle_wheel, side_grip, .tip = "The most it holds sideways, as a share of the weight on it" ),
		ROWS_FIELD ( lathe::vehicle_wheel, peak_slip, .tip = "How much faster than the ground it turns when it pushes hardest, as a share of its speed" ),
		ROWS_FIELD ( lathe::vehicle_wheel, side_peak_slip, .tip = "How far it drifts to the side when it holds hardest, as a share of its speed" ),
		ROWS_FIELD ( lathe::vehicle_wheel, slide, .tip = "What is left of the grip once it slides" ),
		ROWS_FIELD ( lathe::vehicle_wheel, rolling, .tip = "How hard the ground slows its rolling, as a share of the weight on it; sand is 0.3" ),
		ROWS_FIELD ( lathe::vehicle_wheel, driven, .tip = "The engine drives it" ),
		ROWS_FIELD ( lathe::vehicle_wheel, homed ),
		ROWS_FIELD ( lathe::vehicle_wheel, touching ),
		ROWS_FIELD ( lathe::vehicle_wheel, spare, .spare = true ),
		ROWS_FIELD ( lathe::vehicle_wheel, home ),
		ROWS_FIELD ( lathe::vehicle_wheel, carries, .tip = "The mass its spring is set to hold; worked out when a wheel is new" ),
		ROWS_FIELD ( lathe::vehicle_wheel, spin, .tip = "Radians a second; written every tick" ),
		ROWS_FIELD ( lathe::vehicle_wheel, roll ),
		ROWS_FIELD ( lathe::vehicle_wheel, lift ),
		ROWS_FIELD ( lathe::vehicle_wheel, bend ),
		ROWS_FIELD ( lathe::vehicle_wheel, side_bend ),
		ROWS_FIELD ( lathe::vehicle_wheel, turned ),
		ROWS_FIELD ( lathe::vehicle_wheel, load, .tip = "Newtons on the ground; written every tick" ),
		ROWS_FIELD ( lathe::vehicle_wheel, slip, .tip = "1 where the grip is greatest, more slides; written every tick" ),
		ROWS_FIELD ( lathe::vehicle_wheel, skid, .tip = "Meters a second it slides over the ground; written every tick" ),
		ROWS_FIELD ( lathe::vehicle_wheel, ground ),
		ROWS_FIELD ( lathe::vehicle_wheel, point )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::enclosure > [ ] = {

		ROWS_FIELD ( lathe::enclosure, gravity_from, .names = rows_names < lathe::enclosure_gravity > ( ), .tip = "Around keeps the gravity it is in, so things slide when it tilts; own uses the gravity below, turned with it" ),
		ROWS_FIELD ( lathe::enclosure, gravity, .tip = "Its own gravity, in its own axes" ),
		ROWS_FIELD ( lathe::enclosure, felt, .least = 0.0, .most = 1.0, .tip = "How much of its own speeding up, braking and turning is felt inside: 0 is calm, 1 is as in the real world" ),
		ROWS_FIELD ( lathe::enclosure, size, .least = 0.0, .tip = "The box that gathers, in meters or units" ),
		ROWS_FIELD ( lathe::enclosure, center, .tip = "The middle of that box, from the entity" ),
		ROWS_FIELD ( lathe::enclosure, gathers, .tip = "Takes in bodies, walkers and thrown things that come into its box, and lets go of those that leave it" ),
		ROWS_FIELD ( lathe::enclosure, apart, .tip = "Hides what is inside from rays and other questions that do not name it" ),
		ROWS_FIELD ( lathe::enclosure, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::enclosure_event > [ ] = {

		ROWS_FIELD ( lathe::enclosure_event, what ),
		ROWS_FIELD ( lathe::enclosure_event, enclosure ),
		ROWS_FIELD ( lathe::enclosure_event, entered ),
		ROWS_FIELD ( lathe::enclosure_event, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::force_zone_3d > [ ] = {

		ROWS_FIELD ( lathe::force_zone_3d, kind, .names = rows_names < lathe::zone_kind > ( ), .tip = "What it does to the bodies inside" ),
		ROWS_FIELD ( lathe::force_zone_3d, push, .tip = "For push, the force, turned with the entity; for climb, the side it is climbed from, and straight up for every side" ),
		ROWS_FIELD ( lathe::force_zone_3d, pull, .tip = "For draw, the force toward the entity; below 0 drives away" ),
		ROWS_FIELD ( lathe::force_zone_3d, near, .tip = "For draw, the distance at which the pull is full, in meters; it eases to nothing at the middle" ),
		ROWS_FIELD ( lathe::force_zone_3d, fade, .names = rows_names < lathe::zone_fade > ( ), .tip = "For draw, how the pull falls off farther out than near" ),
		ROWS_FIELD ( lathe::force_zone_3d, density, .tip = "For water, kilograms a cubic meter; lighter bodies float" ),
		ROWS_FIELD ( lathe::force_zone_3d, flow, .tip = "How fast the air or water itself moves, turned with the entity; drag carries bodies along, and it blows on cloth" ),
		ROWS_FIELD ( lathe::force_zone_3d, gust, .least = 0.0, .tip = "How much the air swells and turns as it passes cloth: 0 is steady, 1 is stormy" ),
		ROWS_FIELD ( lathe::force_zone_3d, drag, .tip = "How fast bodies take on the flow's speed, per second" ),
		ROWS_FIELD ( lathe::force_zone_3d, turn_drag, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::force_zone_3d, layers, .layers = field_layers::MANY, .tip = "The physics layers it acts on" ),
		ROWS_FIELD ( lathe::force_zone_3d, smash, .least = 0.0, .tip = "Breaks breakable things inside whose strength is no more than this, in newton seconds" ),
		ROWS_FIELD ( lathe::force_zone_3d, by_mass, .tip = "Push and pull give every body the same acceleration; off gives the same force" ),
		ROWS_FIELD ( lathe::force_zone_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::force_zone_2d > [ ] = {

		ROWS_FIELD ( lathe::force_zone_2d, kind, .names = rows_names < lathe::zone_kind > ( ), .tip = "What it does to the bodies inside" ),
		ROWS_FIELD ( lathe::force_zone_2d, push, .tip = "For push, the force, turned with the entity" ),
		ROWS_FIELD ( lathe::force_zone_2d, pull, .tip = "For draw, the force toward the entity; below 0 drives away" ),
		ROWS_FIELD ( lathe::force_zone_2d, near, .tip = "For draw, the distance at which the pull is full, in units; it eases to nothing at the middle" ),
		ROWS_FIELD ( lathe::force_zone_2d, fade, .names = rows_names < lathe::zone_fade > ( ), .tip = "For draw, how the pull falls off farther out than near" ),
		ROWS_FIELD ( lathe::force_zone_2d, density, .tip = "For water, kilograms a square unit; lighter bodies float" ),
		ROWS_FIELD ( lathe::force_zone_2d, flow, .tip = "How fast the air or water itself moves, turned with the entity; drag carries bodies along" ),
		ROWS_FIELD ( lathe::force_zone_2d, drag, .tip = "How fast bodies take on the flow's speed, per second" ),
		ROWS_FIELD ( lathe::force_zone_2d, turn_drag, .tip = "How fast turning dies away, per second" ),
		ROWS_FIELD ( lathe::force_zone_2d, layers, .layers = field_layers::MANY, .tip = "The physics layers it acts on" ),
		ROWS_FIELD ( lathe::force_zone_2d, by_mass, .tip = "Push and pull give every body the same acceleration; off gives the same force" ),
		ROWS_FIELD ( lathe::force_zone_2d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::walker_order > [ ] = {

		ROWS_FIELD ( lathe::walker_order, wish ),
		ROWS_FIELD ( lathe::walker_order, at ),
		ROWS_FIELD ( lathe::walker_order, keys )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::walker > [ ] = {

		ROWS_FIELD ( lathe::walker, radius, .tip = "The capsule's radius, in meters" ),
		ROWS_FIELD ( lathe::walker, height, .tip = "The capsule's full height standing, in meters" ),
		ROWS_FIELD ( lathe::walker, crouch_height, .tip = "The capsule's full height crouched, in meters" ),
		ROWS_FIELD ( lathe::walker, step, .tip = "The highest step it walks up or down without leaving the ground, in meters" ),
		ROWS_FIELD ( lathe::walker, slope, .tip = "The steepest ground it stands on, in degrees" ),
		ROWS_FIELD ( lathe::walker, speed, .tip = "Meters a second" ),
		ROWS_FIELD ( lathe::walker, crouch_speed, .tip = "Meters a second while crouched" ),
		ROWS_FIELD ( lathe::walker, acceleration, .tip = "How fast it reaches the wished speed on the ground" ),
		ROWS_FIELD ( lathe::walker, braking, .tip = "How fast it stops" ),
		ROWS_FIELD ( lathe::walker, air_acceleration, .tip = "How fast it turns in the air" ),
		ROWS_FIELD ( lathe::walker, jump_height, .tip = "How high its feet rise, in meters" ),
		ROWS_FIELD ( lathe::walker, late_jump, .tip = "Seconds after walking off an edge in which a jump still counts" ),
		ROWS_FIELD ( lathe::walker, early_jump, .tip = "Seconds before landing in which a jump is remembered" ),
		ROWS_FIELD ( lathe::walker, gravity_scale, .tip = "0 floats, 2 falls twice as hard" ),
		ROWS_FIELD ( lathe::walker, mass, .tip = "How hard it pushes the bodies it walks into, in kilograms" ),
		ROWS_FIELD ( lathe::walker, swim_speed, .tip = "Meters a second in water" ),
		ROWS_FIELD ( lathe::walker, swim_acceleration, .tip = "How fast it reaches the wished speed in water" ),
		ROWS_FIELD ( lathe::walker, swim_braking, .tip = "How fast water stops it" ),
		ROWS_FIELD ( lathe::walker, swim_rise, .tip = "Meters a second it drifts up with no wish up or down" ),
		ROWS_FIELD ( lathe::walker, swim_depth, .least = 0.05f, .most = 1.0f, .tip = "The share of its height under water when it floats; deeper water makes it swim" ),
		ROWS_FIELD ( lathe::walker, swim_jump_height, .tip = "How high its feet rise in a jump out of the water, in meters" ),
		ROWS_FIELD ( lathe::walker, climb_speed, .tip = "Meters a second on a ladder" ),
		ROWS_FIELD ( lathe::walker, climb_acceleration, .tip = "How fast it reaches the wished speed on a ladder, and stops there" ),
		ROWS_FIELD ( lathe::walker, climb_jump_speed, .tip = "Meters a second away from the ladder in a jump off it" ),
		ROWS_FIELD ( lathe::walker, layers, .layers = field_layers::MANY, .tip = "The physics layers it collides with" ),
		ROWS_FIELD ( lathe::walker, wish, .tip = "Where it should go, 1 long for full speed; up and down count in water and on ladders" ),
		ROWS_FIELD ( lathe::walker, jump, .tip = "Jumps at the start of the next tick" ),
		ROWS_FIELD ( lathe::walker, crouch, .tip = "Crouches while on" ),
		ROWS_FIELD ( lathe::walker, grounded ),
		ROWS_FIELD ( lathe::walker, crouched ),
		ROWS_FIELD ( lathe::walker, order_count ),
		ROWS_FIELD ( lathe::walker, orders ),
		ROWS_FIELD ( lathe::walker, jumped ),
		ROWS_FIELD ( lathe::walker, drop, .tip = "Falls through one-way ground while on" ),
		ROWS_FIELD ( lathe::walker, swimming ),
		ROWS_FIELD ( lathe::walker, placed ),
		ROWS_FIELD ( lathe::walker, climbing ),
		ROWS_FIELD ( lathe::walker, spare, .spare = true ),
		ROWS_FIELD ( lathe::walker, velocity, .tip = "Meters a second; written every tick" ),
		ROWS_FIELD ( lathe::walker, in_air ),
		ROWS_FIELD ( lathe::walker, jump_asked ),
		ROWS_FIELD ( lathe::walker, stands_on ),
		ROWS_FIELD ( lathe::walker, stands_at ),
		ROWS_FIELD ( lathe::walker, ground ),
		ROWS_FIELD ( lathe::walker, carry ),
		ROWS_FIELD ( lathe::walker, carried )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::walker_event > [ ] = {

		ROWS_FIELD ( lathe::walker_event, walker ),
		ROWS_FIELD ( lathe::walker_event, other ),
		ROWS_FIELD ( lathe::walker_event, point ),
		ROWS_FIELD ( lathe::walker_event, normal ),
		ROWS_FIELD ( lathe::walker_event, speed ),
		ROWS_FIELD ( lathe::walker_event, fraction ),
		ROWS_FIELD ( lathe::walker_event, kind, .names = rows_names < lathe::walker_moment > ( ) ),
		ROWS_FIELD ( lathe::walker_event, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::thrown > [ ] = {

		ROWS_FIELD ( lathe::thrown, velocity, .tip = "Meters a second; written back every tick" ),
		ROWS_FIELD ( lathe::thrown, spin, .tip = "Radians a second about each axis; does not bend the path" ),
		ROWS_FIELD ( lathe::thrown, moment, .tip = "How far through its first tick it is let go, 0 to 1" ),
		ROWS_FIELD ( lathe::thrown, radius, .tip = "The ball's radius, in meters" ),
		ROWS_FIELD ( lathe::thrown, gravity_scale, .tip = "0 flies straight" ),
		ROWS_FIELD ( lathe::thrown, bounce, .tip = "The part of its speed a bounce gives back" ),
		ROWS_FIELD ( lathe::thrown, friction, .tip = "How hard surfaces hold it" ),
		ROWS_FIELD ( lathe::thrown, rest_speed, .tip = "A bounce slower than this slides on instead" ),
		ROWS_FIELD ( lathe::thrown, layers, .layers = field_layers::MANY, .tip = "The physics layers it meets" ),
		ROWS_FIELD ( lathe::thrown, thrower, .tip = "An entity it passes through" ),
		ROWS_FIELD ( lathe::thrown, ground ),
		ROWS_FIELD ( lathe::thrown, sliding ),
		ROWS_FIELD ( lathe::thrown, resting ),
		ROWS_FIELD ( lathe::thrown, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::thrown_event > [ ] = {

		ROWS_FIELD ( lathe::thrown_event, thrown ),
		ROWS_FIELD ( lathe::thrown_event, other ),
		ROWS_FIELD ( lathe::thrown_event, point ),
		ROWS_FIELD ( lathe::thrown_event, normal ),
		ROWS_FIELD ( lathe::thrown_event, speed ),
		ROWS_FIELD ( lathe::thrown_event, fraction ),
		ROWS_FIELD ( lathe::thrown_event, rested ),
		ROWS_FIELD ( lathe::thrown_event, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::cloth_3d > [ ] = {

		ROWS_FIELD ( lathe::cloth_3d, model, .asset = TYPES_ASSET_MODEL, .tip = "The model it is cut from; empty for a flat sheet" ),
		ROWS_FIELD ( lathe::cloth_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::cloth_3d, color, .color = true ),
		ROWS_FIELD ( lathe::cloth_3d, metal, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::cloth_3d, rough, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::cloth_3d, size, .least = 0.001, .tip = "A sheet's width and height, in meters; changing it lays the sheet again" ),
		ROWS_FIELD ( lathe::cloth_3d, columns, .least = 1.0, .most = 255.0, .tip = "Cells across a sheet; more fold finer and cost more" ),
		ROWS_FIELD ( lathe::cloth_3d, rows, .least = 1.0, .most = 255.0, .tip = "Cells down a sheet; more fold finer and cost more" ),
		ROWS_FIELD ( lathe::cloth_3d, hold, .names = rows_names < lathe::cloth_hold > ( ), .tip = "What of a sheet stays with its entity: nothing, its top edge, its two upper corners, its left edge, or all four edges" ),
		ROWS_FIELD ( lathe::cloth_3d, weight, .least = 0.001, .tip = "Kilograms a square meter: 0.05 silk, 0.2 cotton, 0.6 leather" ),
		ROWS_FIELD ( lathe::cloth_3d, stretch, .least = 0.0, .tip = "The share it lengthens when each meter of its width pulls with 100 newtons" ),
		ROWS_FIELD ( lathe::cloth_3d, shear, .least = 0.0, .tip = "The same along its diagonals; more drapes softer" ),
		ROWS_FIELD ( lathe::cloth_3d, bend, .least = 0.0, .tip = "How hard it is to fold, in newton millimeters: 0.005 silk, 0.05 cotton, 1 leather" ),
		ROWS_FIELD ( lathe::cloth_3d, strength, .least = 0.0, .tip = "The pull that tears it, in newtons a meter of width: 100 paper, 1000 thin cotton; 0 never tears" ),
		ROWS_FIELD ( lathe::cloth_3d, damping, .least = 0.0, .tip = "The share of its speed it loses each second besides the air" ),
		ROWS_FIELD ( lathe::cloth_3d, air, .least = 0.0, .tip = "The density of the air it moves in, in kilograms a cubic meter; 0 for none, and then no wind" ),
		ROWS_FIELD ( lathe::cloth_3d, thickness, .least = 0.001, .tip = "How far it stays from what it touches, in meters" ),
		ROWS_FIELD ( lathe::cloth_3d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::cloth_3d, rate, .least = 30.0, .most = 3840.0, .tip = "How many times a second it is solved; more is stiffer and costs more" ),
		ROWS_FIELD ( lathe::cloth_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::cloth_3d, collide, .tip = "Rests on and pushes other bodies" ),
		ROWS_FIELD ( lathe::cloth_3d, folds, .tip = "Keeps its own layers apart where it folds; costs about as much again" ),
		ROWS_FIELD ( lathe::cloth_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::cloth_3d, steps, .tip = "What is done to its parts, one step after another, as the Soft Steps view writes them; they run again when the model changes" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::soft_body_3d > [ ] = {

		ROWS_FIELD ( lathe::soft_body_3d, shape, .names = rows_names < lathe::soft_shape > ( ) ),
		ROWS_FIELD ( lathe::soft_body_3d, size, .least = 0.001, .tip = "A ball's or box's full size, in meters; changing it makes the body anew" ),
		ROWS_FIELD ( lathe::soft_body_3d, model, .asset = TYPES_ASSET_MODEL, .tip = "The closed model a model shape fills" ),
		ROWS_FIELD ( lathe::soft_body_3d, picture, .asset = TYPES_ASSET_PICTURE ),
		ROWS_FIELD ( lathe::soft_body_3d, color, .color = true ),
		ROWS_FIELD ( lathe::soft_body_3d, metal, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::soft_body_3d, rough, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::soft_body_3d, cells, .least = 1.0, .most = 32.0, .tip = "Cells along its longest side; more bend finer and cost more" ),
		ROWS_FIELD ( lathe::soft_body_3d, mass, .least = 0.001, .tip = "Kilograms" ),
		ROWS_FIELD ( lathe::soft_body_3d, stiffness, .least = 0.001, .tip = "How hard it is to squeeze, in kilopascals: 5 jelly, 50 a foam toy, 1000 rubber" ),
		ROWS_FIELD ( lathe::soft_body_3d, bulge, .least = 0.0, .most = 0.495, .tip = "How much it swells sideways when squeezed: 0 cork, 0.2 foam, 0.4 flesh, 0.49 rubber, which keeps its volume" ),
		ROWS_FIELD ( lathe::soft_body_3d, damping, .least = 0.0, .tip = "The share of its speed it loses each second" ),
		ROWS_FIELD ( lathe::soft_body_3d, air, .least = 0.0, .tip = "The density of the air that slows it and blows on it; 0 for none, 1.2 for outdoor air" ),
		ROWS_FIELD ( lathe::soft_body_3d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::soft_body_3d, rate, .least = 30.0, .most = 3840.0, .tip = "How many times a second it is solved; more is stiffer and costs more" ),
		ROWS_FIELD ( lathe::soft_body_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::soft_body_3d, collide, .tip = "Rests on and pushes other bodies" ),
		ROWS_FIELD ( lathe::soft_body_3d, spare, .spare = true ),
		ROWS_FIELD ( lathe::soft_body_3d, steps, .tip = "What is done to its parts, one step after another, as the Soft Steps view writes them; they run again when the model changes" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::hair_3d > [ ] = {

		ROWS_FIELD ( lathe::hair_3d, joint, .tip = "The joint of the character above it that carries the hair; empty follows the entity" ),
		ROWS_FIELD ( lathe::hair_3d, model, .asset = TYPES_ASSET_MODEL, .tip = "The surface it grows on; empty grows it on a ball of the size below" ),
		ROWS_FIELD ( lathe::hair_3d, picture, .asset = TYPES_ASSET_PICTURE, .tip = "Its color from root to tip, down the picture; each lock takes its own column" ),
		ROWS_FIELD ( lathe::hair_3d, material, .asset = TYPES_ASSET_MATERIAL, .tip = "A .material file that says how it looks, in place of the picture, color and rough here; one with hair above 0 shines as strands do" ),
		ROWS_FIELD ( lathe::hair_3d, color, .color = true ),
		ROWS_FIELD ( lathe::hair_3d, rough, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::hair_3d, size, .least = 0.001, .tip = "The full size of the ball it grows on, in meters" ),
		ROWS_FIELD ( lathe::hair_3d, cover, .least = 0.0, .most = 1.0, .tip = "How far down from the top of the surface it grows: 0.5 the upper half, 1 all of it" ),
		ROWS_FIELD ( lathe::hair_3d, strands, .least = 3.0, .most = 1024.0, .tip = "The strands that are simulated" ),
		ROWS_FIELD ( lathe::hair_3d, locks, .least = 1.0, .most = 16384.0, .tip = "The locks that are drawn, each between the three strands nearest to it" ),
		ROWS_FIELD ( lathe::hair_3d, points, .least = 4.0, .most = 32.0, .tip = "Points along a strand; more bend finer and cost more" ),
		ROWS_FIELD ( lathe::hair_3d, seed, .tip = "Another number places the strands another way" ),
		ROWS_FIELD ( lathe::hair_3d, length, .least = 0.001, .tip = "Meters" ),
		ROWS_FIELD ( lathe::hair_3d, uneven, .least = 0.0, .most = 1.0, .tip = "How much shorter the shortest strand is" ),
		ROWS_FIELD ( lathe::hair_3d, lie, .least = 0.0, .most = 1.0, .tip = "How flat it lies: 0 stands straight out, 1 follows the comb" ),
		ROWS_FIELD ( lathe::hair_3d, comb, .tip = "The way it is combed, in the entity's own axes" ),
		ROWS_FIELD ( lathe::hair_3d, width, .least = 0.0, .tip = "How thick a lock is at its root, in meters; wind and drag push more on a wider one" ),
		ROWS_FIELD ( lathe::hair_3d, weight, .least = 0.001, .tip = "Grams a meter of strand" ),
		ROWS_FIELD ( lathe::hair_3d, bend, .least = 0.0, .tip = "How hard it is to bend, in newton square millimeters: 0 silk, 0.2 long hair, 5 bristles" ),
		ROWS_FIELD ( lathe::hair_3d, hold, .least = 0.0, .tip = "How hard it is pulled back to the shape it was combed into, in newtons a meter, most at the root" ),
		ROWS_FIELD ( lathe::hair_3d, damping, .least = 0.0, .tip = "The share of its speed it loses each second" ),
		ROWS_FIELD ( lathe::hair_3d, air, .least = 0.0, .tip = "The density of the air that slows it and blows on it; 0 for none, 1.2 for outdoor air" ),
		ROWS_FIELD ( lathe::hair_3d, thickness, .least = 0.001, .tip = "How far it stays from colliders, in meters" ),
		ROWS_FIELD ( lathe::hair_3d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::hair_3d, rate, .least = 30.0, .most = 3840.0, .tip = "How many times a second it is solved; more is stiffer and costs more" ),
		ROWS_FIELD ( lathe::hair_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::hair_3d, collide, .tip = "Rests on colliders, such as one on the head" ),
		ROWS_FIELD ( lathe::hair_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::soft_pin_3d > [ ] = {

		ROWS_FIELD ( lathe::soft_pin_3d, held, .tip = "The cloth or soft body it holds; none for the nearest one above it" ),
		ROWS_FIELD ( lathe::soft_pin_3d, radius, .least = 0.0, .tip = "Holds every point this near when it appears, in meters, and always the nearest one" ),
		ROWS_FIELD ( lathe::soft_pin_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::drops_3d > [ ] = {

		ROWS_FIELD ( lathe::drops_3d, size, .least = 0.0, .tip = "The box around its entity it fills when it appears, in meters; 0 for none, when only spouts pour it" ),
		ROWS_FIELD ( lathe::drops_3d, spacing, .least = 0.01, .tip = "How far its drops lie apart, in meters; half as far shows finer and takes eight times as many" ),
		ROWS_FIELD ( lathe::drops_3d, most, .least = 0.0, .most = 65536.0, .tip = "The most drops there are at once; a full liquid fills and pours no more" ),
		ROWS_FIELD ( lathe::drops_3d, keep, .least = 0.0, .tip = "Seconds until a drop dries up; 0 keeps them" ),
		ROWS_FIELD ( lathe::drops_3d, color, .color = true, .tip = "The last number is how much it hides what is behind it" ),
		ROWS_FIELD ( lathe::drops_3d, metal, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::drops_3d, rough, .least = 0.0, .most = 1.0 ),
		ROWS_FIELD ( lathe::drops_3d, density, .least = 0.001, .tip = "Kilograms a cubic meter: 1000 water, 900 oil, 1400 honey; what is lighter floats" ),
		ROWS_FIELD ( lathe::drops_3d, thick, .least = 0.0, .tip = "How fast drops side by side take on one speed, per second: 1 water, 20 oil, 200 honey" ),
		ROWS_FIELD ( lathe::drops_3d, cling, .least = 0.0, .tip = "How hard drops pull each other together, in meters a second squared; draws small amounts into beads" ),
		ROWS_FIELD ( lathe::drops_3d, friction, .least = 0.0, .tip = "Two colliders rub with the square root of the product of their frictions" ),
		ROWS_FIELD ( lathe::drops_3d, damping, .least = 0.0, .tip = "The share of its speed it loses each second" ),
		ROWS_FIELD ( lathe::drops_3d, gravity_scale ),
		ROWS_FIELD ( lathe::drops_3d, rate, .least = 60.0, .most = 1920.0, .tip = "How many times a second it is solved; more holds deep liquid firmer and costs more" ),
		ROWS_FIELD ( lathe::drops_3d, layer, .layers = field_layers::ONE, .least = 0.0, .most = 31.0, .tip = "The physics layer, 0 to 31" ),
		ROWS_FIELD ( lathe::drops_3d, collide, .tip = "Rests on and pushes other bodies" ),
		ROWS_FIELD ( lathe::drops_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::liquid_spout_3d > [ ] = {

		ROWS_FIELD ( lathe::liquid_spout_3d, liquid, .tip = "The liquid it pours; none for the nearest one above it" ),
		ROWS_FIELD ( lathe::liquid_spout_3d, flow, .tip = "Liters a second; below 0 it drains what comes within its radius" ),
		ROWS_FIELD ( lathe::liquid_spout_3d, speed, .least = 0.0, .tip = "How fast it leaves, in meters a second, downward as its entity is turned; faster when the opening is too small for the flow" ),
		ROWS_FIELD ( lathe::liquid_spout_3d, radius, .least = 0.0, .tip = "Of its opening, in meters" ),
		ROWS_FIELD ( lathe::liquid_spout_3d, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::liquid_meter_3d > [ ] = {

		ROWS_FIELD ( lathe::liquid_meter_3d, liquid, .tip = "The liquid it measures; none for all" ),
		ROWS_FIELD ( lathe::liquid_meter_3d, size, .least = 0.0, .tip = "The box it measures in, in meters, turned with its entity" ),
		ROWS_FIELD ( lathe::liquid_meter_3d, liters, .tip = "What is in the box; written every tick" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::physics_settings > [ ] = {

		ROWS_FIELD ( lathe::physics_settings, gravity ),
		ROWS_FIELD ( lathe::physics_settings, gravity_2d ),
		ROWS_FIELD ( lathe::physics_settings, substeps ),
		ROWS_FIELD ( lathe::physics_settings, debris, .least = 0.0, .tip = "The most loose pieces of broken things at once; the oldest go first. 0 for no limit" ),
		ROWS_FIELD ( lathe::physics_settings, spare, .spare = true ),
		ROWS_FIELD ( lathe::physics_settings, layers )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::scene_physics > [ ] = {

		ROWS_FIELD ( lathe::scene_physics, gravity, .tip = "The pull on 3D bodies while this scene is open, in meters a second squared" ),
		ROWS_FIELD ( lathe::scene_physics, gravity_2d, .tip = "The pull on 2D bodies and falling grains while this scene is open" ),
		ROWS_FIELD ( lathe::scene_physics, substeps, .least = 0.0, .most = 16.0, .tip = "How many steps each tick is solved in; 0 keeps the game's own number" )

	};

	template < >
	inline constexpr field_row rows_fields < own_physics_state > [ ] = {

		ROWS_FIELD ( own_physics_state, contacts_3d ),
		ROWS_FIELD ( own_physics_state, contacts_2d ),
		ROWS_FIELD ( own_physics_state, joints_3d ),
		ROWS_FIELD ( own_physics_state, joints_2d ),
		ROWS_FIELD ( own_physics_state, zones_3d ),
		ROWS_FIELD ( own_physics_state, zones_2d ),
		ROWS_FIELD ( own_physics_state, ropes_3d ),
		ROWS_FIELD ( own_physics_state, ropes_2d ),
		ROWS_FIELD ( own_physics_state, cloths ),
		ROWS_FIELD ( own_physics_state, liquids ),
		ROWS_FIELD ( own_physics_state, frames_3d ),
		ROWS_FIELD ( own_physics_state, frames_2d )

	};

}