#pragma once

#include "stock/essentials/integers/integers.h"

#define TENS_LEAST -342
#define TENS_MOST 326
#define TENS_COUNT 669
#define TENS_EXACT_MOST 55
#define TENS_LIMBS 32
#define TENS_START_BIT 960

namespace stock {

	struct tens_pair {

		uint64_t high = 0;
		uint64_t low = 0;

	};

	struct tens_set {

		tens_pair pairs [ TENS_COUNT ];

	};

	struct tens_big {

		uint32_t limbs [ TENS_LIMBS ] = { };
		int32_t used = 0;

	};

	constexpr uint32_t tens_limb ( const tens_big& from, int32_t at ) {

		return at >= 0 && at < from.used ? from.limbs [ at ] : 0;

	}

	constexpr uint64_t tens_window ( const tens_big& from, int32_t bit ) {

		int32_t limb = bit >> 5;
		int32_t inside = bit & 31;
		uint64_t low = tens_limb ( from, limb ) | ( static_cast < uint64_t > ( tens_limb ( from, limb + 1 ) ) << 32 );

		if ( inside == 0 )
			return low;

		return ( low >> inside ) | ( static_cast < uint64_t > ( tens_limb ( from, limb + 2 ) ) << ( 64 - inside ) );

	}

	constexpr tens_pair tens_top ( const tens_big& from ) {

		int32_t width = from.used * 32;

		for ( uint32_t top = from.limbs [ from.used - 1 ]; ( top & 0x80000000u ) == 0; top <<= 1 )
			width--;

		tens_pair made;

		made.high = tens_window ( from, width - 64 );
		made.low = tens_window ( from, width - 128 );

		return made;

	}

	constexpr tens_set tens_build ( ) {

		tens_set made;
		tens_big up;

		up.limbs [ 0 ] = 1;
		up.used = 1;

		for ( int32_t power = 0; power <= TENS_MOST; power++ ) {

			made.pairs [ power - TENS_LEAST ] = tens_top ( up );

			uint64_t carry = 0;

			for ( int32_t i = 0; i < up.used; i++ ) {

				uint64_t wide = static_cast < uint64_t > ( up.limbs [ i ] ) * 5 + carry;

				up.limbs [ i ] = static_cast < uint32_t > ( wide );
				carry = wide >> 32;

			}

			if ( carry != 0 )
				up.limbs [ up.used++ ] = static_cast < uint32_t > ( carry );

		}

		tens_big down;

		down.limbs [ TENS_START_BIT / 32 ] = 1;
		down.used = TENS_START_BIT / 32 + 1;

		for ( int32_t power = -1; power >= TENS_LEAST; power-- ) {

			uint64_t left = 0;

			for ( int32_t i = down.used - 1; i >= 0; i-- ) {

				uint64_t wide = ( left << 32 ) | down.limbs [ i ];

				down.limbs [ i ] = static_cast < uint32_t > ( wide / 5 );
				left = wide % 5;

			}

			while ( down.limbs [ down.used - 1 ] == 0 )
				down.used--;

			made.pairs [ power - TENS_LEAST ] = tens_top ( down );

		}

		return made;

	}

	extern const tens_set tens_now;

	inline const tens_pair& tens_of ( int32_t power ) {

		return tens_now.pairs [ power - TENS_LEAST ];

	}

	inline int32_t tens_exponent ( int32_t power ) {

		return static_cast < int32_t > ( ( static_cast < int64_t > ( power ) * 1741647 ) >> 19 ) - 127;

	}

	inline bool tens_exact ( int32_t power ) {

		return power >= 0 && power <= TENS_EXACT_MOST;

	}

}