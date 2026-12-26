#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "graphics/sheaves/sheaves.h"
#include "models/materials/materials.h"
#include "play/drawing/drawing.h"
#include "play/sliding/sliding.h"
#include "play/stenciling/stenciling.h"
#include "graphics/eclipsing/rules/rules.h"

#define LINEUP_KINDS 5
#define LINEUP_ALSO 6
#define LINEUP_ORDER 1
#define LINEUP_PIVOT 32
#define LINEUP_TILES 1
#define LINEUP_SPRITE 2
#define LINEUP_GRAINS 3
#define LINEUP_RIBBON 4
#define LINEUP_NAMELESS -1
#define LINEUP_SHIFT_MOST 8192.0f
#define LINEUP_ZOOM_MOST 4.0f

namespace play {

	struct lineup_item {

		drawing_item drawn;
		int32_t table = 0;
		int32_t chunk = 0;
		int32_t row = 0;
		int32_t name = LINEUP_NAMELESS;
		bool crisp = false;
		bool bent = false;
		bool stretched = false;
		bool normals = false;
		bool stencil = false;
		bool seen = false;
		bool gone = false;
		stenciling_by cut;
		bool coated = false;
		world::store_handle coat;
		float own [ 4 ] = { };

	};

	struct lineup_fresh {

		lineup_item item;
		graphics::sprite_instance shown;

	};

	struct lineup_chunk {

		stock::list < world::entity > ids;
		stock::list < int32_t > items [ LINEUP_KINDS ];
		bool blending = false;
		bool turning = false;
		bool sliding = false;

	};

	struct lineup_table {

		bool known = false;
		bool any = false;
		bool held = false;
		int32_t shows [ LINEUP_KINDS ] = { };
		int32_t also [ LINEUP_ALSO ] = { };
		stock::list < lineup_chunk > chunks;

	};

	enum class lineup_way : int32_t {

		SHAPES,
		TILES,
		GRAINS,
		RIBBONS,
		BENT,
		STRETCHED,
		SPRITES

	};

	struct lineup_span {

		lineup_way way = lineup_way::SHAPES;
		int32_t first = 0;
		int32_t count = 0;
		int32_t stencil = -1;
		bool outside = false;
		int32_t coated = -1;

	};

	struct lineup_work {

		int64_t placed = 0;
		int64_t moved = 0;
		int64_t sorted = 0;
		int64_t named = 0;

	};

	struct lineup_state {

		uint64_t edition = 0;
		uint64_t tick = 0;
		stock::list < lineup_table > tables;
		stock::list < lineup_item > items;
		stock::list < graphics::sprite_instance > shown;
		stock::list < lineup_fresh > fresh;
		stock::list < lineup_fresh > tail;
		stock::list < lineup_span > spans;
		stock::list < world::entity > stencils;
		stock::list < int32_t > stencil_items;
		stock::list < int32_t > stencil_places;
		stock::list < graphics::sheaf_run > runs;
		stock::table < stock::text, int32_t > names;
		drawing_frame frame;
		uint64_t stamp = 0;
		uint64_t before = 0;
		int32_t dirty_low = 0;
		int32_t dirty_high = 0;
		int32_t first_gone = 0;
		bool spans_changed = false;
		uint64_t arranged = 0;
		bool normals = false;
		bool coats = false;
		stock::list < models::material_shared > shared;
		bool held_blending = false;
		sliding_state slides;
		lineup_work work;
		stock::list < code::module_picture > cells;
		stock::list < float > bent_points;
		stock::list < float > bent_corners;
		stock::list < graphics::flat_light > lamps;
		stock::list < lineup_item > glowing;
		stock::list < graphics::flat_glow > glows;
		stock::list < float > outline;
		stock::list < int32_t > casters;

	};

	struct lineup_shelf {

		lineup_state whole;
		stock::list < lineup_state > parts;
		int32_t stencils_most = STENCILING_MOST;
		bool picture_pages = true;
		bool tight_sprites = true;
		graphics::cull_rules culling;
		stock::list < world::entity > told;

	};

	extern stock::atomic < uint64_t > lineup_stamps;

	void lineup_clear ( lineup_state& state );

	void lineup_anew ( lineup_shelf& shelf );

	void lineup_update ( lineup_state& state, world::world& in, const drawing_frame& frame );

	void lineup_table_update ( lineup_state& state, world::world& in, int32_t index, bool held_moved );

	void lineup_regroup ( lineup_state& state, lineup_chunk& kept, const world::entity* ids, int32_t count );

	bool lineup_only_moved ( const world::world& in, const world::table& rows, const lineup_table& mine, int32_t chunk, uint64_t since );

	void lineup_move ( lineup_state& state, const world::world& in, const world::table& rows, int32_t table, int32_t chunk );

	void lineup_row ( lineup_state& state, const world::world& in, int32_t kind, world::entity one, int32_t table, int32_t chunk, int32_t row );

	bool lineup_picture ( lineup_state& state, const world::world& in, lineup_item& item, graphics::sprite_instance& shown );

	int32_t lineup_name ( lineup_state& state, const char* path, int32_t guess );

	bool lineup_before ( const lineup_item& a, const lineup_item& b );

	void lineup_merge ( lineup_state& state );

	void lineup_dirty ( lineup_state& state, int32_t low, int32_t high );

	lineup_way lineup_way_of ( const lineup_item& item );

	void lineup_coat ( const world::world& in, lineup_item& item );

	bool lineup_coat_same ( const lineup_item& a, const lineup_item& b );

	void lineup_stencils ( lineup_state& state, const world::world& in );

	void lineup_spans ( lineup_state& state, const world::world& in );

	bool lineup_follows ( const drawing_frame& kept, const drawing_frame& now, float* affine );

	graphics::sprite_sheaf lineup_sheaf ( const lineup_state& state );

}