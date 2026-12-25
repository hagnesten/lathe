#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/schedule/schedule.h"
#include "world/links/transforms/transforms.h"
#include "play/tiling/tiling.h"
#include "sdk/lathe/lathe.h"

#define TILEWALKING_SYSTEM "lathe_tile_navigation"
#define TILEWALKING_STEP ( 1.0 / 60.0 )
#define TILEWALKING_SIDE 10
#define TILEWALKING_CORNER 14
#define TILEWALKING_CELLS_MOST 4194304
#define TILEWALKING_CLOSE 0.001f
#define TILEWALKING_TURN_LEAST 0.01f

namespace play {

	struct tilewalking_ground {

		world::entity one;
		tiling_map map;
		const tilework_rules* rules = nullptr;
		world::placed_transform placed;
		uint64_t version = 0;
		bool usable = false;

	};

	struct tilewalking_spot {

		int32_t cost = 0;
		int32_t cell = 0;

	};

	struct tilewalking_search {

		stock::list < int32_t > best;
		stock::list < int32_t > from;
		stock::list < tilewalking_spot > heap;
		stock::list < int32_t > cells;

	};

	struct tilewalking_walker {

		world::entity one;
		lathe::nav_agent_2d agent;
		stock::vector3d at;
		stock::vector3d began;
		stock::list < stock::vector2 > path;
		bool path_changed = false;
		bool placed = false;

	};

	void tilewalking_add ( world::schedule& plan, const world::type_registry* types = nullptr );

	void tilewalking_tick ( world::system_context& context );

	void tilewalking_step ( world::world& in, float step );

	int32_t tilewalking_ground_of ( const world::world& in, const lathe::nav_agent_2d& agent, stock::list < tilewalking_ground >& grounds );

	int32_t tilewalking_ground_add ( const world::world& in, world::entity one, stock::list < tilewalking_ground >& grounds );

	uint64_t tilewalking_version ( const tilewalking_ground& ground );

	bool tilewalking_open ( const tilewalking_ground& ground, int32_t x, int32_t y );

	int32_t tilewalking_guess ( const tiling_map& map, bool diagonal, int32_t from, int32_t to );

	void tilewalking_push ( stock::list < tilewalking_spot >& heap, tilewalking_spot made );

	tilewalking_spot tilewalking_pop ( stock::list < tilewalking_spot >& heap );

	bool tilewalking_before ( const tilewalking_spot& a, const tilewalking_spot& b );

	bool tilewalking_find ( const tilewalking_ground& ground, bool diagonal, int32_t from, int32_t to, tilewalking_search& search );

	void tilewalking_plan ( const tilewalking_ground& ground, tilewalking_search& search, tilewalking_walker& walker );

	bool tilewalking_cell ( const tilewalking_ground& ground, double x, double y, int32_t& cell );

	bool tilewalking_reaches ( const tilewalking_walker& walker );

	float tilewalking_left ( const tilewalking_walker& walker );

	void tilewalking_walk ( tilewalking_walker& walker, float step );

	void tilewalking_write ( world::world& in, tilewalking_walker& walker );

	bool tilewalking_path ( const world::world& in, world::entity agent, stock::list < stock::vector2 >& out );

	bool tilewalking_lines ( const world::world& in, world::entity agent, stock::list < stock::vector3d >& out );

}