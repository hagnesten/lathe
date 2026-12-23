#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/webp/tables/tables.h"

#define WEBP_LOSSY_HEAD 10
#define WEBP_SEGMENTS 4
#define WEBP_PARTS_MOST 8
#define WEBP_SQUARE 16
#define WEBP_BORDER 1
#define WEBP_BORDER_AFTER 4
#define WEBP_ABOVE_FIRST 127
#define WEBP_LEFT_FIRST 129
#define WEBP_PAST_MOST 4

namespace image {

	enum class webp_mode : int32_t {

		FLAT,
		SLOPE,
		DOWN,
		ACROSS,
		SPLIT

	};

	struct webp_odds {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t held = 0;
		uint32_t range = 255;
		int32_t bits = 0;
		int32_t past = 0;

		void begin ( const uint8_t* from, int64_t size );

		bool flag ( int32_t odds );

		uint32_t number ( int32_t count );

		int32_t signed_number ( int32_t count );

		int32_t change ( int32_t count );

	};

	struct webp_steps {

		int32_t luma [ 2 ] = { };
		int32_t mean [ 2 ] = { };
		int32_t chroma [ 2 ] = { };

	};

	struct webp_segment {

		int32_t step = 0;
		int32_t level = 0;
		webp_steps steps;

	};

	struct webp_square {

		uint8_t segment = 0;
		bool split = false;
		bool empty = false;

	};

	struct webp_plane {

		stock::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t stride = 0;

		void create ( int32_t wide, int32_t high );

		uint8_t* place ( int32_t x, int32_t y );

		const uint8_t* place ( int32_t x, int32_t y ) const;

	};

	struct webp_frame {

		int32_t width = 0;
		int32_t height = 0;
		int32_t across = 0;
		int32_t down = 0;
		webp_odds head;
		webp_odds parts [ WEBP_PARTS_MOST ];
		int32_t part_count = 1;
		bool segmented = false;
		bool segment_map = false;
		bool segment_exact = false;
		webp_segment segments [ WEBP_SEGMENTS ];
		uint8_t segment_odds [ 3 ] = { 255, 255, 255 };
		bool simple = false;
		int32_t level = 0;
		int32_t sharpness = 0;
		int32_t level_change = 0;
		int32_t split_change = 0;
		bool may_skip = false;
		int32_t skip_odds = 0;
		uint8_t odds [ WEBP_PLANES ] [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ];
		stock::list < uint8_t > above_modes;
		stock::list < uint8_t > above_filled;
		uint8_t left_modes [ 4 ] = { };
		uint8_t left_filled [ 9 ] = { };
		stock::list < webp_square > squares;
		webp_plane planes [ 3 ];

	};

	bool webp_lossy_size ( const uint8_t* bytes, int64_t size, int32_t& width, int32_t& height );

	status webp_lossy_read ( const uint8_t* bytes, int64_t size, picture& into );

	bool webp_frame_head ( const uint8_t* bytes, int64_t size, webp_frame& frame );

	void webp_frame_segments ( webp_frame& frame );

	void webp_frame_steps ( webp_frame& frame );

	bool webp_frame_parts ( const uint8_t* bytes, int64_t size, webp_frame& frame );

	void webp_square_read ( webp_frame& frame, int32_t x, int32_t y );

	uint8_t webp_segment_read ( webp_frame& frame );

	void webp_modes_read ( webp_frame& frame, int32_t x, webp_mode& luma, webp_mode& chroma, uint8_t* modes );

	void webp_square_skip ( webp_frame& frame, int32_t x, bool split );

	bool webp_square_tokens ( webp_frame& frame, webp_odds& in, int32_t x, const webp_steps& steps, bool split, int16_t* values );

	int32_t webp_tokens ( webp_odds& in, const uint8_t odds [ WEBP_BANDS ] [ WEBP_NEIGHBORS ] [ WEBP_TOKEN_ODDS ], int32_t first, int32_t neighbors, const int32_t* steps, int16_t* values );

	int32_t webp_token_large ( webp_odds& in, const uint8_t* odds );

	void webp_frame_colors ( const webp_frame& frame, picture& into );

}