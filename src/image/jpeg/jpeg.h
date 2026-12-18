#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define JPEG_SIDE_MOST 32768
#define JPEG_PARTS_MOST 4
#define JPEG_TABLES 4

namespace image {

	struct jpeg_huffman {

		bool present = false;
		uint8_t counts [ 17 ] = { };
		uint8_t values [ 256 ] = { };
		int32_t least [ 17 ] = { };
		int32_t most [ 18 ] = { };
		int32_t first [ 17 ] = { };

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
		stock::list < uint8_t > plane;

	};

	struct jpeg_reader {

		const uint8_t* data = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		uint32_t bits = 0;
		int32_t bit_count = 0;
		bool ended = false;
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
		bool framed = false;
		bool scanned = false;
		float basis [ 64 ] = { };

	};

	bool jpeg_is ( const uint8_t* data, int64_t size );

	status jpeg_read ( const uint8_t* data, int64_t size, picture& into );

	status jpeg_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	status jpeg_huffman_tables ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	void jpeg_huffman_build ( jpeg_huffman& table );

	status jpeg_frame ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	status jpeg_scan ( jpeg_reader& reader, const uint8_t* at, int32_t length );

	uint32_t jpeg_bit ( jpeg_reader& reader );

	int32_t jpeg_bits ( jpeg_reader& reader, int32_t count );

	int32_t jpeg_extend ( int32_t value, int32_t count );

	int32_t jpeg_decode ( jpeg_reader& reader, const jpeg_huffman& table );

	bool jpeg_block ( jpeg_reader& reader, jpeg_part& part, int32_t block_x, int32_t block_y );

	void jpeg_inverse ( const float* basis, const float* coefficients, uint8_t* out, int32_t stride );

	bool jpeg_restart ( jpeg_reader& reader );

	status jpeg_colors ( const jpeg_reader& reader, picture& into );

}