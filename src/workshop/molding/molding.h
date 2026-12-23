#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"
#include "animation/molds/molds.h"

#define MOLDING_GRID 8
#define MOLDING_MODES 3
#define MOLDING_CELLS 1.5
#define MOLDING_REACH_LEAST 0.001f
#define MOLDING_REACH_MOST 1000.0f

namespace workshop {

	struct molding_touch {

		stock::text shape;
		int32_t mode = BRUSHES_MOLD_PULL;
		double x = 0.0;
		double y = 0.0;
		double across = 0.0;
		double up = 0.0;
		float radius = BRUSHES_MOLD_RADIUS;
		float strength = BRUSHES_MOLD_STRENGTH;
		const animation::mold_grab* grab = nullptr;

	};

	void molding_register ( action_registry& registry );

	const char* molding_mode_name ( int32_t mode );

	int32_t molding_mode ( const char* name );

	stock::text molding_name ( const animation::mold_data& data );

	bool molding_named ( const animation::mold_data& data, const stock::text& name, stock::text& why );

	bool molding_find ( action_context& at, const action_values& given, uint64_t& id, world::entity& one, animation::mold_data& data, action_result& out );

	bool molding_keep ( action_context& at, uint64_t id, const animation::mold_data& data, const char* title, action_result& out );

	bool molding_weigh ( action_context& at, uint64_t id, const char* name, float value, action_result& out );

	int32_t molding_dab ( world::world& in, world::entity one, const molding_touch& touch, stock::text& why );

	bool molding_add ( action_context& at, const action_values& given, action_result& out );

	bool molding_rename ( action_context& at, const action_values& given, action_result& out );

	bool molding_drop ( action_context& at, const action_values& given, action_result& out );

	bool molding_set ( action_context& at, const action_values& given, action_result& out );

	float molding_reach ( const world::world& in, world::entity one );

	bool molding_brush ( action_context& at, const action_values& given, action_result& out );

	bool molding_pull ( action_context& at, const action_values& given, action_result& out );

}