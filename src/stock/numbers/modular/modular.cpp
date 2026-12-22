#include "stock/numbers/modular/modular.h"
#include "stock/essentials/bits/bits.h"

uint64_t stock::modular_take ( uint64_t* from, const uint64_t* what, int32_t limbs ) {

	uint64_t borrow = 0;

	for ( int32_t i = 0; i < limbs; i++ ) {

		uint64_t less = from [ i ] - what [ i ];
		uint64_t next = less - borrow;

		borrow = ( from [ i ] < what [ i ] ? 1u : 0u ) | ( less < borrow ? 1u : 0u );
		from [ i ] = next;

	}

	return borrow;

}

bool stock::modular_load ( const uint8_t* from, int32_t size, modular_number& out ) {

	out = modular_number ( );

	while ( size > 0 && from [ 0 ] == 0 ) {

		from++;
		size--;

	}

	if ( size > MODULAR_BYTES_MOST )
		return false;

	for ( int32_t i = 0; i < size; i++ )
		out.limbs [ i / 8 ] |= static_cast < uint64_t > ( from [ size - 1 - i ] ) << ( i % 8 * 8 );

	return true;

}

bool stock::modulus::start ( const uint8_t* from, int32_t size ) {

	*this = modulus ( );

	if ( !modular_load ( from, size, value ) || ( value.limbs [ 0 ] & 1 ) == 0 )
		return false;

	for ( int32_t i = 0; i < MODULAR_LIMBS; i++ )
		if ( value.limbs [ i ] != 0 )
			limbs = i + 1;

	bytes = ( ( limbs - 1 ) * 64 + bit_width ( value.limbs [ limbs - 1 ] ) + 7 ) / 8;

	if ( limbs == 1 && value.limbs [ 0 ] == 1 )
		return false;

	uint64_t found = 1;

	for ( int32_t i = 0; i < 6; i++ )
		found *= 2 - value.limbs [ 0 ] * found;

	inverse = 0 - found;
	one.limbs [ 0 ] = 1;

	for ( int32_t i = 0; i < limbs * 64; i++ )
		add ( one, one, one );

	square = one;

	for ( int32_t i = 0; i < limbs * 64; i++ )
		add ( square, square, square );

	return true;

}

bool stock::modulus::less ( const modular_number& of ) const {

	for ( int32_t i = MODULAR_LIMBS - 1; i >= 0; i-- )
		if ( of.limbs [ i ] != value.limbs [ i ] )
			return of.limbs [ i ] < value.limbs [ i ];

	return false;

}

bool stock::modulus::zero ( const modular_number& of ) const {

	return same ( of, modular_number ( ) );

}

bool stock::modulus::same ( const modular_number& a, const modular_number& b ) const {

	uint64_t differ = 0;

	for ( int32_t i = 0; i < limbs; i++ )
		differ |= a.limbs [ i ] ^ b.limbs [ i ];

	return differ == 0;

}

bool stock::modulus::read ( const uint8_t* from, int32_t size, modular_number& out ) const {

	return modular_load ( from, size, out ) && less ( out );

}

void stock::modulus::write ( const modular_number& from, uint8_t* out ) const {

	for ( int32_t i = 0; i < bytes; i++ )
		out [ bytes - 1 - i ] = static_cast < uint8_t > ( from.limbs [ i / 8 ] >> ( i % 8 * 8 ) );

}

void stock::modulus::enter ( const modular_number& plain, modular_number& out ) const {

	multiply ( plain, square, out );

}

void stock::modulus::leave ( const modular_number& held, modular_number& out ) const {

	modular_number unit;

	unit.limbs [ 0 ] = 1;
	multiply ( held, unit, out );

}

void stock::modulus::add ( const modular_number& a, const modular_number& b, modular_number& out ) const {

	uint64_t carry = 0;

	for ( int32_t i = 0; i < limbs; i++ ) {

		uint128_t sum = static_cast < uint128_t > ( a.limbs [ i ] ) + b.limbs [ i ] + carry;

		out.limbs [ i ] = static_cast < uint64_t > ( sum );
		carry = static_cast < uint64_t > ( sum >> 64 );

	}

	if ( carry != 0 || !less ( out ) )
		modular_take ( out.limbs, value.limbs, limbs );

}

void stock::modulus::subtract ( const modular_number& a, const modular_number& b, modular_number& out ) const {

	modular_number left = a;

	if ( modular_take ( left.limbs, b.limbs, limbs ) == 0 ) {

		out = left;
		return;

	}

	uint64_t carry = 0;

	for ( int32_t i = 0; i < limbs; i++ ) {

		uint128_t sum = static_cast < uint128_t > ( left.limbs [ i ] ) + value.limbs [ i ] + carry;

		out.limbs [ i ] = static_cast < uint64_t > ( sum );
		carry = static_cast < uint64_t > ( sum >> 64 );

	}

}

void stock::modulus::multiply ( const modular_number& a, const modular_number& b, modular_number& out ) const {

	uint64_t held [ MODULAR_LIMBS + 2 ] = { };

	for ( int32_t i = 0; i < limbs; i++ ) {

		uint64_t carry = 0;

		for ( int32_t j = 0; j < limbs; j++ ) {

			uint128_t step = static_cast < uint128_t > ( a.limbs [ j ] ) * b.limbs [ i ] + held [ j ] + carry;

			held [ j ] = static_cast < uint64_t > ( step );
			carry = static_cast < uint64_t > ( step >> 64 );

		}

		uint128_t top = static_cast < uint128_t > ( held [ limbs ] ) + carry;

		held [ limbs ] = static_cast < uint64_t > ( top );
		held [ limbs + 1 ] = static_cast < uint64_t > ( top >> 64 );

		uint64_t by = held [ 0 ] * inverse;
		uint128_t low = static_cast < uint128_t > ( by ) * value.limbs [ 0 ] + held [ 0 ];

		carry = static_cast < uint64_t > ( low >> 64 );

		for ( int32_t j = 1; j < limbs; j++ ) {

			uint128_t step = static_cast < uint128_t > ( by ) * value.limbs [ j ] + held [ j ] + carry;

			held [ j - 1 ] = static_cast < uint64_t > ( step );
			carry = static_cast < uint64_t > ( step >> 64 );

		}

		top = static_cast < uint128_t > ( held [ limbs ] ) + carry;
		held [ limbs - 1 ] = static_cast < uint64_t > ( top );
		held [ limbs ] = held [ limbs + 1 ] + static_cast < uint64_t > ( top >> 64 );

	}

	for ( int32_t i = 0; i < limbs; i++ )
		out.limbs [ i ] = held [ i ];

	if ( held [ limbs ] != 0 || !less ( out ) )
		modular_take ( out.limbs, value.limbs, limbs );

}

void stock::modulus::power ( const modular_number& of, const modular_number& exponent, modular_number& out ) const {

	modular_number made = one;
	bool begun = false;

	for ( int32_t bit = MODULAR_LIMBS * 64 - 1; bit >= 0; bit-- ) {

		if ( begun )
			multiply ( made, made, made );

		if ( ( ( exponent.limbs [ bit / 64 ] >> ( bit % 64 ) ) & 1 ) == 0 )
			continue;

		multiply ( made, of, made );
		begun = true;

	}

	out = made;

}

void stock::modulus::invert ( const modular_number& of, modular_number& out ) const {

	modular_number exponent = value;
	modular_number two;

	two.limbs [ 0 ] = 2;
	modular_take ( exponent.limbs, two.limbs, MODULAR_LIMBS );
	power ( of, exponent, out );

}