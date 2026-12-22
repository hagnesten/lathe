#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/codecs/rans/rans.h"
#include "stock/containers/list/list.h"

#define TOKENS_SETS 3
#define TOKENS_EACH 4
#define TOKENS_TABLES 12
#define TOKENS_END 0x00
#define TOKENS_FAR 0xF0
#define TOKENS_BITS_MOST 12

namespace films {

	struct token {

		uint8_t table = 0;
		uint8_t symbol = 0;

	};

	struct token_list {

		stock::list < token > tokens;
		stock::list < uint8_t > bits;
		uint64_t held = 0;
		int32_t count = 0;

	};

	struct token_counts {

		uint32_t of [ TOKENS_TABLES ] [ RANS_SYMBOLS_MOST ] = { };

	};

	struct token_shares {

		uint16_t freqs [ TOKENS_TABLES ] [ RANS_SYMBOLS_MOST ] = { };

	};

	struct token_tables {

		stock::rans_slot slots [ TOKENS_TABLES ] [ RANS_SCALE ];
		bool there [ TOKENS_TABLES ] = { };

	};

	struct token_reader {

		const token_tables* tables = nullptr;
		const uint8_t* at = nullptr;
		const uint8_t* stop = nullptr;
		const uint8_t* bits_at = nullptr;
		const uint8_t* bits_stop = nullptr;
		uint64_t held = 0;
		int32_t count = 0;
		uint32_t states [ 2 ] = { };
		int32_t turn = 0;
		bool bad = false;

	};

	int32_t token_size ( int32_t value );

	int32_t token_near ( int32_t at );

	void token_put ( token_list& to, int32_t table, int32_t symbol, int32_t value, int32_t bits );

	void token_flush ( token_list& to );

	void token_count ( const token_list& from, token_counts& into );

	void token_share ( const token_counts& from, token_shares& out );

	void token_shares_write ( const token_shares& from, stock::list < uint8_t >& out );

	bool token_shares_read ( const uint8_t*& at, const uint8_t* end, token_tables& out );

	void token_pack ( const token_list& from, const token_shares& by, stock::list < uint8_t >& out );

	bool token_open ( token_reader& from, const token_tables& tables, const uint8_t* bytes, int64_t size );

	bool token_closed ( const token_reader& from );

	void token_refill ( token_reader& from, int32_t bits );

	inline int32_t token_take ( token_reader& from, int32_t table ) {

		uint32_t& state = from.states [ from.turn ];
		const stock::rans_slot& slot = from.tables->slots [ table ] [ state & ( RANS_SCALE - 1 ) ];

		from.turn ^= 1;
		state = slot.freq * ( state >> RANS_SCALE_BITS ) + slot.within;

		while ( state < RANS_LOW ) {

			if ( from.at >= from.stop ) {

				from.bad = true;
				state = RANS_LOW;
				break;

			}

			state = ( state << 8 ) | *from.at++;

		}

		return slot.symbol;

	}

	inline int32_t token_value ( token_reader& from, int32_t bits ) {

		if ( bits == 0 )
			return 0;

		if ( from.count < bits )
			token_refill ( from, bits );

		int32_t value = static_cast < int32_t > ( from.held & ( ( 1u << bits ) - 1u ) );

		from.held >>= bits;
		from.count -= bits;

		return value < 1 << ( bits - 1 ) ? value - ( 1 << bits ) + 1 : value;

	}

}