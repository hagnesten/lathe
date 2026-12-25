#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/avc/chances/chances.h"
#include "films/hevc/tables/starts/starts.h"
#include "films/picture/picture.h"

#define HEVC_CHROMA_STEPS 6
#define HEVC_LIST_MOST 16
#define HEVC_LOOKS_MOST 64
#define HEVC_PARTS_MOST 64
#define HEVC_PAST_MOST 16
#define HEVC_PAST_SETS 65
#define HEVC_PICTURES 18
#define HEVC_RULES_MOST 16
#define HEVC_FAR_MOST 33
#define HEVC_STATS 4
#define HEVC_WEIGHTS 1360

#define HEVC_SPOT_INSIDE 1
#define HEVC_SPOT_SKIPPED 2
#define HEVC_SPOT_EXACT 4
#define HEVC_SPOT_CODED 8

#define HEVC_EDGE_LEFT_TURN 1
#define HEVC_EDGE_LEFT_MOVE 2
#define HEVC_EDGE_TOP_TURN 4
#define HEVC_EDGE_TOP_MOVE 8

#define HEVC_TASK_STILL 1
#define HEVC_TASK_EXACT 2
#define HEVC_TASK_ADD_ACROSS 4
#define HEVC_TASK_ADD_DOWN 8
#define HEVC_TASK_TURNED 16
#define HEVC_TASK_SHORT 32

namespace films {

	enum class hevc_slice_kind : uint8_t {

		B,
		P,
		I

	};

	enum class hevc_work : uint8_t {

		MOVE,
		INSIDE,
		CHANGE,
		PLAIN

	};

	enum class hevc_offset_kind : uint8_t {

		NONE,
		BAND,
		EDGE

	};

	struct hevc_move {

		int16_t x = 0;
		int16_t y = 0;

		bool operator == ( const hevc_move& other ) const = default;

	};

	struct hevc_motion {

		hevc_move moves [ 2 ];
		int8_t refs [ 2 ] = { -1, -1 };

		bool operator == ( const hevc_motion& other ) const = default;

	};

	struct hevc_spot {

		int8_t quant = 0;
		uint8_t mode = 1;
		uint8_t depth = 0;
		uint8_t marks = 0;
		uint8_t edges = 0;

	};

	struct hevc_scales {

		uint8_t lists [ 4 ] [ 6 ] [ 64 ] = { };
		uint8_t firsts [ 2 ] [ 6 ] = { };

	};

	struct hevc_past_set {

		int32_t counts [ 2 ] = { };
		int32_t steps [ 2 ] [ HEVC_PAST_MOST ] = { };
		bool used [ 2 ] [ HEVC_PAST_MOST ] = { };

	};

	struct hevc_rules {

		bool set = false;
		int32_t chroma = 1;
		int32_t depth = 8;
		int32_t width = 0;
		int32_t height = 0;
		int32_t left = 0;
		int32_t right = 0;
		int32_t top = 0;
		int32_t bottom = 0;
		int32_t order_bits = 4;
		int32_t unit_small = 3;
		int32_t unit = 4;
		int32_t turn_small = 2;
		int32_t turn_big = 5;
		int32_t across = 0;
		int32_t down = 0;
		int32_t splits_moved = 0;
		int32_t splits_inside = 0;
		bool scaled = false;
		hevc_scales scales;
		bool uneven = false;
		bool offsets = false;
		bool plain = false;
		int32_t plain_depths [ 2 ] = { };
		int32_t plain_small = 0;
		int32_t plain_big = 0;
		bool plain_kept = false;
		int32_t set_count = 0;
		hevc_past_set sets [ HEVC_PAST_SETS ];
		bool far = false;
		int32_t far_count = 0;
		int32_t far_orders [ HEVC_FAR_MOST ] = { };
		bool far_used [ HEVC_FAR_MOST ] = { };
		bool past_moves = false;
		bool strong = false;
		int32_t space = 0;
		bool full = false;
		bool turned = false;
		bool still_context = false;
		bool add_silent = false;
		bool add_told = false;
		bool smooth_off = false;
		bool fine_offsets = false;
		bool stats = false;

	};

	struct hevc_looks {

		bool set = false;
		int32_t rules = 0;
		bool dependent = false;
		bool shown_told = false;
		int32_t spare_bits = 0;
		bool signs_hidden = false;
		bool chance_told = false;
		int32_t counts [ 2 ] = { };
		int32_t quant = 0;
		bool inside_only = false;
		bool still = false;
		int32_t still_most = 2;
		bool quant_told = false;
		int32_t quant_depth = 0;
		int32_t offsets [ 2 ] = { };
		bool offsets_told = false;
		bool weighted = false;
		bool weighted_both = false;
		bool exact = false;
		bool tiled = false;
		bool rows_apart = false;
		int32_t columns = 1;
		int32_t rows = 1;
		bool even = true;
		int32_t widths [ HEVC_PARTS_MOST ] = { };
		int32_t heights [ HEVC_PARTS_MOST ] = { };
		bool across_tiles = true;
		bool across_slices = false;
		bool smooth_told = false;
		bool smooth_off = false;
		int32_t smooth_b = 0;
		int32_t smooth_t = 0;
		bool scaled = false;
		hevc_scales scales;
		bool lists_told = false;
		int32_t merge_level = 2;
		bool head_more = false;
		bool cross = false;
		bool chroma_told = false;
		int32_t chroma_depth = 0;
		int32_t chroma_count = 0;
		int32_t chroma_steps [ 2 ] [ HEVC_CHROMA_STEPS ] = { };
		int32_t offset_scales [ 2 ] = { };

	};

	struct hevc_weight {

		int32_t weight = 0;
		int32_t offset = 0;

	};

	struct hevc_far {

		int32_t order = 0;
		int32_t cycles = 0;
		bool used = false;
		bool whole = false;

	};

	struct hevc_head {

		int32_t type = 0;
		int32_t layer = 0;
		bool first = false;
		bool dependent = false;
		int32_t at = 0;
		int32_t looks = 0;
		hevc_slice_kind kind = hevc_slice_kind::I;
		bool shown = true;
		int32_t order = 0;
		hevc_past_set past;
		int32_t far_count = 0;
		hevc_far far [ HEVC_FAR_MOST ];
		bool past_moves = false;
		bool offsets_luma = false;
		bool offsets_chroma = false;
		int32_t counts [ 2 ] = { };
		bool listed [ 2 ] = { };
		int32_t entries [ 2 ] [ HEVC_LIST_MOST ] = { };
		bool second_still = false;
		bool chance_flip = false;
		int32_t beside_list = 0;
		int32_t beside_ref = 0;
		int32_t weight_bits [ 2 ] = { };
		hevc_weight weights [ 2 ] [ HEVC_LIST_MOST ] [ 3 ];
		bool weighted = false;
		int32_t merges = 5;
		int32_t quant = 0;
		int32_t offsets [ 2 ] = { };
		bool chroma_told = false;
		bool smooth_off = false;
		int32_t smooth_b = 0;
		int32_t smooth_t = 0;
		bool across = false;

	};

	struct hevc_names {

		int32_t orders [ 2 ] [ HEVC_LIST_MOST ] = { };
		bool far [ 2 ] [ HEVC_LIST_MOST ] = { };

	};

	struct hevc_slice {

		hevc_head head;
		hevc_names names;
		int32_t pictures [ 2 ] [ HEVC_LIST_MOST ] = { };
		int32_t beside = -1;
		bool backward = false;

	};

	struct hevc_picture {

		stock::list < uint16_t > planes [ 3 ];
		stock::list < hevc_motion > motions;
		stock::list < int32_t > slices;
		stock::list < hevc_names > names;
		int32_t order = 0;
		int32_t serial = 0;
		bool near = false;
		bool far = false;

	};

	struct hevc_task {

		uint16_t x = 0;
		uint16_t y = 0;
		hevc_work work = hevc_work::MOVE;
		uint8_t plane = 0;
		uint8_t size = 0;
		uint8_t mode = 0;
		uint8_t marks = 0;
		uint8_t quant = 0;
		int8_t scale = 0;
		uint8_t matrix = 0;
		int32_t count = 0;
		int32_t values = 0;

	};

	struct hevc_offset {

		hevc_offset_kind kind = hevc_offset_kind::NONE;
		uint8_t band = 0;
		uint8_t way = 0;
		int16_t values [ 5 ] = { };

	};

	struct hevc_tree {

		int32_t slice = -1;
		int32_t address = -1;
		int32_t first = 0;
		int32_t count = 0;
		bool exact = false;
		bool damaged = false;
		hevc_offset offsets [ 3 ];

	};

	struct hevc_saved {

		uint8_t states [ HEVC_CHANCES ] = { };
		uint8_t stats [ HEVC_STATS ] = { };

	};

	struct hevc_walk {

		avc_bits bits;
		avc_chances chances;
		uint8_t stats [ HEVC_STATS ] = { };
		const hevc_slice* rules = nullptr;
		int32_t slice = 0;
		int32_t address = 0;
		int32_t at = 0;
		int32_t tree_x = 0;
		int32_t tree_y = 0;
		hevc_tree* tree = nullptr;
		int32_t last_quant = 0;
		int32_t quant = 0;
		int32_t quant_guess = 0;
		int32_t quant_step = 0;
		bool quant_known = false;
		bool quant_fresh = false;
		bool chroma_known = false;
		int32_t chroma_extra [ 2 ] = { };
		int32_t x = 0;
		int32_t y = 0;
		int32_t size = 0;
		int32_t part = 0;
		int32_t splits = 0;
		bool inside = false;
		bool exact = false;
		uint8_t modes [ 4 ] = { };
		uint8_t chroma_modes [ 4 ] = { };
		uint8_t chroma_told [ 4 ] = { };
		bool ended = false;
		bool damaged = false;

	};

	struct hevc_past {

		int32_t low = 0;
		int32_t high = 0;
		bool fresh = true;
		bool leaving = false;

	};

	struct hevc_decoder {

		hevc_rules rules [ HEVC_RULES_MOST ];
		hevc_looks looks [ HEVC_LOOKS_MOST ];
		hevc_rules now;
		hevc_looks look;
		hevc_picture pictures [ HEVC_PICTURES ];
		hevc_past past;
		stock::list < hevc_slice* > slices;
		int32_t slice_count = 0;
		stock::list < hevc_spot > spots;
		stock::list < hevc_tree > trees;
		stock::list < hevc_task > tasks;
		stock::list < uint32_t > values;
		stock::list < int32_t > tile_order;
		stock::list < int32_t > tile_place;
		stock::list < int32_t > tiles;
		stock::list < int32_t > tile_left;
		stock::list < int32_t > tile_top;
		stock::list < int32_t > turns;
		int32_t turns_across = 0;
		uint8_t weights [ 6 ] [ HEVC_WEIGHTS ] = { };
		hevc_saved saved_row;
		hevc_saved saved_part;
		stock::list < uint8_t > unit;
		stock::list < uint16_t > before [ 3 ];
		int32_t length_size = 0;
		int32_t current = -1;
		int32_t serial = 0;
		int32_t across = 0;
		int32_t down = 0;
		int32_t strides [ 3 ] = { };
		int32_t shift_across = 0;
		int32_t shift_down = 0;
		int32_t near_before = 0;
		int32_t near_after = 0;
		int32_t near_far = 0;
		int32_t candidates [ HEVC_PAST_MOST * 3 ] = { };
		int32_t last_quant = 0;
		int32_t laid = -1;
		bool open = false;
		bool begun = false;
		bool shown_now = false;
		raw_picture shown;

		hevc_decoder ( ) = default;
		hevc_decoder ( const hevc_decoder& ) = delete;
		hevc_decoder& operator = ( const hevc_decoder& ) = delete;
		~hevc_decoder ( );

	};

}