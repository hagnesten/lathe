#include "stock/ciphers/curves/curves.h"
#include "stock/codecs/hex/hex.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/text/text.h"

void stock::curves_make ( curve_kind kind, curve& out ) {

	const char* small [ 5 ] = {
		"ffffffff00000001000000000000000000000000ffffffffffffffffffffffff",
		"ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551",
		"5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604b",
		"6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296",
		"4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5"
	};
	const char* large [ 5 ] = {
		"fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffff0000000000000000ffffffff",
		"ffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973",
		"b3312fa7e23ee7e4988e056be3f82d19181d9c6efe8141120314088f5013875ac656398d8a2ed19d2a85c8edd3ec2aef",
		"aa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab7",
		"3617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f"
	};
	const char* const* given = kind == curve_kind::P256 ? small : large;
	list < uint8_t > read [ 5 ];
	modular_number plain;

	for ( int32_t i = 0; i < 5; i++ )
		hex_read ( given [ i ], length ( given [ i ] ), read [ i ] );

	out = curve ( );
	out.bytes = read [ 0 ].count ( );
	out.field.start ( read [ 0 ].data ( ), out.bytes );
	out.order.start ( read [ 1 ].data ( ), out.bytes );
	modular_load ( read [ 2 ].data ( ), out.bytes, plain );
	out.field.enter ( plain, out.offset );
	modular_load ( read [ 3 ].data ( ), out.bytes, plain );
	out.field.enter ( plain, out.base.x );
	modular_load ( read [ 4 ].data ( ), out.bytes, plain );
	out.field.enter ( plain, out.base.y );
	out.base.z = out.field.one;

}

bool stock::curves_read ( const curve& on, const uint8_t* bytes, int32_t size, curve_point& out ) {

	modular_number x;
	modular_number y;
	modular_number left;
	modular_number right;

	if ( size != 1 + on.bytes * 2 || bytes [ 0 ] != 4 || !on.field.read ( bytes + 1, on.bytes, x ) || !on.field.read ( bytes + 1 + on.bytes, on.bytes, y ) )
		return false;

	on.field.enter ( x, out.x );
	on.field.enter ( y, out.y );
	out.z = on.field.one;
	on.field.multiply ( out.y, out.y, left );
	on.field.multiply ( out.x, out.x, right );
	on.field.subtract ( right, on.field.one, right );
	on.field.subtract ( right, on.field.one, right );
	on.field.subtract ( right, on.field.one, right );
	on.field.multiply ( right, out.x, right );
	on.field.add ( right, on.offset, right );

	return on.field.same ( left, right );

}

bool stock::curves_plain ( const curve& on, const curve_point& from, modular_number& x, modular_number& y ) {

	modular_number inverse;
	modular_number power;

	if ( on.field.zero ( from.z ) )
		return false;

	on.field.invert ( from.z, inverse );
	on.field.multiply ( inverse, inverse, power );
	on.field.multiply ( from.x, power, x );
	on.field.leave ( x, x );
	on.field.multiply ( power, inverse, power );
	on.field.multiply ( from.y, power, y );
	on.field.leave ( y, y );

	return true;

}

void stock::curves_double ( const curve& on, const curve_point& of, curve_point& out ) {

	const modulus& field = on.field;
	modular_number delta;
	modular_number gamma;
	modular_number beta;
	modular_number alpha;
	modular_number held;
	curve_point made;

	field.multiply ( of.z, of.z, delta );
	field.multiply ( of.y, of.y, gamma );
	field.multiply ( of.x, gamma, beta );
	field.subtract ( of.x, delta, alpha );
	field.add ( of.x, delta, held );
	field.multiply ( alpha, held, held );
	field.add ( held, held, alpha );
	field.add ( alpha, held, alpha );
	field.add ( of.y, of.z, held );
	field.multiply ( held, held, held );
	field.subtract ( held, gamma, held );
	field.subtract ( held, delta, made.z );
	field.add ( beta, beta, beta );
	field.add ( beta, beta, beta );
	field.multiply ( alpha, alpha, made.x );
	field.subtract ( made.x, beta, made.x );
	field.subtract ( made.x, beta, made.x );
	field.subtract ( beta, made.x, held );
	field.multiply ( alpha, held, made.y );
	field.multiply ( gamma, gamma, gamma );
	field.add ( gamma, gamma, gamma );
	field.add ( gamma, gamma, gamma );
	field.add ( gamma, gamma, gamma );
	field.subtract ( made.y, gamma, made.y );
	out = made;

}

void stock::curves_add ( const curve& on, const curve_point& a, const curve_point& b, curve_point& out ) {

	const modulus& field = on.field;

	if ( field.zero ( a.z ) || field.zero ( b.z ) ) {

		curve_point kept = field.zero ( a.z ) ? b : a;

		out = kept;
		return;

	}

	modular_number a_square;
	modular_number b_square;
	modular_number a_x;
	modular_number a_y;
	modular_number across;
	modular_number up;
	modular_number across_square;
	modular_number across_cube;
	modular_number middle;
	curve_point made;

	field.multiply ( a.z, a.z, a_square );
	field.multiply ( b.z, b.z, b_square );
	field.multiply ( a.x, b_square, a_x );
	field.multiply ( b.x, a_square, across );
	field.multiply ( a.y, b.z, a_y );
	field.multiply ( a_y, b_square, a_y );
	field.multiply ( b.y, a.z, up );
	field.multiply ( up, a_square, up );
	field.subtract ( across, a_x, across );
	field.subtract ( up, a_y, up );

	if ( field.zero ( across ) ) {

		if ( field.zero ( up ) )
			curves_double ( on, a, out );
		else
			out = curve_point ( );

		return;

	}

	field.multiply ( across, across, across_square );
	field.multiply ( across_square, across, across_cube );
	field.multiply ( a_x, across_square, middle );
	field.multiply ( up, up, made.x );
	field.subtract ( made.x, across_cube, made.x );
	field.subtract ( made.x, middle, made.x );
	field.subtract ( made.x, middle, made.x );
	field.subtract ( middle, made.x, middle );
	field.multiply ( up, middle, made.y );
	field.multiply ( a_y, across_cube, across_cube );
	field.subtract ( made.y, across_cube, made.y );
	field.multiply ( a.z, b.z, made.z );
	field.multiply ( made.z, across, made.z );
	out = made;

}

void stock::curves_multiply ( const curve& on, const curve_point& of, const modular_number& by, curve_point& out ) {

	curve_point made;

	for ( int32_t bit = on.bytes * 8 - 1; bit >= 0; bit-- ) {

		curves_double ( on, made, made );

		if ( ( ( by.limbs [ bit / 64 ] >> ( bit % 64 ) ) & 1 ) != 0 )
			curves_add ( on, made, of, made );

	}

	out = made;

}

void stock::curves_digest ( const curve& on, const uint8_t* digest, int32_t size, modular_number& out ) {

	modular_load ( digest, min ( size, on.bytes ), out );

	if ( !on.order.less ( out ) )
		modular_take ( out.limbs, on.order.value.limbs, on.order.limbs );

}

bool stock::curves_verify ( const curve& on, const curve_point& key, const uint8_t* digest, int32_t size, const modular_number& r, const modular_number& s ) {

	modular_number hashed;
	modular_number inverse;
	modular_number first;
	modular_number second;
	modular_number x;
	modular_number y;
	curve_point sum;
	curve_point from_key;

	if ( on.order.zero ( r ) || on.order.zero ( s ) || !on.order.less ( r ) || !on.order.less ( s ) )
		return false;

	curves_digest ( on, digest, size, hashed );
	on.order.enter ( s, inverse );
	on.order.invert ( inverse, inverse );
	on.order.multiply ( hashed, inverse, first );
	on.order.multiply ( r, inverse, second );
	curves_multiply ( on, on.base, first, sum );
	curves_multiply ( on, key, second, from_key );
	curves_add ( on, sum, from_key, sum );

	if ( !curves_plain ( on, sum, x, y ) )
		return false;

	if ( !on.order.less ( x ) )
		modular_take ( x.limbs, on.order.value.limbs, on.order.limbs );

	return on.order.same ( x, r );

}