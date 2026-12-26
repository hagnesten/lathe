#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define BROTLI_FAST_BITS 9
#define BROTLI_LENGTH_MOST 15
#define BROTLI_SYMBOLS_MOST 704
#define BROTLI_TREES_MOST 256
#define BROTLI_KINDS 3
#define BROTLI_WINDOW_SPARE 16

namespace stock {

	struct brotli_step {

		uint16_t base;
		uint8_t extra;

	};

	struct brotli_code {

		uint16_t fast [ 1 << BROTLI_FAST_BITS ] = { };
		uint16_t counts [ BROTLI_LENGTH_MOST + 1 ] = { };
		list < uint16_t > symbols;
		int32_t only = -1;

		bool make ( const uint8_t* lengths, int32_t amount );

	};

	struct brotli_blocks {

		int32_t kinds = 1;
		int32_t now = 0;
		int32_t before = 1;
		int64_t left = 0;
		brotli_code which;
		brotli_code lengths;

	};

	struct brotli_reader {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t held = 0;
		int32_t held_bits = 0;
		int32_t spare = 0;
		int64_t most = 0;
		int64_t window = 0;
		int64_t start = 0;
		int64_t recent [ 4 ] = { 16, 15, 11, 4 };
		int32_t recent_at = 3;
		list < uint8_t >* out = nullptr;
		list < uint8_t > words;
		brotli_blocks blocks [ BROTLI_KINDS ];
		list < uint8_t > modes;
		list < uint8_t > maps [ 2 ];
		list < brotli_code > trees [ BROTLI_KINDS ];
		int32_t after_bits = 0;
		int32_t direct = 0;

		void fill ( );

		uint32_t bits ( int32_t amount );

		bool cut ( ) const;

		bool align ( );

		int32_t symbol ( const brotli_code& code );

		int32_t few ( );

		bool code ( brotli_code& made, int32_t symbols );

		bool code_simple ( uint8_t* lengths, int32_t symbols );

		bool code_lengths ( uint8_t* lengths, int32_t symbols, int32_t skipped );

		int64_t block_length ( brotli_blocks& of );

		bool block_next ( brotli_blocks& of );

		bool map ( list < uint8_t >& made, int32_t amount, int32_t& tree_count );

		int32_t context ( ) const;

		int64_t distance ( int32_t length, bool& fresh );

		bool copy ( int64_t distance, int32_t length, int64_t& left, bool fresh );

		bool settle ( );

		bool block ( int64_t length );

		bool stored ( int64_t length );

		bool read ( );

	};

	bool brotli_unpack ( const uint8_t* from, int64_t size, int64_t most, list < uint8_t >& out );

}