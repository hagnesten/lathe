#pragma once

#include "stock/essentials/integers/integers.h"

#define BIG_LIMBS 96
#define BIG_FIVES_STEP 13
#define BIG_FIVES_STEP_VALUE 1220703125u

namespace stock {

	struct big {

		uint32_t limbs [ BIG_LIMBS ] = { };
		int32_t used = 0;

		void set ( uint64_t value );

		void multiply ( uint32_t by, uint32_t extra = 0 );

		void multiply_fives ( int32_t power );

		void shift ( int32_t bits );

		void subtract ( uint32_t amount );

		uint32_t divide ( uint32_t by );

		bool zero ( ) const;

		int32_t width ( ) const;

		int32_t compare ( const big& other ) const;

	};

	int32_t big_order ( const big& decimal, int32_t tens, uint64_t binary, int32_t twos );

}