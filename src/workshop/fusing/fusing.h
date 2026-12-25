#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/text/text.h"
#include "graphics/solids/solids.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"
#include "world/links/transforms/transforms.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

#define FUSING_FOLDER "models"

namespace workshop {

	struct fuse_source {

		stock::text path;
		int32_t first_image = 0;

	};

	struct fuse_batch {

		stock::text file;
		lathe::vector4 own;
		lathe::vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		models::model made;
		stock::list < stock::list < uint32_t > > faces;
		stock::list < fuse_source > sources;

	};

	struct fuse_piece {

		uint64_t id = 0;
		world::entity one;
		world::placed_transform placed;

	};

	void fusing_register ( action_registry& registry );

	bool fusing_pieces ( action_context& at, stock::list < fuse_piece >& out, action_result& result );

	fuse_batch& fusing_batch ( const world::world& in, world::entity one, stock::list < fuse_batch >& batches );

	bool fusing_same ( const lathe::vector4& a, const lathe::vector4& b );

	bool fusing_alike ( const models::model_part& a, const models::model_part& b );

	void fusing_face ( fuse_batch& into, const models::model_part& look, const uint32_t* corners, int32_t count, bool mirrored );

	void fusing_solid ( fuse_batch& into, const graphics::solid_set& solids, const lathe::mesh_3d& mesh, const stock::matrix4& world );

	void fusing_model ( fuse_batch& into, const stock::text& path, const models::model& from, const float* color, const stock::matrix4& world );

	void fusing_finish ( fuse_batch& of );

	bool fusing_leave ( document& doc, stock::list < fuse_piece >& pieces );

	bool fusing_only_drawn ( const world::world& in, world::entity one );

	bool fusing_run ( action_context& at, const action_values& given, action_result& out );

}