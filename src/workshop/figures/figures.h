#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "graphics/meshes/meshes.h"
#include "workshop/actions/actions.h"
#include "workshop/keyframes/keyframes.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define FIGURES_FLESH 0.1f
#define FIGURES_AHEAD 1.0f

namespace workshop {

	void figures_register ( action_registry& registry );

	const animation::shelf_model* figures_model ( const world::world& in, world::entity one, action_result& out );

	bool figures_character_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_value_set ( action_context& at, const action_values& given, action_result& out );

	bool figures_keys_set ( document& doc, uint64_t id, const char* type, const uint32_t* keys, const float* values, int32_t count );

	bool figures_morph_set ( action_context& at, const action_values& given, action_result& out );

	uint64_t figures_hold ( action_context& at, const action_values& given, const char* type, const char* title, action_result& out );

	bool figures_tie_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_sway_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_legs_create ( action_context& at, const action_values& given, action_result& out );

	stock::text figures_part ( const animation::shelf_model& model, const char* typed, int32_t part );

	bool figures_ik_create ( action_context& at, const action_values& given, action_result& out );

	stock::vector3d figures_joint_place ( const world::world& in, world::entity one, const animation::shelf_model& model, int32_t joint, float ahead );

	bool figures_feet_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_ragdoll_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_machine_create ( action_context& at, const action_values& given, action_result& out );

	bool figures_preview ( action_context& at, const action_values& given, action_result& out );

	bool figures_edit ( action_context& at, const action_values& given, action_result& out );

	void figures_joint ( joint_sheet& sheet, uint64_t id, const stock::text& clip, int32_t joint, int32_t channel );

	const char* figures_machine ( const world::world& in, world::entity one );

	shown_figure figures_first ( uint64_t id, const animation::shelf_model& model );

	void figures_probe ( const animation::machine& in, const action_values& given, shown_figure& shown );

	const animation::machine_state* figures_state ( const animation::machine& in, const shown_figure& shown );

	void figures_weights ( const animation::machine& in, const animation::machine_state& state, const shown_figure& shown, float* out );

	bool figures_preview_pose ( const animation::shelf_model& model, const char* machine, const shown_figure& shown, animation::pose& out, stock::text& why );

	void figures_skeleton_lines ( const world::world& in, world::entity one, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	bool figures_box ( const world::world& in, world::entity one, world::placed_transform& out );

}