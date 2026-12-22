#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "physics/geometry/frames/frames.h"
#include "workshop/actions/actions.h"

#define EQUIPPING_BODY_KINDS 4
#define EQUIPPING_BODY_PART 3
#define EQUIPPING_THIN_BOX "thin box collider"
#define EQUIPPING_JOINT_KINDS 11
#define EQUIPPING_ZONE_KINDS 4
#define EQUIPPING_ZONE_WIND 3
#define EQUIPPING_CLOTH_HOLDS 5
#define EQUIPPING_SOFT_SHAPES 2
#define EQUIPPING_BREAK_HOLDS 5
#define EQUIPPING_SOFT_PARTS 4
#define EQUIPPING_LIQUID_KINDS 3
#define EQUIPPING_VEHICLE_KINDS 3
#define EQUIPPING_TRACK_WHEELS 5

namespace workshop {

	inline constexpr const char* equipping_zone_kinds [ EQUIPPING_ZONE_KINDS ] = { "push", "draw", "water", "wind" };

	inline constexpr const char* equipping_cloth_holds [ EQUIPPING_CLOTH_HOLDS ] = { "loose", "top", "corners", "side", "round" };

	inline constexpr const char* equipping_break_holds [ EQUIPPING_BREAK_HOLDS ] = { "loose", "bottom", "top", "sides", "round" };

	inline constexpr const char* equipping_soft_shapes [ EQUIPPING_SOFT_SHAPES ] = { "ball", "box" };

	inline constexpr const char* equipping_liquid_kinds [ EQUIPPING_LIQUID_KINDS ] = { "pool", "spout", "meter" };

	void equipping_register ( action_registry& registry );

	const char* equipping_model_of ( const world::world& in, world::entity one );

	bool equipping_part ( action_context& at, uint64_t id, bool flat, bool pieces, action_result& out );

	bool equipping_collider ( action_context& at, uint64_t id, bool flat, bool still, bool pieces, const char*& named, action_result& out );

	bool equipping_walker ( action_context& at, const action_values& given, action_result& out );

	bool equipping_thrown ( action_context& at, const action_values& given, action_result& out );

	bool equipping_zone ( action_context& at, const action_values& given, action_result& out );

	bool equipping_surface ( action_context& at, const action_values& given, action_result& out );

	bool equipping_rope ( action_context& at, const action_values& given, action_result& out );

	bool equipping_soft ( action_context& at, const action_values& given, action_result& out );

	bool equipping_breakable ( action_context& at, const action_values& given, action_result& out );

	bool equipping_cloth ( action_context& at, const action_values& given, action_result& out );

	bool equipping_liquid ( action_context& at, const action_values& given, action_result& out );

	bool equipping_vehicle ( action_context& at, const action_values& given, action_result& out );

	bool equipping_vehicle_wheel ( action_context& at, uint64_t car, int32_t kind, const physics::bounds& box, int32_t place );

	bool equipping_joint ( action_context& at, const action_values& given, action_result& out );

	bool equipping_body ( action_context& at, const action_values& given, action_result& out );

}