#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "world/world/world.h"
#include "code/loader/host/host.h"
#include "graphics/canvas/canvas.h"

#define SKELETON_TESTS_TICKS 120
#define SKELETON_TESTS_HASH 0xc54fe1fb14145d3dull

namespace tests {

	struct skeleton_seen {

		int32_t meshes = 0;
		int32_t pictures = 0;
		int32_t count = 0;
		float first [ 6 ] = { };
		float corners [ 6 ] = { };
		stock::text path;

	};

	world::entity skeleton_bone ( world::world& game, world::entity parent, double x, double y, float angle, float length );

	world::entity skeleton_sprite ( world::world& game, double x, double y, float width, float height );

	void skeleton_mesh_record ( void* given, const code::module_mesh& one );

	void skeleton_picture_record ( void* given, const code::module_picture& one );

	bool skeleton_close ( double a, double b, double slack );

	void skeleton_affine_math_is_exact ( check& report );

	void skeleton_bones_place_tips_and_aim ( check& report );

	void skeleton_skin_follows_its_bones ( check& report );

	void skeleton_weights_pack_exactly ( check& report );

	void skeleton_skin_refuses_damage_with_reasons ( check& report );

	void skeleton_skin_draws_as_triangles ( check& report );

	bool skeleton_mesh_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void skeleton_meshes_draw_on_the_reference_renderer ( check& report );

	void skeleton_scenes_keep_skins ( check& report );

	void skeleton_actions_bind_weigh_and_undo ( check& report );

	uint64_t skeleton_hash_pose ( world::world& game, world::entity skin, const stock::list < world::entity >& bones, int32_t ticks );

	void skeleton_skinning_is_the_same_everywhere ( check& report );

	void skeleton_scene_view_picks_and_turns_bones ( check& report );

	void skeleton_tests ( suite& into );

}