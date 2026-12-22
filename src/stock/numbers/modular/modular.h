#pragma once

#include "stock/essentials/integers/integers.h"

#define MODULAR_LIMBS 64
#define MODULAR_BYTES_MOST ( MODULAR_LIMBS * 8 )

namespace stock {

	struct modular_number {

		uint64_t limbs [ MODULAR_LIMBS ] = { };

	};

	struct modulus {

		modular_number value;
		modular_number one;
		modular_number square;
		uint64_t inverse = 0;
		int32_t limbs = 0;
		int32_t bytes = 0;

		bool start ( const uint8_t* from, int32_t size );

		bool read ( const uint8_t* from, int32_t size, modular_number& out ) const;

		void write ( const modular_number& from, uint8_t* out ) const;

		void enter ( const modular_number& plain, modular_number& out ) const;

		void leave ( const modular_number& held, modular_number& out ) const;

		void add ( const modular_number& a, const modular_number& b, modular_number& out ) const;

		void subtract ( const modular_number& a, const modular_number& b, modular_number& out ) const;

		void multiply ( const modular_number& a, const modular_number& b, modular_number& out ) const;

		void power ( const modular_number& of, const modular_number& exponent, modular_number& out ) const;

		void invert ( const modular_number& of, modular_number& out ) const;

		bool less ( const modular_number& of ) const;

		bool zero ( const modular_number& of ) const;

		bool same ( const modular_number& a, const modular_number& b ) const;

	};

	uint64_t modular_take ( uint64_t* from, const uint64_t* what, int32_t limbs );

	bool modular_load ( const uint8_t* from, int32_t size, modular_number& out );

}