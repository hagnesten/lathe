#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace image {

	inline void put8 ( stock::list < uint8_t >& into, uint32_t value ) {

		into.push ( static_cast < uint8_t > ( value ) );

	}

	inline void put_le16 ( stock::list < uint8_t >& into, uint32_t value ) {

		uint8_t made [ 2 ] = { static_cast < uint8_t > ( value ), static_cast < uint8_t > ( value >> 8 ) };

		into.add ( made, 2 );

	}

	inline void put_le32 ( stock::list < uint8_t >& into, uint32_t value ) {

		uint8_t made [ 4 ] = { static_cast < uint8_t > ( value ), static_cast < uint8_t > ( value >> 8 ), static_cast < uint8_t > ( value >> 16 ), static_cast < uint8_t > ( value >> 24 ) };

		into.add ( made, 4 );

	}

	inline void put_be16 ( stock::list < uint8_t >& into, uint32_t value ) {

		uint8_t made [ 2 ] = { static_cast < uint8_t > ( value >> 8 ), static_cast < uint8_t > ( value ) };

		into.add ( made, 2 );

	}

	inline void put_be32 ( stock::list < uint8_t >& into, uint32_t value ) {

		uint8_t made [ 4 ] = { static_cast < uint8_t > ( value >> 24 ), static_cast < uint8_t > ( value >> 16 ), static_cast < uint8_t > ( value >> 8 ), static_cast < uint8_t > ( value ) };

		into.add ( made, 4 );

	}

	inline void put_bytes ( stock::list < uint8_t >& into, const void* from, int32_t amount ) {

		into.add ( static_cast < const uint8_t* > ( from ), amount );

	}

	inline void put_zeros ( stock::list < uint8_t >& into, int32_t amount ) {

		for ( int32_t i = 0; i < amount; i++ )
			into.push ( 0 );

	}

}