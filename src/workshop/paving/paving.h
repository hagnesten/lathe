#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"
#include "workshop/actions/actions.h"
#include "workshop/grounding/grounding.h"
#include "workshop/journal/journal.h"
#include "workshop/tracks/tracks.h"

#define PAVING_FOLDER "built/"
#define PAVING_PIECES_MOST 1000
#define PAVING_PATTERNS_MOST 200
#define PAVING_LEAST 2

namespace workshop {

	struct paving_ground {

		stock::list < ground_plot > plots;
		world::placed_transform placed;

	};

	void paving_register ( action_registry& registry );

	bool paving_read ( const world::world& in, world::entity one, lathe::path_3d& out );

	bool paving_write ( document& doc, uint64_t id, const lathe::path_3d& path );

	bool paving_height ( void* self, stock::vector3& point, float lift );

	void paving_look ( document& doc, world::entity one, paving_ground& out );

	bool paving_store ( const stock::text& path, const stock::text& text, stock::text& why );

	uint64_t paving_model ( action_context& at, uint64_t owner, const char* stem, const char* title, const models::model& from, const char* material, bool solid, stock::text& why );

	bool paving_piece ( action_context& at, const char* file, const char* material, bool solid, const track_step& step, stock::vector3 spot, uint64_t& made, stock::text& why );

	bool paving_pieces ( action_context& at, const lathe::path_3d& path, const stock::text* files, const track_line& line, paving_ground& ground, stock::text& why );

	void paving_build ( lathe::desk& at, const void* const* parts );

	bool paving_make ( action_context& at, const action_values& given, action_result& out );

	bool paving_point ( action_context& at, const action_values& given, action_result& out );

	void paving_insert ( lathe::path_3d& path, int32_t index, stock::vector3 point );

	void paving_remove ( lathe::path_3d& path, int32_t index );

	int32_t paving_press_plot ( const ground_plot& plot, const lathe::path_3d& path, const stock::list < stock::vector3d >& line, float edge, float depth, stock::list < float >& heights, int32_t columns, int32_t rows );

	bool paving_press ( action_context& at, const action_values& given, action_result& out );

}