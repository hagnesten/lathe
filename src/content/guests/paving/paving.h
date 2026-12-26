#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "content/guests/casting/casting.h"
#include "content/guests/turning/turning.h"

#define PAVING_SHEET_MOST 256
#define PAVING_SIDE_MOST 4096
#define PAVING_AREA_MOST 4194304ll
#define PAVING_CELLS_MOST 1048576
#define PAVING_LAYERS_MOST 32
#define PAVING_LOOSE_MOST 4096
#define PAVING_FAR 1000000
#define PAVING_CORNERS_MOST 8
#define PAVING_STEPS_MOST 64
#define PAVING_FLIP_X 1u
#define PAVING_FLIP_Y 2u
#define PAVING_FLIP_AXES 4u
#define PAVING_KEY_LAYER 40
#define PAVING_KEY_SOLID 39
#define PAVING_KEY_LOOSE 38
#define PAVING_MAP "Tilemap"
#define PAVING_DRAWN "TilemapRenderer"
#define PAVING_SOLID "TilemapCollider2D"
#define PAVING_GRID "Grid"

namespace content {

	enum class guest_lattice : uint8_t {

		SQUARE,
		DIAMOND,
		HEX_ROWS,
		HEX_COLUMNS

	};

	struct guest_floor {

		int32_t file = CENSUS_NONE;
		int32_t size [ 2 ] = { };
		int32_t margin = 0;
		int32_t spacing = 0;
		int32_t columns = 0;
		int32_t rows = 0;

	};

	struct guest_tile {

		int32_t file = CENSUS_NONE;
		int32_t stamp = CENSUS_NONE;
		int32_t floor = CENSUS_NONE;
		int32_t number = 0;
		int32_t form = 1;
		double pixels = 100.0;
		double pivot [ 2 ] = { 0.5, 0.5 };
		int32_t size [ 2 ] = { };
		bool smooth = true;
		bool fine = false;

	};

	struct guest_pose {

		double turn [ 4 ] = { 1.0, 0.0, 0.0, 1.0 };
		double shift [ 2 ] = { };
		uint8_t flips = 0;
		bool plain = true;

	};

	struct guest_cell {

		int32_t x = 0;
		int32_t y = 0;
		int32_t z = 0;
		int32_t tile = CENSUS_NONE;
		int32_t pose = 0;
		int32_t color = 0;
		int32_t form = 0;
		int32_t layer = CENSUS_NONE;

	};

	struct guest_layer {

		int32_t tile = CENSUS_NONE;
		int32_t color = 0;
		int32_t cells = 0;

	};

	struct guest_run {

		int32_t tile = CENSUS_NONE;
		double rate = 1.0;
		stock::list < int32_t > steps;

	};

	struct guest_paving {

		guest_turn& turn;
		const guest_part& part;
		uint64_t key = 0;
		guest_lattice lattice = guest_lattice::SQUARE;
		bool swapped = false;
		bool shown = false;
		bool solid = false;
		double cell [ 2 ] = { 1.0, 1.0 };
		double stride [ 2 ] = { 1.0, 1.0 };
		double anchor [ 2 ] = { 0.5, 0.5 };
		double tint [ 4 ] = { 1.0, 1.0, 1.0, 1.0 };
		int32_t children = 0;
		stock::list < guest_floor > floors;
		stock::list < guest_tile > tiles;
		stock::list < guest_pose > poses;
		stock::list < stock::vector4 > colors;
		stock::list < stock::list < stock::vector2 > > forms;
		stock::list < guest_cell > cells;
		stock::list < guest_layer > layers;
		stock::list < guest_run > runs;

	};

	bool paving_known ( const guest_part& part );

	const guest_part* paving_find ( const guest_turn& turn, const guest_stand& stand, const char* kind );

	void paving_put ( guest_turn& turn, const guest_stand& stand, uint64_t key );

	void paving_grid ( guest_paving& in, const guest_stand& stand );

	void paving_tiles ( guest_paving& in );

	void paving_tile ( guest_paving& in, const guest_link& link, guest_tile& out );

	int32_t paving_floor ( guest_paving& in, int32_t file, const guest_plate& plate, const guest_stamp& stamp );

	int32_t paving_number ( const guest_floor& floor, const guest_plate& plate, const guest_stamp& stamp );

	void paving_poses ( guest_paving& in );

	void paving_colors ( guest_paving& in );

	void paving_forms ( const guest_paving& in, stock::list < int32_t >& out );

	int32_t paving_form ( guest_paving& in, const guest_tile& tile, const guest_stamp& stamp );

	void paving_cells ( guest_paving& in );

	int32_t paving_layer ( guest_paving& in, const guest_cell& cell );

	void paving_runs ( guest_paving& in );

	void paving_point ( const guest_paving& in, double x, double y, double& out_x, double& out_y );

	void paving_corner ( const guest_paving& in, const guest_tile& tile, double& out_x, double& out_y );

	bool paving_range ( const guest_paving& in, int32_t layer, int32_t from [ 2 ], int32_t size [ 2 ] );

	bool paving_together ( const guest_paving& in );

	void paving_buffer ( guest_paving& in, uint64_t key, int32_t layer, const int32_t from [ 2 ], const int32_t size [ 2 ] );

	void paving_map ( guest_paving& in, uint64_t key, const int32_t from [ 2 ], const int32_t size [ 2 ], const double aside [ 2 ] );

	void paving_lay ( guest_paving& in, int32_t layer, bool together );

	void paving_solid ( guest_paving& in );

	void paving_loose ( guest_paving& in );

	void paving_rules ( guest_paving& in, uint64_t key, int32_t layer, bool together );

}