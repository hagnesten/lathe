#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/endian/endian.h"
#include "stock/codecs/huffman/huffman.h"
#include "stock/containers/list/list.h"

#define INFLATE_FAST_BITS 10
#define INFLATE_WINDOW_MOST 32768
#define INFLATE_OUT_MOST 1073741824ll
#define INFLATE_SLACK 320
#define INFLATE_LENGTH_SYMBOLS 288
#define INFLATE_DISTANCE_SYMBOLS 32
#define INFLATE_ORDER_SYMBOLS 19
#define INFLATE_WALK_CUT -1
#define INFLATE_WALK_NONE -2

namespace stock {

	enum class inflate_error : int32_t {

		NONE,
		TRUNCATED,
		BLOCK_KIND,
		STORED_LENGTH,
		CODE_LENGTHS,
		SYMBOL,
		DISTANCE,
		TOO_LARGE,
		TRAILING,
		HEADER,
		DICTIONARY,
		CHECKSUM,
		LENGTH

	};

	struct inflate_bases {

		uint16_t length_base [ 29 ] = { };
		uint8_t length_extra [ 29 ] = { };
		uint16_t distance_base [ 30 ] = { };
		uint8_t distance_extra [ 30 ] = { };

	};

	constexpr inflate_bases inflate_bases_make ( ) {

		inflate_bases made;
		int32_t length = 3;
		int32_t distance = 1;

		for ( int32_t i = 0; i < 28; i++ ) {

			made.length_base [ i ] = static_cast < uint16_t > ( length );
			made.length_extra [ i ] = static_cast < uint8_t > ( i < 8 ? 0 : ( i - 4 ) / 4 );
			length += 1 << made.length_extra [ i ];

		}

		made.length_base [ 28 ] = 258;
		made.length_extra [ 28 ] = 0;

		for ( int32_t i = 0; i < 30; i++ ) {

			made.distance_base [ i ] = static_cast < uint16_t > ( distance );
			made.distance_extra [ i ] = static_cast < uint8_t > ( i < 4 ? 0 : i / 2 - 1 );
			distance += 1 << made.distance_extra [ i ];

		}

		return made;

	}

	extern const inflate_bases inflate_table;

	struct inflate_bits {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t held = 0;
		int32_t count = 0;

		void fill ( ) {

			if ( end - at >= 8 ) {

				held |= read_le64 ( at ) << count;
				at += ( 63 - count ) >> 3;
				count |= 56;

				return;

			}

			while ( count <= 56 && at < end ) {

				held |= static_cast < uint64_t > ( *at++ ) << count;
				count += 8;

			}

		}

		bool take ( int32_t amount, uint32_t& value ) {

			if ( count < amount )
				fill ( );

			if ( count < amount )
				return false;

			value = static_cast < uint32_t > ( held & ( ( 1ull << amount ) - 1 ) );
			held >>= amount;
			count -= amount;

			return true;

		}

	};

	struct inflate_code {

		uint16_t fast [ 1 << INFLATE_FAST_BITS ] = { };
		uint16_t counts [ HUFFMAN_LENGTH_MOST + 1 ] = { };
		uint16_t sorted [ INFLATE_LENGTH_SYMBOLS ] = { };
		uint32_t mask = 0;

		void make ( const uint8_t* lengths, int32_t symbols, int32_t bits );

		int32_t walk ( uint64_t held, int32_t count ) const;

	};

	inline inflate_error inflate_symbol ( inflate_bits& bits, const inflate_code& code, int32_t& symbol ) {

		int32_t entry = code.fast [ bits.held & code.mask ];

		if ( entry == 0 || ( entry & 15 ) > bits.count ) {

			entry = code.walk ( bits.held, bits.count );

			if ( entry < 0 )
				return entry == INFLATE_WALK_CUT ? inflate_error::TRUNCATED : inflate_error::SYMBOL;

		}

		bits.held >>= entry & 15;
		bits.count -= entry & 15;
		symbol = entry >> 4;

		return inflate_error::NONE;

	}

	struct inflate_run {

		inflate_bits bits;
		list < uint8_t >* out = nullptr;
		int64_t most = 0;
		int32_t window = INFLATE_WINDOW_MOST;
		int32_t start = 0;
		inflate_code lengths;
		inflate_code distances;

		inflate_error stored ( );

		inflate_error fixed ( );

		inflate_error dynamic ( );

		inflate_error symbols ( );

		inflate_error stream ( );

	};

	bool inflate_code_allowed ( const uint8_t* lengths, int32_t symbols, bool may_be_empty );

	inflate_error inflate_stream ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most, int32_t window, int64_t& used );

	inflate_error inflate_gzip_member ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most, int64_t& used );

	inflate_error inflate ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most = INFLATE_OUT_MOST );

	inflate_error inflate_zlib ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most = INFLATE_OUT_MOST );

	inflate_error inflate_gzip ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most = INFLATE_OUT_MOST );

	const char* inflate_error_name ( inflate_error error );

}