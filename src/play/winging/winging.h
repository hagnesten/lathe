#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "sdk/lathe/lathe.h"

#define WINGING_SYSTEM "lathe_flyers"
#define WINGING_STEP ( 1.0 / 60.0 )
#define WINGING_PLANS 4
#define WINGING_SEARCH 6000
#define WINGING_CELL_LEAST 0.1f
#define WINGING_RADIUS_LEAST 0.02f
#define WINGING_CORNERS 256
#define WINGING_LOOK 0.25f
#define WINGING_PAUSE 1.0f
#define WINGING_SKIN 0.02f
#define WINGING_EAGER 1.2f
#define WINGING_TURN_LEAST 0.1f
#define WINGING_CORNER_LEAST 0.25f
#define WINGING_FAR 1000000

namespace play {

	struct winging_node {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		int32_t from = -1;
		float walked = 0.0f;

	};

	struct winging_step {

		float worth = 0.0f;
		int32_t order = 0;
		winging_node node;

	};

	struct winging_flyer {

		world::entity one;
		lathe::nav_flyer_3d made;
		stock::vector3 at;
		stock::vector3 began;
		stock::list < stock::vector3 > path;
		stock::vector3 push;
		bool path_changed = false;

	};

	void winging_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void winging_tick ( world::system_context& context );

	void winging_fly ( world::world& in, float step );

	bool winging_clear ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3 to, lathe::hit* met = nullptr );

	bool winging_reach ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3& to );

	uint64_t winging_key ( int32_t x, int32_t y, int32_t z );

	bool winging_find ( world::world& in, const winging_flyer& of, stock::vector3 from, stock::vector3 to, stock::list < stock::vector3 >& out );

	void winging_pull ( world::world& in, const winging_flyer& of, const stock::list < stock::vector3 >& rough, stock::list < stock::vector3 >& out );

	void winging_plan ( world::world& in, winging_flyer& of );

	void winging_watch ( world::world& in, winging_flyer& of );

	stock::vector3 winging_wanted ( winging_flyer& of, float step );

	void winging_move ( world::world& in, winging_flyer& of, stock::vector3 wanted, float step );

	void winging_part ( stock::list < winging_flyer >& all );

	void winging_write ( world::world& in, winging_flyer& of );

	bool winging_path ( const world::world& in, world::entity one, stock::list < stock::vector3 >& out );

}