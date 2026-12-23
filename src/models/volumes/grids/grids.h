#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"

#define GRIDS_MAGIC 0x56444220ull
#define GRIDS_VERSION_LEAST 222
#define GRIDS_VERSION_MOST 225
#define GRIDS_IDENTITY 36
#define GRIDS_MOST 4096
#define GRIDS_WORDS_MOST 65536
#define GRIDS_FAR 8388608
#define GRIDS_BLOCK 512
#define GRIDS_BLOCKS_MOST 262144
#define GRIDS_TILES_MOST 4194304
#define GRIDS_ROOT_SHIFT 12
#define GRIDS_ZIPPED 1u
#define GRIDS_MASKED 2u
#define GRIDS_CHUNKED 4u

namespace models {

	enum class grid_filling : uint8_t {

		BEYOND,
		WITHIN,
		ONE_VALUE,
		CHOSEN,
		CHOSEN_ONE_VALUE,
		CHOSEN_TWO_VALUES,
		ALL

	};

	struct grid_entry {

		stock::text name;
		stock::text type;
		stock::text parent;
		int64_t at = 0;
		int64_t blocks = 0;
		int64_t end = 0;

	};

	struct grid_block {

		int32_t place [ 3 ] = { 0, 0, 0 };

	};

	struct grid {

		stock::text name;
		stock::text kind;
		double turning [ 16 ] = { 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0 };
		float beyond = 0.0f;
		stock::list < grid_block > blocks;
		stock::list < float > values;
		stock::table < uint64_t, int32_t > block_of;
		stock::table < uint64_t, float > small_tiles;
		stock::table < uint64_t, float > large_tiles;
		stock::table < uint64_t, float > root_tiles;

	};

	struct grids_file {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t packing = 0;
		int32_t width = 4;
		bool halved = false;
		int32_t tiles = 0;
		stock::list < grid_entry > entries;
		stock::list < uint8_t > plain;
		stock::list < float > numbers;
		stock::text problem;

	};

	bool grids_open ( const uint8_t* bytes, int64_t size, grids_file& out );

	bool grids_fail ( grids_file& file, const char* what );

	const uint8_t* grids_take ( grids_file& file, int64_t count );

	uint32_t grids_whole ( grids_file& file );

	int64_t grids_long ( grids_file& file );

	stock::text grids_words ( grids_file& file );

	bool grids_notes ( grids_file& file, stock::text& kind );

	bool grids_head ( grids_file& file, int32_t entry, grid& out );

	bool grids_place ( grids_file& file, grid& out );

	bool grids_read ( grids_file& file, int32_t entry, grid& out );

	bool grids_tree ( grids_file& file, const grid_entry& entry, grid& out );

	bool grids_root ( grids_file& file, grid& out );

	bool grids_branch ( grids_file& file, const int32_t* place, int32_t bits, grid& out );

	bool grids_leaf ( grids_file& file, const int32_t* place, grid& out );

	bool grids_values ( grids_file& file, const uint8_t* mask, int32_t count, float beyond );

	bool grids_unpack ( grids_file& file, int64_t wanted );

	float grids_number ( const uint8_t* at, int32_t width );

	bool grids_marked ( const uint8_t* mask, int32_t index );

	int32_t grids_marks ( const uint8_t* mask, int32_t count );

	bool grids_near ( const int32_t* place, int32_t side );

	uint64_t grids_key ( int32_t x, int32_t y, int32_t z );

	float grids_filling ( const grid& in, int32_t x, int32_t y, int32_t z );

}