#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/vp9/bits/bits.h"
#include "films/vp9/chances/chances.h"

#define VP9_SLOTS 8
#define VP9_PICTURES 9
#define VP9_SEGMENTS 8
#define VP9_SIDE_MOST 16384
#define VP9_COLUMNS_MOST 64
#define VP9_ROWS_MOST 4
#define VP9_LEVELS 1024
#define VP9_SUPERBLOCK 64
#define VP9_PATCH 352
#define VP9_HALF_ROWS 336
#define VP9_FILTER_PICKED 4
#define VP9_SIZE_PICKED 4

#define VP9_MODE_NEAREST 10
#define VP9_MODE_NEAR 11
#define VP9_MODE_ZERO 12
#define VP9_MODE_NEW 13

#define VP9_BLOCK_8X8 3
#define VP9_BLOCK_16X16 6
#define VP9_BLOCK_64X64 12

#define VP9_FEATURE_QUANT 0
#define VP9_FEATURE_SMOOTH 1
#define VP9_FEATURE_REF 2
#define VP9_FEATURE_SKIP 3

namespace films {

	enum class vp9_references : uint8_t {

		ONE,
		TWO,
		PICKED

	};

	struct vp9_move {

		int16_t row = 0;
		int16_t col = 0;

	};

	struct vp9_block {

		uint8_t size = 0;
		uint8_t tx = 0;
		uint8_t mode = 0;
		uint8_t filter = 0;
		uint8_t segment = 0;
		bool skip = false;
		int8_t refs [ 2 ] = { };
		uint8_t parts [ 4 ] = { };
		vp9_move moves [ 2 ] [ 4 ];

	};

	struct vp9_picture {

		int32_t width = 0;
		int32_t height = 0;
		int32_t across = 0;
		int32_t down = 0;
		int32_t depth = 0;
		int32_t space = 0;
		bool full = false;
		int32_t strides [ 3 ] = { };
		stock::list < uint16_t > planes [ 3 ];

	};

	struct vp9_head {

		int32_t profile = 0;
		bool repeat = false;
		int32_t repeated = 0;
		bool key = false;
		bool show = false;
		bool safe = false;
		bool intra_only = false;
		bool intra = false;
		int32_t reset = 0;
		uint32_t refresh = 0;
		int32_t refs [ 3 ] = { };
		bool bias [ 4 ] = { };
		int32_t width = 0;
		int32_t height = 0;
		bool fine_moves = false;
		int32_t filter = 0;
		bool keep = false;
		bool still = false;
		int32_t context = 0;
		int32_t smooth = 0;
		int32_t sharp = 0;
		bool shifted = false;
		int32_t quant = 0;
		int32_t quant_y_dc = 0;
		int32_t quant_uv_dc = 0;
		int32_t quant_uv_ac = 0;
		bool lossless = false;
		bool segments = false;
		bool segment_map = false;
		bool segment_guess = false;
		uint8_t segment_tree [ 7 ] = { };
		uint8_t segment_same [ 3 ] = { };
		int32_t columns = 0;
		int32_t rows = 0;
		int32_t head_size = 0;
		int32_t tx = 0;
		vp9_references references = vp9_references::ONE;
		int32_t fixed = 0;
		int32_t varied [ 2 ] = { };

	};

	struct vp9_kept {

		int32_t depth = 8;
		int32_t across = 1;
		int32_t down = 1;
		int32_t space = 0;
		bool full = false;
		int32_t ref_shifts [ 4 ] = { };
		int32_t mode_shifts [ 2 ] = { };
		bool features [ VP9_SEGMENTS ] [ 4 ] = { };
		int32_t values [ VP9_SEGMENTS ] [ 4 ] = { };
		bool absolute = false;

	};

	struct vp9_scale {

		int32_t picture = -1;
		int64_t across = 0;
		int64_t down = 0;
		int32_t step_across = 16;
		int32_t step_down = 16;

	};

	struct vp9_tile {

		vp9_bits bits;
		vp9_counts counts;
		const char* problem = nullptr;
		int32_t col_start = 0;
		int32_t col_end = 0;
		uint8_t left_full [ 3 ] [ 16 ] = { };
		uint8_t left_partition [ 8 ] = { };
		uint8_t left_same [ 8 ] = { };
		int32_t row = 0;
		int32_t col = 0;
		vp9_block* now = nullptr;
		const vp9_block* above = nullptr;
		const vp9_block* left = nullptr;
		int32_t uv_mode = 0;
		vp9_move best [ 2 ];
		vp9_move nearest [ 2 ];
		vp9_move near [ 2 ];
		vp9_move found [ 2 ];
		int32_t found_count = 0;
		int32_t mode_context = 0;
		int32_t levels [ VP9_LEVELS ] = { };
		uint8_t sizes [ VP9_LEVELS ] = { };
		int32_t last_row = 0;
		int32_t last_col = 0;
		uint16_t patch [ VP9_PATCH * VP9_PATCH ] = { };
		uint16_t half [ VP9_SUPERBLOCK * VP9_HALF_ROWS ] = { };
		uint16_t guess [ 2 ] [ VP9_SUPERBLOCK * VP9_SUPERBLOCK ] = { };

	};

	struct vp9_decoder {

		vp9_head head;
		vp9_kept kept;
		vp9_picture pictures [ VP9_PICTURES ];
		int32_t slots [ VP9_SLOTS ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		int32_t now = -1;
		vp9_chances chances;
		vp9_chances saved [ 4 ];
		bool ready = false;
		bool broken = false;
		int32_t cols = 0;
		int32_t rows = 0;
		int32_t last_width = 0;
		int32_t last_height = 0;
		bool last_shown = false;
		bool last_key = false;
		bool last_fine = false;
		bool use_before = false;
		vp9_scale scales [ 3 ];
		int32_t quants [ VP9_SEGMENTS ] [ 2 ] [ 2 ] = { };
		uint8_t smooths [ VP9_SEGMENTS ] [ 4 ] [ 2 ] = { };
		stock::list < vp9_block > blocks;
		stock::list < vp9_block > blocks_before;
		stock::list < int32_t > grid;
		stock::list < int32_t > grid_before;
		stock::list < uint8_t > segments;
		stock::list < uint8_t > segments_before;
		stock::list < uint8_t > above_full [ 3 ];
		stock::list < uint8_t > above_partition;
		stock::list < uint8_t > above_same;
		stock::list < int16_t > near_levels [ 4 ] [ 3 ];
		uint8_t spread [ 256 ] [ 8 ] = { };
		stock::list < vp9_tile* > tiles;

	};

	inline constexpr uint8_t vp9_wide_4 [ 13 ] = { 1, 1, 2, 2, 2, 4, 4, 4, 8, 8, 8, 16, 16 };

	inline constexpr uint8_t vp9_high_4 [ 13 ] = { 1, 2, 1, 2, 4, 2, 4, 8, 4, 8, 16, 8, 16 };

	inline constexpr uint8_t vp9_wide_8 [ 13 ] = { 1, 1, 1, 1, 1, 2, 2, 2, 4, 4, 4, 8, 8 };

	inline constexpr uint8_t vp9_high_8 [ 13 ] = { 1, 1, 1, 1, 2, 1, 2, 4, 2, 4, 8, 4, 8 };

	inline constexpr uint8_t vp9_tx_most [ 15 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 0, 0 };

	inline constexpr uint8_t vp9_tx_of_mode [ 5 ] = { 0, 1, 2, 3, 3 };

	inline bool vp9_feature ( const vp9_decoder& of, int32_t segment, int32_t feature ) {

		return of.head.segments && of.kept.features [ segment ] [ feature ];

	}

}