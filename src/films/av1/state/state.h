#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/picture/picture.h"
#include "films/av1/bits/bits.h"
#include "films/av1/chances/chances.h"

#define AV1_SLOTS 8
#define AV1_FRAMES 9
#define AV1_REFS 7
#define AV1_REFS_ALL 8
#define AV1_NO_SLOT 7
#define AV1_SEGMENTS 8
#define AV1_FEATURES 8
#define AV1_SIDE_MOST 16384
#define AV1_TILES_ACROSS 64
#define AV1_TILES_DOWN 64
#define AV1_TILE_WIDE 4096
#define AV1_TILE_AREA 9437184
#define AV1_SQUARE 128
#define AV1_SQUARE_CELLS 32
#define AV1_POINTS_LUMA 14
#define AV1_POINTS_COLOR 10
#define AV1_WARP_ONE 65536
#define AV1_LEVELS 1024
#define AV1_LEVEL_STRIDE 36
#define AV1_LEVEL_ROOM 1296
#define AV1_PATCH 304
#define AV1_HALF_ROWS 263
#define AV1_EDGE 288
#define AV1_EDGE_START 16
#define AV1_STACK 8
#define AV1_SAMPLES 8

#define AV1_LAST 1
#define AV1_LAST2 2
#define AV1_LAST3 3
#define AV1_GOLDEN 4
#define AV1_BACK 5
#define AV1_BACK2 6
#define AV1_FAR 7

#define AV1_FEATURE_QUANT 0
#define AV1_FEATURE_SMOOTH 1
#define AV1_FEATURE_REF 5
#define AV1_FEATURE_SKIP 6
#define AV1_FEATURE_GLOBAL 7

#define AV1_BLOCK_4X4 0
#define AV1_BLOCK_8X8 3
#define AV1_BLOCK_32X32 9
#define AV1_BLOCK_64X64 12
#define AV1_BLOCK_128X128 15
#define AV1_NO_BLOCK 22

#define AV1_TX_4X4 0
#define AV1_TX_16X16 2
#define AV1_TX_32X32 3
#define AV1_TX_64X64 4
#define AV1_TX_16X32 9
#define AV1_TX_32X16 10
#define AV1_TX_16X64 17
#define AV1_TX_64X16 18

#define AV1_TYPE_DCT 0
#define AV1_TYPE_NONE 9
#define AV1_TYPE_DOWN 10

#define AV1_MODE_FLAT 0
#define AV1_MODE_DOWN 1
#define AV1_MODE_ACROSS 2
#define AV1_MODE_TILTED 8
#define AV1_MODE_SMOOTH 9
#define AV1_MODE_SMOOTH_DOWN 10
#define AV1_MODE_SMOOTH_ACROSS 11
#define AV1_MODE_PAETH 12
#define AV1_MODE_SHARED 13
#define AV1_MODE_NEAREST 14
#define AV1_MODE_NEAR 15
#define AV1_MODE_GLOBAL 16
#define AV1_MODE_NEW 17
#define AV1_MODE_NEAREST_NEAREST 18
#define AV1_MODE_NEAR_NEAR 19
#define AV1_MODE_NEAREST_NEW 20
#define AV1_MODE_NEAR_NEW 22
#define AV1_MODE_NEW_NEAR 23
#define AV1_MODE_GLOBAL_GLOBAL 24
#define AV1_MODE_NEW_NEW 25

#define AV1_FILTER_BILINEAR 3
#define AV1_FILTER_PICKED 4

namespace films {

	enum class av1_kind : uint8_t {

		KEY,
		INTER,
		INTRA,
		SWITCH

	};

	enum class av1_warp_kind : uint8_t {

		NONE,
		SHIFT,
		TURN,
		FREE

	};

	enum class av1_mend_kind : uint8_t {

		NONE,
		WIENER,
		BOXES,
		PICKED

	};

	enum class av1_motion : uint8_t {

		PLAIN,
		OVERLAP,
		WARPED

	};

	enum class av1_blend : uint8_t {

		WEDGE,
		APART,
		EVEN,
		INTRA,
		DISTANCE

	};

	struct av1_move {

		int16_t row = 0;
		int16_t col = 0;

		bool operator == ( const av1_move& other ) const = default;

	};

	struct av1_layer {

		uint32_t covers = 0;
		bool timed = false;

	};

	struct av1_sequence {

		int32_t profile = 0;
		bool still = false;
		bool short_head = false;
		bool timed = false;
		bool even_time = false;
		bool modeled = false;
		int32_t removal_bits = 0;
		int32_t show_bits = 0;
		int32_t layer_count = 1;
		av1_layer layers [ 32 ];
		int32_t width_bits = 0;
		int32_t height_bits = 0;
		int32_t width = 0;
		int32_t height = 0;
		bool numbered = false;
		int32_t number_step_bits = 0;
		int32_t number_bits = 0;
		bool large = false;
		bool filled = false;
		bool edges = false;
		bool blends = false;
		bool masks = false;
		bool warps = false;
		bool two_filters = false;
		bool distances = false;
		bool fields = false;
		int32_t screen = 0;
		int32_t whole_moves = 0;
		int32_t order_bits = 0;
		bool grows = false;
		bool derings = false;
		bool mends = false;
		int32_t depth = 8;
		bool gray = false;
		int32_t space = 0;
		bool full = false;
		int32_t across = 1;
		int32_t down = 1;
		bool apart_quants = false;
		bool grainy = false;

	};

	struct av1_grain {

		bool on = false;
		int32_t seed = 0;
		int32_t luma_count = 0;
		uint8_t luma [ AV1_POINTS_LUMA ] [ 2 ] = { };
		bool from_luma = false;
		int32_t color_count [ 2 ] = { };
		uint8_t color [ 2 ] [ AV1_POINTS_COLOR ] [ 2 ] = { };
		int32_t scale = 0;
		int32_t reach = 0;
		int8_t luma_mix [ 24 ] = { };
		int8_t color_mix [ 2 ] [ 25 ] = { };
		int32_t mix_shift = 0;
		int32_t noise_shift = 0;
		int32_t color_scale [ 2 ] = { };
		int32_t luma_scale [ 2 ] = { };
		int32_t offset [ 2 ] = { };
		bool overlap = false;
		bool narrow = false;

	};

	struct av1_warp {

		av1_warp_kind kind = av1_warp_kind::NONE;
		int32_t terms [ 6 ] = { 0, 0, AV1_WARP_ONE, 0, 0, AV1_WARP_ONE };

	};

	struct av1_kept {

		int8_t ref_shifts [ AV1_REFS_ALL ] = { 1, 0, 0, 0, -1, 0, -1, -1 };
		int8_t mode_shifts [ 2 ] = { };
		bool features [ AV1_SEGMENTS ] [ AV1_FEATURES ] = { };
		int16_t values [ AV1_SEGMENTS ] [ AV1_FEATURES ] = { };
		av1_warp warps [ AV1_REFS_ALL ];

	};

	struct av1_head {

		av1_kind kind = av1_kind::KEY;
		bool intra = false;
		bool show = false;
		bool showable = false;
		bool repeat = false;
		int32_t repeated = 0;
		bool safe = false;
		bool still_chances = false;
		bool keep_chances = false;
		bool screen = false;
		bool whole_moves = false;
		bool own_size = false;
		int32_t order = 0;
		int32_t first = AV1_NO_SLOT;
		uint32_t refresh = 0;
		int32_t refs [ AV1_REFS ] = { };
		int32_t orders [ AV1_REFS_ALL ] = { };
		bool behind [ AV1_REFS_ALL ] = { };
		int32_t width = 0;
		int32_t height = 0;
		int32_t wide = 0;
		int32_t shrink = 8;
		int32_t cols = 0;
		int32_t rows = 0;
		bool copies = false;
		bool fine_moves = false;
		int32_t filter = 0;
		bool motions = false;
		bool field = false;
		int32_t tile_cols = 1;
		int32_t tile_rows = 1;
		int32_t tile_col_log = 0;
		int32_t tile_row_log = 0;
		int32_t col_starts [ AV1_TILES_ACROSS + 1 ] = { };
		int32_t row_starts [ AV1_TILES_DOWN + 1 ] = { };
		int32_t tile_kept = 0;
		int32_t tile_size_bytes = 0;
		int32_t quant = 0;
		int32_t quant_dc [ 3 ] = { };
		int32_t quant_ac [ 3 ] = { };
		bool matrices = false;
		int32_t matrix [ 3 ] = { };
		bool segments = false;
		bool segment_map = false;
		bool segment_guess = false;
		bool segment_first = false;
		int32_t segment_last = 0;
		bool quant_steps = false;
		int32_t quant_step_shift = 0;
		bool smooth_steps = false;
		int32_t smooth_step_shift = 0;
		bool smooth_apart = false;
		bool lossless [ AV1_SEGMENTS ] = { };
		bool all_lossless = false;
		int32_t smooth [ 4 ] = { };
		int32_t sharp = 0;
		bool shifted = false;
		int32_t dering_damp = 3;
		int32_t dering_bits = 0;
		int32_t dering_luma [ 8 ] [ 2 ] = { };
		int32_t dering_color [ 8 ] [ 2 ] = { };
		bool dering = false;
		av1_mend_kind mend [ 3 ] = { };
		int32_t mend_shift [ 3 ] = { };
		bool mends = false;
		bool sizes_picked = false;
		bool pairs = false;
		bool skip_pairs = false;
		int32_t skip_refs [ 2 ] = { };
		bool warps = false;
		bool few_types = false;
		av1_grain grain;

	};

	struct av1_block {

		int16_t row = 0;
		int16_t col = 0;
		uint8_t size = 0;
		uint8_t mode = 0;
		uint8_t color_mode = 0;
		uint8_t segment = 0;
		bool skip = false;
		bool skip_pair = false;
		bool inter = false;
		bool grouped = false;
		bool even = false;
		int8_t refs [ 2 ] = { 0, -1 };
		uint8_t filters [ 2 ] = { };
		uint8_t colors [ 2 ] = { };
		int8_t smooth [ 4 ] = { };
		av1_move moves [ 2 ];

	};

	struct av1_past {

		av1_move move;
		int8_t span = 0;

	};

	struct av1_mend {

		av1_mend_kind kind = av1_mend_kind::NONE;
		uint8_t set = 0;
		int8_t taps [ 2 ] [ 3 ] = { };
		int8_t boxes [ 2 ] = { };

	};

	struct av1_frame {

		raw_picture picture;
		av1_kind kind = av1_kind::KEY;
		bool showable = false;
		int32_t order = 0;
		int32_t orders [ AV1_REFS_ALL ] = { };
		int32_t wide = 0;
		int32_t cols = 0;
		int32_t rows = 0;
		stock::list < av1_past > past;
		stock::list < uint8_t > segments;
		av1_kept kept;
		av1_grain grain;
		av1_chances chances;

	};

	struct av1_scale {

		const raw_picture* from = nullptr;
		bool scaled = false;
		int32_t across = 0;
		int32_t down = 0;
		int32_t step_across = 0;
		int32_t step_down = 0;

	};

	struct av1_stack {

		av1_move moves [ AV1_STACK + 2 ] [ 2 ];
		int32_t weights [ AV1_STACK + 2 ] = { };
		int32_t count = 0;
		int32_t news = 0;
		bool found = false;
		av1_move global [ 2 ];
		int32_t still_context = 0;
		int32_t near_context = 0;
		int32_t new_context = 0;
		uint8_t further [ AV1_STACK + 2 ] = { };

	};

	struct av1_tile {

		av1_bits bits;
		av1_chances chances;
		const char* problem = nullptr;
		int32_t row_start = 0;
		int32_t row_end = 0;
		int32_t col_start = 0;
		int32_t col_end = 0;
		stock::list < uint8_t > above_levels [ 3 ];
		stock::list < uint8_t > above_signs [ 3 ];
		stock::list < uint8_t > above_same;
		stock::list < uint8_t > above_sizes;
		stock::list < uint16_t > above_colors [ 2 ];
		uint8_t left_levels [ 3 ] [ AV1_SQUARE_CELLS ] = { };
		uint8_t left_signs [ 3 ] [ AV1_SQUARE_CELLS ] = { };
		uint8_t left_same [ AV1_SQUARE_CELLS ] = { };
		uint8_t left_sizes [ AV1_SQUARE_CELLS ] = { };
		uint16_t left_colors [ 2 ] [ AV1_SQUARE_CELLS ] [ 8 ] = { };
		int8_t smooth [ 4 ] = { };
		av1_mend mend_near [ 3 ];
		int32_t quant = 0;
		bool steps_due = false;

		int32_t row = 0;
		int32_t col = 0;
		int32_t wide = 0;
		int32_t high = 0;
		av1_block* now = nullptr;
		const av1_block* above = nullptr;
		const av1_block* left = nullptr;
		bool above_color = false;
		bool left_color = false;
		bool has_color = false;
		bool lossless = false;
		bool copied = false;
		int32_t quants [ 3 ] [ 2 ] = { };
		int32_t tx = 0;
		int32_t tilt [ 2 ] = { };
		int32_t filled = -1;
		int32_t share [ 2 ] = { };
		av1_motion motion = av1_motion::PLAIN;
		av1_blend blend = av1_blend::EVEN;
		int32_t blend_mode = -1;
		int32_t wedge = 0;
		int32_t wedge_sign = 0;
		int32_t mask_sign = 0;
		av1_stack stack;
		int32_t samples [ AV1_SAMPLES ] [ 4 ] = { };
		int32_t sample_count = 0;
		int32_t samples_seen = 0;
		av1_warp warp;
		bool warp_good = false;
		uint16_t palette [ 3 ] [ 8 ] = { };
		uint8_t palette_map [ 2 ] [ 64 * 64 ] = { };
		uint8_t types [ AV1_SQUARE_CELLS ] [ AV1_SQUARE_CELLS ] = { };
		int32_t luma_right = 0;
		int32_t luma_bottom = 0;
		uint64_t done [ 3 ] [ AV1_SQUARE_CELLS + 2 ] = { };
		uint8_t leaves [ 64 ] = { };
		int32_t leaf_count = 0;
		int32_t level_rows = 0;
		int32_t level_cols = 0;

		int32_t levels [ AV1_LEVELS ] = { };
		uint8_t seen [ AV1_LEVEL_ROOM ] = { };
		int32_t turned [ 2 ] [ 64 * 64 ] = { };
		int16_t guesses [ 2 ] [ AV1_SQUARE * AV1_SQUARE ] = { };
		uint8_t mask [ AV1_SQUARE * AV1_SQUARE ] = { };
		uint16_t patch [ AV1_PATCH * AV1_PATCH ] = { };
		int16_t half [ AV1_SQUARE * AV1_HALF_ROWS ] = { };
		uint16_t edge_above [ AV1_EDGE ] = { };
		uint16_t edge_left [ AV1_EDGE ] = { };
		int16_t shared [ 32 * 32 ] = { };

	};

	struct av1_decoder {

		av1_sequence sequence;
		bool told = false;
		uint32_t layers = 0;
		int32_t temporal = 0;
		int32_t spatial = 0;
		av1_head head;
		bool head_seen = false;
		int32_t tiles_read = 0;
		av1_kept kept;
		av1_frame frames [ AV1_FRAMES ];
		int32_t slots [ AV1_SLOTS ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
		int32_t now = -1;
		bool broken = false;
		av1_chances chances;
		av1_warp warps_before [ AV1_REFS_ALL ];
		const uint8_t* segments_before = nullptr;
		av1_scale scales [ AV1_REFS_ALL ];
		stock::list < av1_block > blocks;
		stock::list < int32_t > grid;
		stock::list < uint8_t > sizes [ 2 ];
		stock::list < int8_t > derings;
		stock::list < av1_mend > mends [ 3 ];
		int32_t mend_cols [ 3 ] = { };
		int32_t mend_rows [ 3 ] = { };
		stock::list < av1_past > field;
		raw_picture dered;
		raw_picture grown [ 2 ];
		raw_picture mended;
		raw_picture noisy;
		stock::list < int16_t > noise [ 3 ];
		stock::list < av1_tile* > tiles;

	};

	inline constexpr uint8_t av1_wide_log [ 22 ] = { 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4, 4, 5, 5, 0, 2, 1, 3, 2, 4 };

	inline constexpr uint8_t av1_high_log [ 22 ] = { 0, 1, 0, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5, 4, 5, 2, 0, 3, 1, 4, 2 };

	inline constexpr uint8_t av1_wide_4 [ 22 ] = { 1, 1, 2, 2, 2, 4, 4, 4, 8, 8, 8, 16, 16, 16, 32, 32, 1, 4, 2, 8, 4, 16 };

	inline constexpr uint8_t av1_high_4 [ 22 ] = { 1, 2, 1, 2, 4, 2, 4, 8, 4, 8, 16, 8, 16, 32, 16, 32, 4, 1, 8, 2, 16, 4 };

	inline constexpr uint8_t av1_size_group [ 22 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 0, 0, 1, 1, 2, 2 };

	inline constexpr uint8_t av1_tx_wide_log [ 19 ] = { 2, 3, 4, 5, 6, 2, 3, 3, 4, 4, 5, 5, 6, 2, 4, 3, 5, 4, 6 };

	inline constexpr uint8_t av1_tx_high_log [ 19 ] = { 2, 3, 4, 5, 6, 3, 2, 4, 3, 5, 4, 6, 5, 4, 2, 5, 3, 6, 4 };

	inline bool av1_feature ( const av1_decoder& of, int32_t segment, int32_t feature ) {

		return of.head.segments && of.kept.features [ segment ] [ feature ];

	}

	inline bool av1_inside ( const av1_tile& tile, int32_t row, int32_t col ) {

		return col >= tile.col_start && col < tile.col_end && row >= tile.row_start && row < tile.row_end;

	}

	inline const av1_block* av1_block_at ( const av1_decoder& of, int32_t row, int32_t col ) {

		int32_t at = of.grid.data ( ) [ static_cast < int64_t > ( row ) * of.head.cols + col ];

		return at < 0 ? nullptr : of.blocks.data ( ) + at;

	}

	inline int32_t av1_order_gap ( const av1_decoder& of, int32_t a, int32_t b ) {

		if ( of.sequence.order_bits == 0 )
			return 0;

		int32_t gap = a - b;
		int32_t top = 1 << ( of.sequence.order_bits - 1 );

		return ( gap & ( top - 1 ) ) - ( gap & top );

	}

}