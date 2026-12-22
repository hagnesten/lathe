#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

#define WIDE_LANES 4

namespace stock {

	typedef float wide_float __attribute__ ( ( vector_size ( 16 ) ) );

	typedef int32_t wide_mask __attribute__ ( ( vector_size ( 16 ) ) );

	typedef float wide_loose __attribute__ ( ( vector_size ( 16 ), aligned ( 4 ) ) );

	struct wide_vector3 {

		wide_float x = { };
		wide_float y = { };
		wide_float z = { };

	};

	inline wide_float wide_all ( float value ) {

		return wide_float { value, value, value, value };

	}

	inline wide_float wide_load ( const float* from ) {

		return *reinterpret_cast < const wide_loose* > ( from );

	}

	inline void wide_store ( float* to, wide_float value ) {

		*reinterpret_cast < wide_loose* > ( to ) = value;

	}

	inline wide_float wide_pick ( wide_mask which, wide_float yes, wide_float no ) {

		return reinterpret_cast < wide_float > ( ( which & reinterpret_cast < wide_mask > ( yes ) ) | ( ~which & reinterpret_cast < wide_mask > ( no ) ) );

	}

	inline wide_float wide_max ( wide_float a, wide_float b ) {

		return wide_pick ( a > b, a, b );

	}

	inline wide_float wide_sqrt ( wide_float value ) {

		return __builtin_elementwise_sqrt ( value );

	}

	inline void wide_turn ( wide_float& a, wide_float& b, wide_float& c, wide_float& d ) {

		wide_float low_ab = __builtin_shufflevector ( a, b, 0, 4, 1, 5 );
		wide_float high_ab = __builtin_shufflevector ( a, b, 2, 6, 3, 7 );
		wide_float low_cd = __builtin_shufflevector ( c, d, 0, 4, 1, 5 );
		wide_float high_cd = __builtin_shufflevector ( c, d, 2, 6, 3, 7 );

		a = __builtin_shufflevector ( low_ab, low_cd, 0, 1, 4, 5 );
		b = __builtin_shufflevector ( low_ab, low_cd, 2, 3, 6, 7 );
		c = __builtin_shufflevector ( high_ab, high_cd, 0, 1, 4, 5 );
		d = __builtin_shufflevector ( high_ab, high_cd, 2, 3, 6, 7 );

	}

	inline void wide_set ( wide_vector3& into, int32_t lane, vector3 value ) {

		into.x [ lane ] = value.x;
		into.y [ lane ] = value.y;
		into.z [ lane ] = value.z;

	}

	inline wide_vector3 operator + ( const wide_vector3& a, const wide_vector3& b ) {

		return { a.x + b.x, a.y + b.y, a.z + b.z };

	}

	inline wide_vector3 operator - ( const wide_vector3& a, const wide_vector3& b ) {

		return { a.x - b.x, a.y - b.y, a.z - b.z };

	}

	inline wide_vector3 operator * ( const wide_vector3& a, wide_float b ) {

		return { a.x * b, a.y * b, a.z * b };

	}

	inline wide_float dot ( const wide_vector3& a, const wide_vector3& b ) {

		return a.x * b.x + a.y * b.y + a.z * b.z;

	}

	inline wide_vector3 cross ( const wide_vector3& a, const wide_vector3& b ) {

		return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

	}

}