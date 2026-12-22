#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace stock {

	inline void varint_put ( list < uint8_t >& out, uint32_t value ) {

		while ( value >= 0x80 ) {

			out.push ( static_cast < uint8_t > ( value | 0x80 ) );
			value >>= 7;

		}

		out.push ( static_cast < uint8_t > ( value ) );

	}

	inline bool varint_take ( const uint8_t*& at, const uint8_t* end, uint32_t& value ) {

		value = 0;

		for ( int32_t shift = 0; shift < 35; shift += 7 ) {

			if ( at >= end )
				return false;

			uint32_t part = *at++;

			if ( shift == 28 && part > 15 )
				return false;

			value |= ( part & 0x7F ) << shift;

			if ( part < 0x80 )
				return shift == 0 || part != 0;

		}

		return false;

	}

}