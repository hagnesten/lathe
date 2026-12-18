#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/huffman/huffman.h"
#include "stock/codecs/match/match.h"

#define DEFLATE_IN_MOST 1073741824ll
#define DEFLATE_WINDOW 32768
#define DEFLATE_BLOCK_TOKENS 24576
#define DEFLATE_STORED_MOST 65535
#define DEFLATE_LENGTH_SYMBOLS 286
#define DEFLATE_DISTANCE_SYMBOLS 30
#define DEFLATE_ORDER_SYMBOLS 19
#define DEFLATE_MATCH_MOST 258
#define DEFLATE_END_SYMBOL 256
#define DEFLATE_FAST_DEPTH 8
#define DEFLATE_FAST_ENOUGH 32
#define DEFLATE_THOROUGH_DEPTH 512

namespace stock {

	enum class deflate_level : int32_t {

		STORE,
		FAST,
		THOROUGH

	};

	struct deflate_token {

		uint16_t length = 0;
		uint16_t value = 0;

	};

	struct deflate_lookup {

		uint8_t length_symbol [ DEFLATE_MATCH_MOST + 1 ] = { };

	};

	constexpr deflate_lookup deflate_lookup_make ( ) {

		deflate_lookup made;
		int32_t length = 3;

		for ( int32_t i = 0; i < 28; i++ ) {

			int32_t extra = i < 8 ? 0 : ( i - 4 ) / 4;

			for ( int32_t step = 0; step < ( 1 << extra ) && length <= DEFLATE_MATCH_MOST; step++ )
				made.length_symbol [ length++ ] = static_cast < uint8_t > ( i );

		}

		made.length_symbol [ DEFLATE_MATCH_MOST ] = 28;

		return made;

	}

	extern const deflate_lookup deflate_table;

	struct deflate_bits_out {

		list < uint8_t >* out = nullptr;
		uint64_t held = 0;
		int32_t count = 0;

		void put ( uint32_t value, int32_t amount );

		void align ( );

	};

	struct deflate_code {

		uint8_t lengths [ DEFLATE_LENGTH_SYMBOLS + 2 ] = { };
		uint16_t codes [ DEFLATE_LENGTH_SYMBOLS + 2 ] = { };

		void build ( const int32_t* counts, int32_t symbols, int32_t limit );

		void fixed_lengths ( );

		void fixed_distances ( );

		void reverse ( int32_t symbols );

	};

	struct deflate_lengths_run {

		uint8_t symbol = 0;
		uint8_t extra = 0;

	};

	struct deflate_run {

		const uint8_t* data = nullptr;
		int32_t size = 0;
		deflate_level level = deflate_level::THOROUGH;
		deflate_bits_out bits;
		list < deflate_token > tokens;
		int32_t block_start = 0;
		int32_t block_end = 0;
		match_finder finder;

		void literal ( int32_t at );

		void match ( int32_t at, int32_t length, int32_t distance );

		void flush ( bool last );

		void write_stored ( bool last );

		void write_tokens ( const deflate_code& lengths, const deflate_code& distances );

		void store_all ( );

		void greedy ( );

		void lazy ( );

	};

	int32_t deflate_distance_symbol ( int32_t distance );

	void deflate_two_at_least ( int32_t* counts, int32_t symbols );

	int32_t deflate_lengths_runs ( const uint8_t* lengths, int32_t amount, deflate_lengths_run* runs );

	bool deflate_append ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level );

	bool deflate ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level = deflate_level::THOROUGH );

	bool deflate_zlib ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level = deflate_level::THOROUGH );

	bool deflate_gzip ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level = deflate_level::THOROUGH );

}