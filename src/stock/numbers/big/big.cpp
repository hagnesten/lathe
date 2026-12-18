#include "stock/numbers/big/big.h"
#include "stock/essentials/check/check.h"
#include "stock/essentials/basics/basics.h"

void stock::big::set ( uint64_t value ) {

	limbs [ 0 ] = static_cast < uint32_t > ( value );
	limbs [ 1 ] = static_cast < uint32_t > ( value >> 32 );
	used = limbs [ 1 ] != 0 ? 2 : limbs [ 0 ] != 0 ? 1 : 0;

}

void stock::big::multiply ( uint32_t by, uint32_t extra ) {

	uint64_t carry = extra;

	for ( int32_t i = 0; i < used; i++ ) {

		uint64_t wide = static_cast < uint64_t > ( limbs [ i ] ) * by + carry;

		limbs [ i ] = static_cast < uint32_t > ( wide );
		carry = wide >> 32;

	}

	if ( carry != 0 ) {

		LATHE_CHECK ( used < BIG_LIMBS );

		if ( used < BIG_LIMBS )
			limbs [ used++ ] = static_cast < uint32_t > ( carry );

	}

	while ( used > 0 && limbs [ used - 1 ] == 0 )
		used--;

}

void stock::big::multiply_fives ( int32_t power ) {

	const uint32_t small [ BIG_FIVES_STEP ] = { 1, 5, 25, 125, 625, 3125, 15625, 78125, 390625, 1953125, 9765625, 48828125, 244140625 };
	int32_t left = power;

	for ( ; left >= BIG_FIVES_STEP; left -= BIG_FIVES_STEP )
		multiply ( BIG_FIVES_STEP_VALUE );

	if ( left > 0 )
		multiply ( small [ left ] );

}

void stock::big::shift ( int32_t bits ) {

	if ( used == 0 || bits <= 0 )
		return;

	int32_t whole = bits / 32;
	int32_t part = bits % 32;

	LATHE_CHECK ( used + whole + 1 <= BIG_LIMBS );

	if ( used + whole + 1 > BIG_LIMBS )
		return;

	if ( part == 0 ) {

		for ( int32_t i = used - 1; i >= 0; i-- )
			limbs [ i + whole ] = limbs [ i ];

		used += whole;

	} else {

		limbs [ used + whole ] = limbs [ used - 1 ] >> ( 32 - part );

		for ( int32_t i = used - 1; i > 0; i-- )
			limbs [ i + whole ] = ( limbs [ i ] << part ) | ( limbs [ i - 1 ] >> ( 32 - part ) );

		limbs [ whole ] = limbs [ 0 ] << part;
		used += whole + 1;

	}

	for ( int32_t i = 0; i < whole; i++ )
		limbs [ i ] = 0;

	while ( used > 0 && limbs [ used - 1 ] == 0 )
		used--;

}

void stock::big::subtract ( uint32_t amount ) {

	uint64_t borrow = amount;

	for ( int32_t i = 0; i < used && borrow != 0; i++ ) {

		uint64_t had = limbs [ i ];

		limbs [ i ] = static_cast < uint32_t > ( had - borrow );
		borrow = had < borrow ? 1 : 0;

	}

	LATHE_CHECK ( borrow == 0 );

	while ( used > 0 && limbs [ used - 1 ] == 0 )
		used--;

}

uint32_t stock::big::divide ( uint32_t by ) {

	uint64_t left = 0;

	for ( int32_t i = used - 1; i >= 0; i-- ) {

		uint64_t wide = ( left << 32 ) | limbs [ i ];

		limbs [ i ] = static_cast < uint32_t > ( wide / by );
		left = wide % by;

	}

	while ( used > 0 && limbs [ used - 1 ] == 0 )
		used--;

	return static_cast < uint32_t > ( left );

}

bool stock::big::zero ( ) const {

	return used == 0;

}

int32_t stock::big::width ( ) const {

	if ( used == 0 )
		return 0;

	return used * 32 - __builtin_clz ( limbs [ used - 1 ] );

}

int32_t stock::big::compare ( const big& other ) const {

	if ( used != other.used )
		return used < other.used ? -1 : 1;

	for ( int32_t i = used - 1; i >= 0; i-- )
		if ( limbs [ i ] != other.limbs [ i ] )
			return limbs [ i ] < other.limbs [ i ] ? -1 : 1;

	return 0;

}

int32_t stock::big_order ( const big& decimal, int32_t tens, uint64_t binary, int32_t twos ) {

	big left = decimal;
	big right;
	int32_t left_shift = 0;
	int32_t right_shift = 0;

	right.set ( binary );

	if ( tens >= 0 ) {

		left.multiply_fives ( tens );
		left_shift += tens;

	} else {

		right.multiply_fives ( -tens );
		right_shift -= tens;

	}

	if ( twos >= 0 )
		right_shift += twos;
	else
		left_shift -= twos;

	int32_t shared = min ( left_shift, right_shift );

	left.shift ( left_shift - shared );
	right.shift ( right_shift - shared );

	return left.compare ( right );

}