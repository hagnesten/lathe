#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "films/avc/bits/bits.h"
#include "films/avc/chances/chances.h"
#include "films/avc/words/words.h"
#include "films/picture/picture.h"

#define AVC_BLOCKS 16
#define AVC_CYCLE_MOST 255
#define AVC_GROUPS_MOST 8
#define AVC_LIST_MOST 32
#define AVC_MARKS_MOST 66
#define AVC_ORDERS_MOST 66
#define AVC_PICTURES 18
#define AVC_LOOKS_MOST 256
#define AVC_RULES_MOST 32
#define AVC_TOP 1
#define AVC_BOTTOM 2
#define AVC_BOTH 3

namespace films {

	enum class avc_kind : uint8_t {

		INSIDE_4,
		INSIDE_8,
		INSIDE_16,
		PLAIN,
		MOVED

	};

	enum class avc_slice_kind : uint8_t {

		P,
		B,
		I

	};

	enum class avc_coding : uint8_t {

		NONE,
		FRAME,
		MIXED,
		FIELDS

	};

	struct avc_move {

		int16_t x = 0;
		int16_t y = 0;

		bool operator == ( const avc_move& other ) const = default;

	};

	struct avc_square {

		avc_move moves [ 2 ] [ AVC_BLOCKS ];
		int32_t who [ 2 ] [ 4 ] = { };
		int32_t values = -1;
		int32_t slice = -1;
		int8_t refs [ 2 ] [ 4 ] = { };
		uint8_t counts [ 3 ] [ AVC_BLOCKS ] = { };
		uint16_t coded [ 3 ] = { };
		uint16_t solid = 0;
		int8_t modes [ AVC_BLOCKS ] = { };
		avc_kind kind = avc_kind::MOVED;
		uint8_t whole_mode = 0;
		uint8_t chroma_mode = 0;
		uint8_t pattern = 0;
		uint8_t middle = 0;
		uint8_t guessed = 0;
		int8_t quant = 0;
		int8_t chroma_quants [ 2 ] = { };
		bool field = false;
		bool wide = false;
		bool skipped = false;
		bool guessed_whole = false;
		bool untouched = false;

		bool inside ( ) const;

	};

	struct avc_steps {

		uint8_t moves [ 2 ] [ AVC_BLOCKS ] [ 2 ] = { };

	};

	struct avc_scales {

		uint8_t small [ 6 ] [ 16 ] = { };
		uint8_t wide [ 6 ] [ 64 ] = { };

	};

	enum class avc_list : uint8_t {

		AS_BEFORE,
		GIVEN,
		USUAL

	};

	struct avc_listing {

		bool set = false;
		avc_list kinds [ 12 ] = { };
		avc_scales scales;

	};

	struct avc_rules {

		bool set = false;
		int32_t profile = 0;
		int32_t chroma = 1;
		int32_t depth = 8;
		int32_t chroma_depth = 8;
		bool exact = false;
		avc_listing listing;
		int32_t number_bits = 4;
		int32_t order_kind = 0;
		int32_t order_bits = 4;
		bool order_still = false;
		int32_t order_unkept = 0;
		int32_t order_between = 0;
		int32_t order_count = 0;
		int32_t orders [ AVC_CYCLE_MOST ] = { };
		int32_t kept = 0;
		bool gaps = false;
		int32_t across = 0;
		int32_t rows = 0;
		int32_t down = 0;
		bool frames_only = true;
		bool mixed = false;
		bool coarse = false;
		int32_t left = 0;
		int32_t right = 0;
		int32_t top = 0;
		int32_t bottom = 0;
		int32_t space = 0;
		bool full = false;

	};

	struct avc_looks {

		bool set = false;
		int32_t rules = 0;
		bool by_chance = false;
		bool order_more = false;
		int32_t groups = 1;
		int32_t group_kind = 0;
		int32_t group_runs [ AVC_GROUPS_MOST ] = { };
		int32_t group_from [ AVC_GROUPS_MOST ] = { };
		int32_t group_to [ AVC_GROUPS_MOST ] = { };
		bool group_back = false;
		int32_t group_rate = 0;
		stock::list < uint8_t > group_map;
		int32_t counts [ 2 ] = { };
		bool weighted = false;
		int32_t weighted_both = 0;
		int32_t quant = 0;
		int32_t offsets [ 2 ] = { };
		bool smooth_control = false;
		bool inside_only = false;
		bool spare = false;
		bool wide = false;
		avc_listing listing;

	};

	struct avc_order {

		int32_t kind = 0;
		int32_t value = 0;

	};

	struct avc_mark {

		int32_t kind = 0;
		int32_t number = 0;
		int32_t place = 0;

	};

	struct avc_weight {

		int32_t weight = 0;
		int32_t offset = 0;

	};

	struct avc_source {

		int32_t picture = -1;
		int32_t parts = 0;

		bool operator == ( const avc_source& other ) const = default;

	};

	struct avc_head {

		int32_t unit = 0;
		int32_t keep = 0;
		bool fresh = false;
		int32_t first = 0;
		avc_slice_kind kind = avc_slice_kind::I;
		int32_t looks = 0;
		int32_t plane = 0;
		int32_t number = 0;
		int32_t parts = AVC_BOTH;
		int32_t fresh_id = 0;
		int32_t order = 0;
		int32_t order_step = 0;
		int32_t order_steps [ 2 ] = { };
		bool even = false;
		int32_t counts [ 2 ] = { };
		int32_t order_counts [ 2 ] = { };
		avc_order orders [ 2 ] [ AVC_ORDERS_MOST ];
		int32_t weight_bits [ 2 ] = { };
		avc_weight weights [ 2 ] [ AVC_LIST_MOST ] [ 3 ];
		bool weighted = false;
		bool far = false;
		bool marked = false;
		int32_t mark_count = 0;
		avc_mark marks [ AVC_MARKS_MOST ];
		int32_t chance_set = 0;
		int32_t quant = 0;
		int32_t smooth = 0;
		int32_t smooth_a = 0;
		int32_t smooth_b = 0;
		int32_t group_step = 0;

	};

	struct avc_slice {

		avc_head head;
		avc_source lists [ 2 ] [ AVC_LIST_MOST ];

	};

	struct avc_picture {

		stock::list < uint16_t > planes [ 3 ];
		stock::list < avc_square > squares;
		int32_t orders [ 2 ] = { };
		int32_t number = 0;
		int32_t wrapped = 0;
		int32_t place = 0;
		int32_t serial = 0;
		int32_t near = 0;
		int32_t far = 0;
		int32_t parts = 0;
		avc_coding coding = avc_coding::NONE;
		bool missing = false;

		int32_t order ( int32_t of ) const;

	};

	struct avc_past {

		int32_t high = 0;
		int32_t low = 0;
		int32_t offset = 0;
		int32_t number = 0;
		int32_t kept_number = 0;

	};

	struct avc_turns {

		int32_t small [ 6 ] [ 6 ] [ 16 ] = { };
		int32_t wide [ 6 ] [ 6 ] [ 64 ] = { };
		avc_scales made;
		bool ready = false;

	};

	struct avc_spot {

		int32_t square = -1;
		int32_t x = 0;
		int32_t y = 0;

	};

	struct avc_near {

		avc_move move;
		int32_t ref = -2;

	};

	struct avc_walk {

		avc_bits bits;
		avc_chances chances;
		int32_t slice = 0;
		int32_t at = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t beside [ 4 ] = { };
		int32_t quant = 0;
		int32_t skips = -1;
		bool stepped = false;
		bool ended = false;
		bool damaged = false;
		bool field = false;
		bool peeked = false;
		bool peeked_skip = false;
		bool field_known = false;
		const avc_slice* rules = nullptr;
		avc_square* square = nullptr;
		avc_steps* steps = nullptr;

	};

	struct avc_decoder {

		avc_rules rules [ AVC_RULES_MOST ];
		avc_looks looks [ AVC_LOOKS_MOST ];
		avc_rules now;
		avc_looks look;
		avc_words words;
		avc_picture pictures [ AVC_PICTURES ];
		avc_turns turns;
		avc_past past;
		stock::list < avc_slice* > slices;
		int32_t slice_count = 0;
		avc_square* squares = nullptr;
		stock::list < avc_steps > steps;
		stock::list < int32_t > values;
		stock::list < uint8_t > groups;
		stock::list < uint8_t > unit;
		int32_t length_size = 0;
		int32_t current = -1;
		int32_t parts = 0;
		int32_t first = 0;
		int32_t rows = 0;
		int32_t done = 0;
		int32_t cut = 0;
		int64_t reached = 0;
		int32_t slack = 0;
		int32_t serial = 0;
		int32_t far_most = -1;
		int32_t strides [ 3 ] = { };
		int32_t chroma_wide = 0;
		int32_t chroma_high = 0;
		bool mixed = false;
		bool begun = false;
		bool open = false;
		raw_picture shown;

		avc_decoder ( ) = default;
		avc_decoder ( const avc_decoder& ) = delete;
		avc_decoder& operator = ( const avc_decoder& ) = delete;
		~avc_decoder ( );

	};

}