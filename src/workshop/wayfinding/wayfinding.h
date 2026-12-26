#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "graphics/meshes/meshes.h"
#include "navigation/meshes/mesh/mesh.h"
#include "workshop/actions/actions.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define WAYFINDING_ARC_STEPS 32
#define WAYFINDING_LIFT 0.03
#define WAYFINDING_FILL_PIXELS 0.004f
#define WAYFINDING_FILL_MOST 120000
#define WAYFINDING_SPACING_MOST 64.0f
#define WAYFINDING_JUMP_STEPS 12
#define WAYFINDING_JUMP_RISE 0.3f
#define WAYFINDING_MARK 0.15f
#define WAYFINDING_PATHS_MOST 64

namespace workshop {

	void wayfinding_register ( action_registry& registry );

	bool wayfinding_create ( action_context& at, const action_values& given, action_result& out );

	bool wayfinding_bake ( action_context& at, const action_values& given, action_result& out );

	int32_t wayfinding_bake_one ( document& doc, world::entity one );

	void wayfinding_meshes ( const world::world& in, uint32_t scene, stock::list < world::entity >& out );

	void wayfinding_overlay ( const world::world& in, world::entity chosen, const double* eye, float distance, stock::list < graphics::mesh_line >& lines, stock::list < graphics::mesh_line >& over );

	void wayfinding_arc ( stock::list < graphics::mesh_line >& out, const double* eye, stock::vector3 at, stock::vector3 ahead, stock::vector3 side, float radius, float half, const float* color );

	void wayfinding_senses ( const world::world& in, world::entity chosen, const double* eye, stock::list < graphics::mesh_line >& out );

	float wayfinding_spacing ( const navigation::mesh_view& view, float distance );

	void wayfinding_mesh ( const navigation::mesh_view& view, const double* eye, float spacing, stock::list < graphics::mesh_line >& out );

	void wayfinding_hatch ( const navigation::mesh_view& view, int32_t polygon, const double* eye, float spacing, const float* color, stock::list < graphics::mesh_line >& out );

	void wayfinding_jump ( const navigation::mesh_view& view, int32_t polygon, const double* eye, const float* color, stock::list < graphics::mesh_line >& out );

	void wayfinding_path ( const world::world& in, world::entity one, const double* eye, stock::list < graphics::mesh_line >& out );

	world::entity wayfinding_mesh_of ( const world::world& in, const lathe::nav_agent_3d& agent );

	void wayfinding_segment ( stock::list < graphics::mesh_line >& out, const double* eye, stock::vector3 from, stock::vector3 to, double lift, const float* color );

}