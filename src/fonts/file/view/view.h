#pragma once

#include "stock/essentials/integers/integers.h"

namespace fonts {

	struct view {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		bool holds ( int64_t at, int64_t amount ) const {

			return at >= 0 && amount >= 0 && at <= size && amount <= size - at;

		}

		bool empty ( ) const {

			return size <= 0;

		}

		uint8_t u8 ( int64_t at ) const {

			return holds ( at, 1 ) ? bytes [ at ] : 0;

		}

		int8_t i8 ( int64_t at ) const {

			return static_cast < int8_t > ( u8 ( at ) );

		}

		uint16_t u16 ( int64_t at ) const {

			if ( !holds ( at, 2 ) )
				return 0;

			return static_cast < uint16_t > ( ( bytes [ at ] << 8 ) | bytes [ at + 1 ] );

		}

		int16_t i16 ( int64_t at ) const {

			return static_cast < int16_t > ( u16 ( at ) );

		}

		uint32_t u24 ( int64_t at ) const {

			if ( !holds ( at, 3 ) )
				return 0;

			return ( static_cast < uint32_t > ( bytes [ at ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ at + 1 ] ) << 8 ) | bytes [ at + 2 ];

		}

		uint32_t u32 ( int64_t at ) const {

			if ( !holds ( at, 4 ) )
				return 0;

			return ( static_cast < uint32_t > ( bytes [ at ] ) << 24 ) | ( static_cast < uint32_t > ( bytes [ at + 1 ] ) << 16 ) | ( static_cast < uint32_t > ( bytes [ at + 2 ] ) << 8 ) | bytes [ at + 3 ];

		}

		int32_t i32 ( int64_t at ) const {

			return static_cast < int32_t > ( u32 ( at ) );

		}

		float fixed ( int64_t at ) const {

			return static_cast < float > ( static_cast < double > ( i32 ( at ) ) / 65536.0 );

		}

		float f2dot14 ( int64_t at ) const {

			return static_cast < float > ( i16 ( at ) ) / 16384.0f;

		}

		view part ( int64_t at, int64_t amount ) const {

			view made;

			if ( holds ( at, amount ) ) {

				made.bytes = bytes + at;
				made.size = amount;

			}

			return made;

		}

		view rest ( int64_t at ) const {

			view made;

			if ( at >= 0 && at < size ) {

				made.bytes = bytes + at;
				made.size = size - at;

			}

			return made;

		}

	};

	constexpr uint32_t tag ( const char* name ) {

		uint32_t made = 0;
		bool ended = false;

		for ( int32_t i = 0; i < 4; i++ ) {

			ended = ended || name [ i ] == 0;
			made = ( made << 8 ) | ( ended ? 32u : static_cast < uint8_t > ( name [ i ] ) );

		}

		return made;

	}

}