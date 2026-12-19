#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "graphics/meshes/meshes.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define FIGURES_ROW 4
#define FIGURES_ACROSS 200.0f
#define FIGURES_DOWN 80.0f

namespace workshop {

	void figures_register ( action_registry& registry );

	const animation::shelf_model* figures_model ( const world::world& in, world::entity one, action_result& out );

	bool figures_character_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_ragdoll_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_machine_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_preview ( action_context& at, const action_values& given, action_result& out );

	bool figures_edit ( action_context& at, const action_values& given, action_result& out );

	const char* figures_machine ( const world::world& in, world::entity one );

	bool figures_preview_pose ( const animation::shelf_model& model, const char* machine, const char* clip, const char* state, float time, animation::pose& out, stock::text& why );

	void figures_skeleton_lines ( const world::world& in, world::entity one, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

}