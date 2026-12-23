#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "code/loader/host/host.h"
#include "sim/grains/falling/falling.h"
#include "play/drawing/drawing.h"

#define GRAINING_SYSTEM "lathe_grains"
#define GRAINING_STEPS_MOST 16
#define GRAINING_ALONE_MOST 16384
#define GRAINING_START_HEAD 4
#define GRAINING_RUN 3
#define GRAINING_RUN_MOST 65535

namespace play {

	struct graining_kit {

		stock::text full;
		sim::grain_kit kit;
		uint64_t stamp = 0;
		stock::text problem;

	};

	struct graining_shown {

		world::entity one;
		uint64_t version = 0;
		stock::text path;
		stock::list < uint8_t > rgba;

	};

	struct graining_shelf {

		stock::list < graining_kit* > kits;
		stock::list < graining_shown* > shown;
		jobs::pool pool;

	};

	struct graining_hold {

		graining_shelf* open = nullptr;
		stock::spin guard;

	};

	struct graining_map {

		const char* kinds = nullptr;
		const uint8_t* start = nullptr;
		int32_t start_size = 0;
		const uint8_t* cells = nullptr;
		int32_t cells_size = 0;
		int32_t width = 1;
		int32_t height = 1;
		float pixels = 16.0f;
		float rate = 60.0f;

	};

	extern graining_hold graining_now;

	void graining_add ( world::schedule& plan, const world::type_registry* types );

	void graining_close ( );

	void graining_forget ( const stock::text& full );

	graining_shelf& graining_get ( );

	const graining_kit* graining_kit_find ( const char* path );

	jobs::pool* graining_pool ( int32_t awake );

	bool graining_read ( const world::world& in, world::entity one, graining_map& out );

	bool graining_cell_of ( const graining_map& map, const world::placed_transform& placed, double wx, double wy, double& x, double& y );

	void graining_place_of ( const graining_map& map, const world::placed_transform& placed, double x, double y, double& wx, double& wy );

	void graining_start_read ( const graining_map& map, stock::list < uint8_t >& kinds );

	bool graining_start_write ( world::world& in, world::entity one, const stock::list < uint8_t >& kinds );

	bool graining_begin ( const graining_map& map, const sim::falling_rules& rules, stock::list < uint8_t >& bytes );

	int32_t graining_paint ( world::world& in, world::entity one, double x, double y, float radius, uint32_t kind, bool over );

	void graining_tick ( world::system_context& context );

	void graining_run ( world::world& in, world::entity one, float step, float gravity );

	void graining_pours ( const world::world& in, world::entity one, const graining_map& map, const graining_kit& kit, const sim::falling_rules& rules, uint8_t* bytes, int64_t size );

	bool graining_picture ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, code::module_picture& out );

	graining_shown& graining_shown_of ( world::entity one );

}