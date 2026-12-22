#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/numbers/modular/modular.h"

#define CURVES_BYTES_MOST 48

namespace stock {

	enum class curve_kind : uint8_t {

		P256,
		P384

	};

	struct curve_point {

		modular_number x;
		modular_number y;
		modular_number z;

	};

	struct curve {

		modulus field;
		modulus order;
		modular_number offset;
		curve_point base;
		int32_t bytes = 0;

	};

	void curves_make ( curve_kind kind, curve& out );

	bool curves_read ( const curve& on, const uint8_t* bytes, int32_t size, curve_point& out );

	bool curves_plain ( const curve& on, const curve_point& from, modular_number& x, modular_number& y );

	void curves_double ( const curve& on, const curve_point& of, curve_point& out );

	void curves_add ( const curve& on, const curve_point& a, const curve_point& b, curve_point& out );

	void curves_multiply ( const curve& on, const curve_point& of, const modular_number& by, curve_point& out );

	void curves_digest ( const curve& on, const uint8_t* digest, int32_t size, modular_number& out );

	bool curves_verify ( const curve& on, const curve_point& key, const uint8_t* digest, int32_t size, const modular_number& r, const modular_number& s );

}