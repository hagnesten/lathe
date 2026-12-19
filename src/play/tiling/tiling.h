#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "code/loader/host/host.h"
#include "play/drawing/drawing.h"

#define TILING_HEAD 4
#define TILING_DRAWN_MOST 262144
#define TILING_FLIP_X 1u
#define TILING_FLIP_Y 2u
#define TILING_FLIP_DIAGONAL 4u

namespace play {

	struct tiling_map {

		const char* picture = nullptr;
		const uint8_t* cells = nullptr;
		const uint8_t* flips = nullptr;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float cell [ 2 ] = { 1.0f, 1.0f };
		uint32_t columns = 1;
		uint32_t rows = 1;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t stored_width = 0;
		uint32_t stored_height = 0;
		bool smooth = false;
		bool solid = false;
		uint32_t layer = 0;

	};

	struct tiling_rect {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	bool tiling_read ( const world::world& in, world::entity one, tiling_map& out );

	uint32_t tiling_at ( const tiling_map& map, int32_t x, int32_t y );

	uint32_t tiling_flip_at ( const tiling_map& map, int32_t x, int32_t y );

	void tiling_turn ( uint32_t flips, bool& flip_x, bool& flip_y, int32_t& quarter );

	bool tiling_set ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t value );

	bool tiling_cell_of ( const tiling_map& map, const world::placed_transform& placed, double wx, double wy, int32_t& x, int32_t& y );

	void tiling_cell_center ( const tiling_map& map, const world::placed_transform& placed, double x, double y, double& wx, double& wy );

	void tiling_pictures ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < code::module_picture >& out );

	void tiling_solid_rects ( const tiling_map& map, stock::list < tiling_rect >& out );

}