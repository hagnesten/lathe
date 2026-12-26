#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/inks/inks.h"
#include "image/jpeg_chances/jpeg_chances.h"
#include "image/picture/picture.h"

#define JPEG_PARTS_MOST 4
#define JPEG_TABLES 4
#define JPEG_QUICK_BITS 9

namespace image {

	extern const uint8_t jpeg_order [ 64 ];

	struct jpeg_huffman {

		bool present = false;
		uint8_t counts [ 17 ] = { };
		uint8_t values [ 256 ] = { };
		int32_t least [ 17 ] = { };
		int32_t most [ 18 ] = { };
		int32_t first [ 17 ] = { };
		uint8_t quick_length [ 1 << JPEG_QUICK_BITS ] = { };
		uint8_t quick_value [ 1 << JPEG_QUICK_BITS ] = { };

	};

	struct jpeg_part {

		int32_t id = 0;
		int32_t wide = 1;
		int32_t high = 1;
		int32_t table = 0;
		int32_t dc_table = 0;
		int32_t ac_table = 0;
		int32_t blocks_wide = 0;
		int32_t blocks_high = 0;
		int32_t previous = 0;
		int32_t habit = 0;
		int32_t stride = 0;
		int32_t rows = 0;
		bool stepped = false;
		uint16_t steps [ 64 ] = { };
		stock::list < uint8_t > plane;
		stock::list < uint16_t > deep;
		stock::list < int16_t > coefficients;

	};

	struct jpeg_pass {

		int32_t first = 0;
		int32_t last = 63;
		int32_t high = 0;
		int32_t low = 0;

	};

	struct jpeg_reader {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t bits = 0;
		int32_t bit_count = 0;
		int32_t padding = 0;
		bool ended = false;
		bool progressive = false;
		bool chanced = false;
		bool exact = false;
		int32_t precision = 8;
		jpeg_chances chances;
		int32_t end_run = 0;
		jpeg_pass pass;
		uint16_t tables [ JPEG_TABLES ] [ 64 ] = { };
		jpeg_huffman dc [ JPEG_TABLES ];
		jpeg_huffman ac [ JPEG_TABLES ];
		jpeg_part parts [ JPEG_PARTS_MOST ];
		int32_t part_count = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t wide_most = 1;
		int32_t high_most = 1;
		int32_t mcus_wide = 0;
		int32_t mcus_high = 0;
		int32_t restart = 0;
		int32_t adobe = -1;
		int32_t turned = 1;
		int32_t profile_parts = 0;
		stock::list < uint8_t > profile;
		bool jfif = false;
		bool framed = false;
		bool scanned = false;

	};

	bool jpeg_is ( const uint8_t* data, int64_t size );

	status jpeg_read ( const uint8_t* data, int64_t size, picture& into );

	status jpeg_segments ( jpeg_reader& reader );

	status jpeg_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	status jpeg_huffman_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	bool jpeg_huffman_build ( jpeg_huffman& table );

	status jpeg_frame ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	status jpeg_scan ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	int32_t jpeg_turned ( const uint8_t* at, int32_t length );

	void jpeg_fill ( jpeg_reader& reader );

	int32_t jpeg_bits ( jpeg_reader& reader, int32_t count );

	int32_t jpeg_extend ( int32_t value, int32_t count );

	int32_t jpeg_decode ( jpeg_reader& reader, const jpeg_huffman& table );

	bool jpeg_unit_chanced ( jpeg_reader& reader, jpeg_part& part, int16_t* out );

	bool jpeg_block_dc ( jpeg_reader& reader, jpeg_part& part, int16_t* out );

	bool jpeg_block_ac ( jpeg_reader& reader, jpeg_part& part, int16_t* out );

	bool jpeg_block_refine ( jpeg_reader& reader, jpeg_part& part, int16_t* out );

	void jpeg_refine_one ( jpeg_reader& reader, int16_t& value );

	bool jpeg_unit ( jpeg_reader& reader, jpeg_part& part, int32_t block_x, int32_t block_y );

	void jpeg_inverse_line ( const float* in, int32_t in_step, float* out, int32_t out_step );

	void jpeg_inverse ( const int16_t* coefficients, const uint16_t* steps, uint8_t* out, int32_t stride );

	void jpeg_inverse_deep ( const int16_t* coefficients, const uint16_t* steps, uint16_t* out, int32_t stride );

	void jpeg_place ( const jpeg_reader& reader, jpeg_part& part, const int16_t* coefficients, int32_t block_x, int32_t block_y );

	bool jpeg_restart ( jpeg_reader& reader );

	int32_t jpeg_exact_step ( jpeg_reader& reader, jpeg_part& part );

	int32_t jpeg_exact_guess ( const uint16_t* at, int32_t stride, int32_t x, bool top, int32_t way, int32_t middle );

	bool jpeg_exact_scan ( jpeg_reader& reader, jpeg_part* const* chosen, int32_t count );

	void jpeg_spread ( const jpeg_reader& reader, const jpeg_part& part, int32_t y, uint8_t* out );

	void jpeg_spread_deep ( const jpeg_reader& reader, const jpeg_part& part, int32_t y, uint16_t* out );

	void jpeg_flatten ( jpeg_reader& reader );

	bool jpeg_luma ( const jpeg_reader& reader );

	status jpeg_colors_deep ( const jpeg_reader& reader, picture& into );

	status jpeg_colors ( jpeg_reader& reader, picture& into );

	void jpeg_colors_inked ( const inks_profile& profile, const uint8_t* const* lines, int32_t width, uint8_t* row );

	bool jpeg_turn ( int32_t turned, picture& into );

}