#include "stock/ciphers/curve25519/curve25519.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

stock::field25519 stock::field25519_read ( const uint8_t* bytes ) {

	field25519 out;

	out.limbs [ 0 ] = read_le64 ( bytes ) & CURVE25519_MASK;
	out.limbs [ 1 ] = ( read_le64 ( bytes + 6 ) >> 3 ) & CURVE25519_MASK;
	out.limbs [ 2 ] = ( read_le64 ( bytes + 12 ) >> 6 ) & CURVE25519_MASK;
	out.limbs [ 3 ] = ( read_le64 ( bytes + 19 ) >> 1 ) & CURVE25519_MASK;
	out.limbs [ 4 ] = ( read_le64 ( bytes + 24 ) >> 12 ) & CURVE25519_MASK;

	return out;

}

void stock::field25519_write ( const field25519& value, uint8_t* out ) {

	field25519 whole = value;

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		for ( int32_t i = 0; i < CURVE25519_LIMBS - 1; i++ ) {

			whole.limbs [ i + 1 ] += whole.limbs [ i ] >> 51;
			whole.limbs [ i ] &= CURVE25519_MASK;

		}

		whole.limbs [ 0 ] += ( whole.limbs [ 4 ] >> 51 ) * 19;
		whole.limbs [ 4 ] &= CURVE25519_MASK;

	}

	uint64_t over = ( whole.limbs [ 0 ] + 19 ) >> 51;

	for ( int32_t i = 1; i < CURVE25519_LIMBS; i++ )
		over = ( whole.limbs [ i ] + over ) >> 51;

	whole.limbs [ 0 ] += over * 19;

	for ( int32_t i = 0; i < CURVE25519_LIMBS - 1; i++ ) {

		whole.limbs [ i + 1 ] += whole.limbs [ i ] >> 51;
		whole.limbs [ i ] &= CURVE25519_MASK;

	}

	whole.limbs [ 4 ] &= CURVE25519_MASK;
	write_le64 ( out, whole.limbs [ 0 ] | ( whole.limbs [ 1 ] << 51 ) );
	write_le64 ( out + 8, ( whole.limbs [ 1 ] >> 13 ) | ( whole.limbs [ 2 ] << 38 ) );
	write_le64 ( out + 16, ( whole.limbs [ 2 ] >> 26 ) | ( whole.limbs [ 3 ] << 25 ) );
	write_le64 ( out + 24, ( whole.limbs [ 3 ] >> 39 ) | ( whole.limbs [ 4 ] << 12 ) );

}

stock::field25519 stock::field25519_add ( const field25519& a, const field25519& b ) {

	field25519 out;

	for ( int32_t i = 0; i < CURVE25519_LIMBS; i++ )
		out.limbs [ i ] = a.limbs [ i ] + b.limbs [ i ];

	return out;

}

stock::field25519 stock::field25519_subtract ( const field25519& a, const field25519& b ) {

	field25519 out;

	out.limbs [ 0 ] = a.limbs [ 0 ] + 0x3FFFFFFFFFFF68ull - b.limbs [ 0 ];

	for ( int32_t i = 1; i < CURVE25519_LIMBS; i++ )
		out.limbs [ i ] = a.limbs [ i ] + 0x3FFFFFFFFFFFF8ull - b.limbs [ i ];

	for ( int32_t i = 0; i < CURVE25519_LIMBS - 1; i++ ) {

		out.limbs [ i + 1 ] += out.limbs [ i ] >> 51;
		out.limbs [ i ] &= CURVE25519_MASK;

	}

	out.limbs [ 0 ] += ( out.limbs [ 4 ] >> 51 ) * 19;
	out.limbs [ 4 ] &= CURVE25519_MASK;

	return out;

}

stock::field25519 stock::field25519_multiply ( const field25519& a, const field25519& b ) {

	uint128_t sums [ CURVE25519_LIMBS ] = { };

	for ( int32_t i = 0; i < CURVE25519_LIMBS; i++ ) {

		for ( int32_t j = 0; j < CURVE25519_LIMBS; j++ ) {

			int32_t place = i + j;
			uint64_t right = place >= CURVE25519_LIMBS ? b.limbs [ j ] * 19 : b.limbs [ j ];

			sums [ place >= CURVE25519_LIMBS ? place - CURVE25519_LIMBS : place ] += static_cast < uint128_t > ( a.limbs [ i ] ) * right;

		}

	}

	field25519 out;

	for ( int32_t i = 0; i < CURVE25519_LIMBS - 1; i++ ) {

		sums [ i + 1 ] += static_cast < uint64_t > ( sums [ i ] >> 51 );
		out.limbs [ i ] = static_cast < uint64_t > ( sums [ i ] ) & CURVE25519_MASK;

	}

	out.limbs [ 4 ] = static_cast < uint64_t > ( sums [ 4 ] ) & CURVE25519_MASK;
	out.limbs [ 0 ] += static_cast < uint64_t > ( sums [ 4 ] >> 51 ) * 19;
	out.limbs [ 1 ] += out.limbs [ 0 ] >> 51;
	out.limbs [ 0 ] &= CURVE25519_MASK;

	return out;

}

stock::field25519 stock::field25519_scale ( const field25519& a, uint64_t by ) {

	field25519 small;

	small.limbs [ 0 ] = by;

	return field25519_multiply ( a, small );

}

stock::field25519 stock::field25519_invert ( const field25519& a ) {

	field25519 out;

	out.limbs [ 0 ] = 1;

	for ( int32_t bit = 254; bit >= 0; bit-- ) {

		out = field25519_multiply ( out, out );

		if ( bit != 2 && bit != 4 )
			out = field25519_multiply ( out, a );

	}

	return out;

}

void stock::field25519_swap ( field25519& a, field25519& b, uint64_t when ) {

	uint64_t mask = 0ull - when;

	for ( int32_t i = 0; i < CURVE25519_LIMBS; i++ ) {

		uint64_t differ = ( a.limbs [ i ] ^ b.limbs [ i ] ) & mask;

		a.limbs [ i ] ^= differ;
		b.limbs [ i ] ^= differ;

	}

}

bool stock::curve25519_shared ( const uint8_t* secret, const uint8_t* point, uint8_t* out ) {

	uint8_t scalar [ CURVE25519_BYTES ] = { };

	bytes_copy ( scalar, secret, CURVE25519_BYTES );
	scalar [ 0 ] &= 248;
	scalar [ 31 ] &= 127;
	scalar [ 31 ] |= 64;

	field25519 base = field25519_read ( point );
	field25519 x2;
	field25519 z2;
	field25519 x3 = base;
	field25519 z3;
	uint64_t swapped = 0;

	x2.limbs [ 0 ] = 1;
	z3.limbs [ 0 ] = 1;

	for ( int32_t bit = 254; bit >= 0; bit-- ) {

		uint64_t now = ( scalar [ bit >> 3 ] >> ( bit & 7 ) ) & 1;

		field25519_swap ( x2, x3, swapped ^ now );
		field25519_swap ( z2, z3, swapped ^ now );
		swapped = now;

		field25519 a = field25519_add ( x2, z2 );
		field25519 b = field25519_subtract ( x2, z2 );
		field25519 aa = field25519_multiply ( a, a );
		field25519 bb = field25519_multiply ( b, b );
		field25519 e = field25519_subtract ( aa, bb );
		field25519 da = field25519_multiply ( field25519_subtract ( x3, z3 ), a );
		field25519 cb = field25519_multiply ( field25519_add ( x3, z3 ), b );
		field25519 sum = field25519_add ( da, cb );
		field25519 difference = field25519_subtract ( da, cb );

		x3 = field25519_multiply ( sum, sum );
		z3 = field25519_multiply ( base, field25519_multiply ( difference, difference ) );
		x2 = field25519_multiply ( aa, bb );
		z2 = field25519_multiply ( e, field25519_add ( aa, field25519_scale ( e, 121665 ) ) );

	}

	field25519_swap ( x2, x3, swapped );
	field25519_swap ( z2, z3, swapped );
	field25519_write ( field25519_multiply ( x2, field25519_invert ( z2 ) ), out );
	bytes_zero ( scalar, CURVE25519_BYTES );

	uint8_t any = 0;

	for ( int32_t i = 0; i < CURVE25519_BYTES; i++ )
		any |= out [ i ];

	return any != 0;

}

void stock::curve25519_public ( const uint8_t* secret, uint8_t* out ) {

	uint8_t nine [ CURVE25519_BYTES ] = { 9 };

	curve25519_shared ( secret, nine, out );

}