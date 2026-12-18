#pragma once

#include "stock/essentials/integers/integers.h"

#define SCALAR_FLOAT_SIGN 0x80000000u
#define SCALAR_FLOAT_REST 0x7FFFFFFFu
#define SCALAR_FLOAT_TOP 0x7F800000u
#define SCALAR_FLOAT_PART 0x007FFFFFu
#define SCALAR_DOUBLE_SIGN 0x8000000000000000ull
#define SCALAR_DOUBLE_REST 0x7FFFFFFFFFFFFFFFull
#define SCALAR_DOUBLE_TOP 0x7FF0000000000000ull
#define SCALAR_DOUBLE_PART 0x000FFFFFFFFFFFFFull

namespace stock {

	constexpr double pi = 3.141592653589793238462643383279502884;
	constexpr double tau = 6.283185307179586476925286766559005768;
	constexpr double half_pi = 1.570796326794896619231321691639751442;
	constexpr double quarter_pi = 0.785398163397448309615660845819875721;
	constexpr double sqrt_two = 1.414213562373095048801688724209698079;
	constexpr double ln_two = 0.693147180559945309417232121458176568;
	constexpr double degrees_per_radian = 57.29577951308232087679815481410517033;
	constexpr double radians_per_degree = 0.01745329251994329576923690768488612713;
	constexpr double double_infinity = __builtin_inf ( );
	constexpr double double_nan = __builtin_nan ( "" );
	constexpr double double_most = 1.79769313486231570814527423731704357e308;
	constexpr double double_least = 2.22507385850720138309023271733240406e-308;
	constexpr double double_epsilon = 2.22044604925031308084726333618164062e-16;

	constexpr float pi_float = 3.141592653589793238462643383279502884f;
	constexpr float tau_float = 6.283185307179586476925286766559005768f;
	constexpr float half_pi_float = 1.570796326794896619231321691639751442f;
	constexpr float quarter_pi_float = 0.785398163397448309615660845819875721f;
	constexpr float sqrt_two_float = 1.414213562373095048801688724209698079f;
	constexpr float ln_two_float = 0.693147180559945309417232121458176568f;
	constexpr float degrees_per_radian_float = 57.29577951308232087679815481410517033f;
	constexpr float radians_per_degree_float = 0.01745329251994329576923690768488612713f;
	constexpr float float_infinity = __builtin_inff ( );
	constexpr float float_nan = __builtin_nanf ( "" );
	constexpr float float_most = 3.40282346638528859811704183484516925e38f;
	constexpr float float_least = 1.17549435082228750796873653722224568e-38f;
	constexpr float float_epsilon = 1.1920928955078125e-7f;

	constexpr uint32_t float_bits ( float value ) {

		return __builtin_bit_cast ( uint32_t, value );

	}

	constexpr float float_from_bits ( uint32_t bits ) {

		return __builtin_bit_cast ( float, bits );

	}

	constexpr uint64_t double_bits ( double value ) {

		return __builtin_bit_cast ( uint64_t, value );

	}

	constexpr double double_from_bits ( uint64_t bits ) {

		return __builtin_bit_cast ( double, bits );

	}

	constexpr bool is_nan ( float value ) {

		return value != value;

	}

	constexpr bool is_nan ( double value ) {

		return value != value;

	}

	constexpr bool is_finite ( float value ) {

		return ( float_bits ( value ) & SCALAR_FLOAT_TOP ) != SCALAR_FLOAT_TOP;

	}

	constexpr bool is_finite ( double value ) {

		return ( double_bits ( value ) & SCALAR_DOUBLE_TOP ) != SCALAR_DOUBLE_TOP;

	}

	constexpr bool is_infinite ( float value ) {

		return ( float_bits ( value ) & SCALAR_FLOAT_REST ) == SCALAR_FLOAT_TOP;

	}

	constexpr bool is_infinite ( double value ) {

		return ( double_bits ( value ) & SCALAR_DOUBLE_REST ) == SCALAR_DOUBLE_TOP;

	}

	constexpr bool is_negative ( float value ) {

		return ( float_bits ( value ) & SCALAR_FLOAT_SIGN ) != 0;

	}

	constexpr bool is_negative ( double value ) {

		return ( double_bits ( value ) & SCALAR_DOUBLE_SIGN ) != 0;

	}

	constexpr float abs ( float value ) {

		return float_from_bits ( float_bits ( value ) & SCALAR_FLOAT_REST );

	}

	constexpr double abs ( double value ) {

		return double_from_bits ( double_bits ( value ) & SCALAR_DOUBLE_REST );

	}

	constexpr int32_t abs ( int32_t value ) {

		return value < 0 ? static_cast < int32_t > ( 0u - static_cast < uint32_t > ( value ) ) : value;

	}

	constexpr int64_t abs ( int64_t value ) {

		return value < 0 ? static_cast < int64_t > ( 0ull - static_cast < uint64_t > ( value ) ) : value;

	}

	constexpr float copy_sign ( float size, float sign ) {

		return float_from_bits ( ( float_bits ( size ) & SCALAR_FLOAT_REST ) | ( float_bits ( sign ) & SCALAR_FLOAT_SIGN ) );

	}

	constexpr double copy_sign ( double size, double sign ) {

		return double_from_bits ( ( double_bits ( size ) & SCALAR_DOUBLE_REST ) | ( double_bits ( sign ) & SCALAR_DOUBLE_SIGN ) );

	}

	constexpr float sign ( float value ) {

		return value > 0.0f ? 1.0f : value < 0.0f ? -1.0f : value;

	}

	constexpr double sign ( double value ) {

		return value > 0.0 ? 1.0 : value < 0.0 ? -1.0 : value;

	}

	constexpr int32_t sign ( int32_t value ) {

		return value > 0 ? 1 : value < 0 ? -1 : 0;

	}

	constexpr int64_t sign ( int64_t value ) {

		return value > 0 ? 1 : value < 0 ? -1 : 0;

	}

	inline float sqrt ( float value ) {

		return __builtin_sqrtf ( value );

	}

	inline double sqrt ( double value ) {

		return __builtin_sqrt ( value );

	}

	constexpr float trunc ( float value ) {

		if ( !( abs ( value ) < 8388608.0f ) )
			return value;

		return copy_sign ( static_cast < float > ( static_cast < int32_t > ( value ) ), value );

	}

	constexpr double trunc ( double value ) {

		if ( !( abs ( value ) < 4503599627370496.0 ) )
			return value;

		return copy_sign ( static_cast < double > ( static_cast < int64_t > ( value ) ), value );

	}

	constexpr float floor ( float value ) {

		float whole = trunc ( value );

		return whole > value ? whole - 1.0f : whole;

	}

	constexpr double floor ( double value ) {

		double whole = trunc ( value );

		return whole > value ? whole - 1.0 : whole;

	}

	constexpr float ceil ( float value ) {

		float whole = trunc ( value );

		return whole < value ? whole + 1.0f : whole;

	}

	constexpr double ceil ( double value ) {

		double whole = trunc ( value );

		return whole < value ? whole + 1.0 : whole;

	}

	constexpr float round ( float value ) {

		float whole = trunc ( value );

		return abs ( value - whole ) >= 0.5f ? whole + copy_sign ( 1.0f, value ) : whole;

	}

	constexpr double round ( double value ) {

		double whole = trunc ( value );

		return abs ( value - whole ) >= 0.5 ? whole + copy_sign ( 1.0, value ) : whole;

	}

	constexpr float round_even ( float value ) {

		float whole = trunc ( value );
		float part = abs ( value - whole );

		if ( part > 0.5f || ( part == 0.5f && ( static_cast < int32_t > ( whole ) & 1 ) != 0 ) )
			return whole + copy_sign ( 1.0f, value );

		return whole;

	}

	constexpr double round_even ( double value ) {

		double whole = trunc ( value );
		double part = abs ( value - whole );

		if ( part > 0.5 || ( part == 0.5 && ( static_cast < int64_t > ( whole ) & 1 ) != 0 ) )
			return whole + copy_sign ( 1.0, value );

		return whole;

	}

	constexpr float fraction ( float value ) {

		float part = value - floor ( value );

		return part >= 1.0f ? 0.99999994f : part;

	}

	constexpr double fraction ( double value ) {

		double part = value - floor ( value );

		return part >= 1.0 ? 0.99999999999999988898 : part;

	}

	constexpr float min ( float a, float b ) {

		if ( a != a )
			return b;

		if ( b != b )
			return a;

		if ( a == b )
			return float_from_bits ( float_bits ( a ) | float_bits ( b ) );

		return a < b ? a : b;

	}

	constexpr double min ( double a, double b ) {

		if ( a != a )
			return b;

		if ( b != b )
			return a;

		if ( a == b )
			return double_from_bits ( double_bits ( a ) | double_bits ( b ) );

		return a < b ? a : b;

	}

	constexpr float max ( float a, float b ) {

		if ( a != a )
			return b;

		if ( b != b )
			return a;

		if ( a == b )
			return float_from_bits ( float_bits ( a ) & float_bits ( b ) );

		return a < b ? b : a;

	}

	constexpr double max ( double a, double b ) {

		if ( a != a )
			return b;

		if ( b != b )
			return a;

		if ( a == b )
			return double_from_bits ( double_bits ( a ) & double_bits ( b ) );

		return a < b ? b : a;

	}

	constexpr float clamp ( float value, float least, float most ) {

		return min ( max ( value, least ), most );

	}

	constexpr double clamp ( double value, double least, double most ) {

		return min ( max ( value, least ), most );

	}

	constexpr float saturate ( float value ) {

		return clamp ( value, 0.0f, 1.0f );

	}

	constexpr double saturate ( double value ) {

		return clamp ( value, 0.0, 1.0 );

	}

	constexpr float lerp ( float from, float to, float amount ) {

		return from + ( to - from ) * amount;

	}

	constexpr double lerp ( double from, double to, double amount ) {

		return from + ( to - from ) * amount;

	}

	constexpr float inverse_lerp ( float from, float to, float value ) {

		return from == to ? 0.0f : ( value - from ) / ( to - from );

	}

	constexpr double inverse_lerp ( double from, double to, double value ) {

		return from == to ? 0.0 : ( value - from ) / ( to - from );

	}

	constexpr float remap ( float value, float from_least, float from_most, float to_least, float to_most ) {

		return lerp ( to_least, to_most, inverse_lerp ( from_least, from_most, value ) );

	}

	constexpr double remap ( double value, double from_least, double from_most, double to_least, double to_most ) {

		return lerp ( to_least, to_most, inverse_lerp ( from_least, from_most, value ) );

	}

	constexpr float step ( float edge, float value ) {

		return value < edge ? 0.0f : 1.0f;

	}

	constexpr double step ( double edge, double value ) {

		return value < edge ? 0.0 : 1.0;

	}

	constexpr float smoothstep ( float least, float most, float value ) {

		if ( least == most )
			return step ( least, value );

		float amount = saturate ( ( value - least ) / ( most - least ) );

		return amount * amount * ( 3.0f - 2.0f * amount );

	}

	constexpr double smoothstep ( double least, double most, double value ) {

		if ( least == most )
			return step ( least, value );

		double amount = saturate ( ( value - least ) / ( most - least ) );

		return amount * amount * ( 3.0 - 2.0 * amount );

	}

	constexpr float radians ( float degrees ) {

		return degrees * radians_per_degree_float;

	}

	constexpr double radians ( double degrees ) {

		return degrees * radians_per_degree;

	}

	constexpr float degrees ( float radians ) {

		return radians * degrees_per_radian_float;

	}

	constexpr double degrees ( double radians ) {

		return radians * degrees_per_radian;

	}

	constexpr int32_t to_int32 ( float value ) {

		if ( value != value )
			return 0;

		if ( value >= 2147483648.0f )
			return LATHE_INT32_MOST;

		if ( value <= -2147483648.0f )
			return LATHE_INT32_LEAST;

		return static_cast < int32_t > ( value );

	}

	constexpr int32_t to_int32 ( double value ) {

		if ( value != value )
			return 0;

		if ( value >= 2147483647.0 )
			return LATHE_INT32_MOST;

		if ( value <= -2147483648.0 )
			return LATHE_INT32_LEAST;

		return static_cast < int32_t > ( value );

	}

	constexpr int64_t to_int64 ( float value ) {

		if ( value != value )
			return 0;

		if ( value >= 9223372036854775808.0f )
			return LATHE_INT64_MOST;

		if ( value <= -9223372036854775808.0f )
			return LATHE_INT64_LEAST;

		return static_cast < int64_t > ( value );

	}

	constexpr int64_t to_int64 ( double value ) {

		if ( value != value )
			return 0;

		if ( value >= 9223372036854775808.0 )
			return LATHE_INT64_MOST;

		if ( value <= -9223372036854775808.0 )
			return LATHE_INT64_LEAST;

		return static_cast < int64_t > ( value );

	}

	constexpr uint32_t to_uint32 ( float value ) {

		if ( !( value > 0.0f ) )
			return 0;

		if ( value >= 4294967296.0f )
			return LATHE_UINT32_MOST;

		return static_cast < uint32_t > ( static_cast < int64_t > ( value ) );

	}

	constexpr uint32_t to_uint32 ( double value ) {

		if ( !( value > 0.0 ) )
			return 0;

		if ( value >= 4294967295.0 )
			return LATHE_UINT32_MOST;

		return static_cast < uint32_t > ( static_cast < int64_t > ( value ) );

	}

	constexpr uint64_t to_uint64 ( float value ) {

		if ( !( value > 0.0f ) )
			return 0;

		if ( value >= 18446744073709551616.0f )
			return LATHE_UINT64_MOST;

		if ( value >= 9223372036854775808.0f )
			return static_cast < uint64_t > ( static_cast < int64_t > ( value - 9223372036854775808.0f ) ) + 9223372036854775808ull;

		return static_cast < uint64_t > ( static_cast < int64_t > ( value ) );

	}

	constexpr uint64_t to_uint64 ( double value ) {

		if ( !( value > 0.0 ) )
			return 0;

		if ( value >= 18446744073709551616.0 )
			return LATHE_UINT64_MOST;

		if ( value >= 9223372036854775808.0 )
			return static_cast < uint64_t > ( static_cast < int64_t > ( value - 9223372036854775808.0 ) ) + 9223372036854775808ull;

		return static_cast < uint64_t > ( static_cast < int64_t > ( value ) );

	}

	constexpr int32_t round_to_int32 ( float value ) {

		return to_int32 ( round ( value ) );

	}

	constexpr int32_t round_to_int32 ( double value ) {

		return to_int32 ( round ( value ) );

	}

	constexpr int32_t floor_to_int32 ( float value ) {

		return to_int32 ( floor ( value ) );

	}

	constexpr int32_t floor_to_int32 ( double value ) {

		return to_int32 ( floor ( value ) );

	}

	constexpr int32_t ceil_to_int32 ( float value ) {

		return to_int32 ( ceil ( value ) );

	}

	constexpr int32_t ceil_to_int32 ( double value ) {

		return to_int32 ( ceil ( value ) );

	}

	constexpr int64_t round_to_int64 ( float value ) {

		return to_int64 ( round ( value ) );

	}

	constexpr int64_t round_to_int64 ( double value ) {

		return to_int64 ( round ( value ) );

	}

	constexpr int64_t floor_to_int64 ( float value ) {

		return to_int64 ( floor ( value ) );

	}

	constexpr int64_t floor_to_int64 ( double value ) {

		return to_int64 ( floor ( value ) );

	}

	constexpr int64_t ceil_to_int64 ( float value ) {

		return to_int64 ( ceil ( value ) );

	}

	constexpr int64_t ceil_to_int64 ( double value ) {

		return to_int64 ( ceil ( value ) );

	}

	float fmod_counted ( float value, float divisor, uint64_t& quotient );

	double fmod_counted ( double value, double divisor, uint64_t& quotient );

	float fmod ( float value, float divisor );

	double fmod ( double value, double divisor );

	float remainder ( float value, float divisor );

	double remainder ( double value, double divisor );

	float wrap ( float value, float least, float most );

	double wrap ( double value, double least, double most );

	float next_after ( float from, float toward );

	double next_after ( double from, double toward );

	float split_exponent ( float value, int32_t& exponent );

	double split_exponent ( double value, int32_t& exponent );

	float scale_exponent ( float value, int32_t exponent );

	double scale_exponent ( double value, int32_t exponent );

}