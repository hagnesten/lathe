#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "world/world/world.h"
#include "world/links/transforms/transforms.h"
#include "code/loader/host/host.h"
#include "play/drawing/drawing.h"
#include "play/tilework/tilework.h"

#define TILING_HEAD 4
#define TILING_DRAWN_MOST 262144
#define TILING_OVERLAP 0.0625f
#define TILING_SHEET_STEPS 32768.0f
#define TILING_FLIP_X 1u
#define TILING_FLIP_Y 2u
#define TILING_FLIP_DIAGONAL 4u
#define TILING_NOTHING 0
#define TILING_WHOLE 1
#define TILING_FORMED 2

namespace play {

	struct tiling_map {

		const char* picture = nullptr;
		const char* rules = nullptr;
		const uint8_t* cells = nullptr;
		const uint8_t* flips = nullptr;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float cell [ 2 ] = { 1.0f, 1.0f };
		float art [ 2 ] = { 1.0f, 1.0f };
		uint32_t grid = lathe::GRID_2D_SQUARE;
		uint32_t columns = 1;
		uint32_t rows = 1;
		uint32_t width = 0;
		uint32_t height = 0;
		uint32_t stored_width = 0;
		uint32_t stored_height = 0;
		bool smooth = false;
		bool solid = false;
		bool joined = false;
		bool placed = false;
		uint32_t layer = 0;

	};

	struct tiling_rect {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct tiling_solid {

		double x = 0.0;
		double y = 0.0;
		stock::vector2 corners [ TILEWORK_CORNERS_MOST ];
		int32_t count = 0;
		bool box = false;

	};

	struct tiling_range {

		int64_t first_x = 0;
		int64_t first_y = 0;
		int64_t last_x = 0;
		int64_t last_y = 0;

	};

	bool tiling_read ( const world::world& in, world::entity one, tiling_map& out );

	const tilework_rules* tiling_rules ( const tiling_map& map );

	uint32_t tiling_at ( const tiling_map& map, int32_t x, int32_t y );

	uint32_t tiling_flip_at ( const tiling_map& map, int32_t x, int32_t y );

	void tiling_turn ( uint32_t flips, bool& flip_x, bool& flip_y, int32_t& quarter );

	bool tiling_set ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t value );

	void tiling_lay ( world::world& in, world::entity one, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t value );

	bool tiling_neighbor ( const tiling_map& map, int32_t row, int32_t column, int32_t& x, int32_t& y );

	void tiling_around ( const tiling_map& map, const tilework_rules& rules, int32_t blend, int32_t x, int32_t y, tilework_around& out );

	void tiling_refit ( world::world& in, world::entity one, int32_t first_x, int32_t first_y, int32_t last_x, int32_t last_y );

	bool tiling_hex ( const tiling_map& map );

	void tiling_middle ( const tiling_map& map, double x, double y, double& lx, double& ly );

	int32_t tiling_outline ( const tiling_map& map, int32_t width, int32_t height, stock::vector2* out );

	void tiling_bounds ( const tiling_map& map, tiling_solid& out );

	void tiling_place ( const world::placed_transform& placed, double lx, double ly, double& wx, double& wy );

	bool tiling_unplace ( const world::placed_transform& placed, double wx, double wy, double& lx, double& ly );

	bool tiling_cell_of ( const tiling_map& map, const world::placed_transform& placed, double wx, double wy, int32_t& x, int32_t& y );

	void tiling_cell_center ( const tiling_map& map, const world::placed_transform& placed, int32_t x, int32_t y, double& wx, double& wy );

	tiling_range tiling_visible ( const tiling_map& map, double low_x, double low_y, double high_x, double high_y );

	bool tiling_stood_for ( const tiling_map& map, const tilework_rules* rules, uint32_t tile );

	void tiling_pictures ( const world::world& in, world::entity one, const world::placed_transform& placed, const drawing_frame& frame, stock::list < code::module_picture >& out );

	void tiling_solid_rects ( const tiling_map& map, const tilework_rules* rules, stock::list < tiling_rect >& out, const tiling_range* within = nullptr );

	tiling_range tiling_stored ( const tiling_map& map, const tiling_range* within );

	void tiling_kinds ( const tilework_rules* rules, stock::list < uint8_t >& out );

	void tiling_row_kinds ( const tiling_map& map, const stock::list < uint8_t >& kinds, int32_t x, int32_t y, int32_t count, uint8_t* out );

	void tiling_cover ( stock::list < uint8_t >& free, int32_t across, int32_t down, bool joins, stock::list < tiling_rect >& out );

	void tiling_shapes ( const tiling_map& map, const stock::list < tiling_rect >& rects, stock::list < tiling_solid >& out );

	void tiling_drawn ( const tiling_map& map, stock::list < tiling_solid >& out );

	void tiling_solids ( const tiling_map& map, stock::list < tiling_solid >& out, const tiling_range* within = nullptr );

	int32_t tiling_form ( const tiling_map& map, const tilework_form& form, uint32_t flips, stock::vector2* out );

}