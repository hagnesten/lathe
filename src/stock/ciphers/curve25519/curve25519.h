#pragma once

#include "stock/essentials/integers/integers.h"

#define CURVE25519_BYTES 32
#define CURVE25519_LIMBS 5
#define CURVE25519_MASK 0x7FFFFFFFFFFFFull

namespace stock {

	struct field25519 {

		uint64_t limbs [ CURVE25519_LIMBS ] = { };

	};

	field25519 field25519_read ( const uint8_t* bytes );

	void field25519_write ( const field25519& value, uint8_t* out );

	field25519 field25519_add ( const field25519& a, const field25519& b );

	field25519 field25519_subtract ( const field25519& a, const field25519& b );

	field25519 field25519_multiply ( const field25519& a, const field25519& b );

	field25519 field25519_scale ( const field25519& a, uint64_t by );

	field25519 field25519_invert ( const field25519& a );

	void field25519_swap ( field25519& a, field25519& b, uint64_t when );

	bool curve25519_shared ( const uint8_t* secret, const uint8_t* point, uint8_t* out );

	void curve25519_public ( const uint8_t* secret, uint8_t* out );

}