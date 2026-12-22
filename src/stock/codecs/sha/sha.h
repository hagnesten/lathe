#pragma once

#include "stock/essentials/integers/integers.h"

#define SHA1_SIZE 20
#define SHA256_SIZE 32
#define SHA384_SIZE 48
#define SHA512_SIZE 64
#define SHA1_ROUND_ONE 0x5A827999u
#define SHA1_ROUND_TWO 0x6ED9EBA1u
#define SHA1_ROUND_THREE 0x8F1BBCDCu
#define SHA1_ROUND_FOUR 0xCA62C1D6u

namespace stock {

	typedef unsigned __int128 sha_wide;

	struct sha_numbers {

		uint64_t rounds [ 80 ] = { };
		uint64_t start [ 8 ] = { };
		uint64_t start_384 [ 8 ] = { };

	};

	constexpr bool sha_prime ( uint32_t value ) {

		for ( uint32_t part = 2; part * part <= value; part++ )
			if ( value % part == 0 )
				return false;

		return value >= 2;

	}

	constexpr bool sha_root_under ( uint64_t whole, uint64_t part, uint64_t prime, int32_t power ) {

		sha_wide low = static_cast < sha_wide > ( part ) * part;
		sha_wide cross = static_cast < sha_wide > ( part ) * ( whole * 2 );
		sha_wide middle = ( low >> 64 ) + static_cast < uint64_t > ( cross );
		uint64_t square_low = static_cast < uint64_t > ( low );
		uint64_t square_middle = static_cast < uint64_t > ( middle );
		uint64_t square_high = whole * whole + static_cast < uint64_t > ( cross >> 64 ) + static_cast < uint64_t > ( middle >> 64 );

		if ( power == 2 )
			return square_high < prime;

		sha_wide a = static_cast < sha_wide > ( square_low ) * part;
		sha_wide b = static_cast < sha_wide > ( square_middle ) * part;
		sha_wide c = static_cast < sha_wide > ( square_high ) * part;
		sha_wide d = static_cast < sha_wide > ( square_low ) * whole;
		sha_wide e = static_cast < sha_wide > ( square_middle ) * whole;
		sha_wide one = ( a >> 64 ) + static_cast < uint64_t > ( b ) + static_cast < uint64_t > ( d );
		sha_wide two = ( one >> 64 ) + ( b >> 64 ) + static_cast < uint64_t > ( c ) + ( d >> 64 ) + static_cast < uint64_t > ( e );
		uint64_t three = static_cast < uint64_t > ( two >> 64 ) + static_cast < uint64_t > ( c >> 64 ) + static_cast < uint64_t > ( e >> 64 ) + square_high * whole;

		return three < prime;

	}

	constexpr uint64_t sha_root ( uint64_t prime, int32_t power ) {

		uint64_t whole = 0;
		uint64_t part = 0;

		while ( ( power == 2 ? ( whole + 1 ) * ( whole + 1 ) : ( whole + 1 ) * ( whole + 1 ) * ( whole + 1 ) ) <= prime )
			whole++;

		for ( int32_t bit = 63; bit >= 0; bit-- )
			if ( sha_root_under ( whole, part | ( 1ull << bit ), prime, power ) )
				part |= 1ull << bit;

		return part;

	}

	constexpr sha_numbers sha_numbers_make ( ) {

		sha_numbers made;
		int32_t found = 0;

		for ( uint32_t value = 2; found < 80; value++ ) {

			if ( !sha_prime ( value ) )
				continue;

			made.rounds [ found ] = sha_root ( value, 3 );

			if ( found < 8 )
				made.start [ found ] = sha_root ( value, 2 );
			else if ( found < 16 )
				made.start_384 [ found - 8 ] = sha_root ( value, 2 );

			found++;

		}

		return made;

	}

	extern const sha_numbers sha_table;

	constexpr uint32_t sha_turn_32 ( uint32_t value, int32_t by ) {

		return ( value >> by ) | ( value << ( 32 - by ) );

	}

	constexpr uint64_t sha_turn_64 ( uint64_t value, int32_t by ) {

		return ( value >> by ) | ( value << ( 64 - by ) );

	}

	struct sha1 {

		uint32_t state [ 5 ] = { 0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u };
		uint8_t block [ 64 ] = { };
		int32_t held = 0;
		uint64_t total = 0;

		void add ( const void* data, int64_t size );

		void finish ( uint8_t* out );

		void step ( const uint8_t* from );

	};

	struct sha256 {

		uint32_t state [ 8 ] = { };
		uint8_t block [ 64 ] = { };
		int32_t held = 0;
		uint64_t total = 0;

		sha256 ( );

		void add ( const void* data, int64_t size );

		void finish ( uint8_t* out );

		void step ( const uint8_t* from );

	};

	struct sha512 {

		uint64_t state [ 8 ] = { };
		uint8_t block [ 128 ] = { };
		int32_t held = 0;
		uint64_t total = 0;

		sha512 ( );

		void add ( const void* data, int64_t size );

		void finish ( uint8_t* out );

		void step ( const uint8_t* from );

	};

	void sha1_of ( const void* data, int64_t size, uint8_t* out );

	void sha256_of ( const void* data, int64_t size, uint8_t* out );

	void sha384_of ( const void* data, int64_t size, uint8_t* out );

	void sha512_of ( const void* data, int64_t size, uint8_t* out );

}