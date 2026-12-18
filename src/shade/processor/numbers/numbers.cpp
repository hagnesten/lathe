#include "shade/processor/numbers/numbers.h"
#include "stock/essentials/bits/bits.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/hyperbolic/hyperbolic.h"
#include "stock/math/exponential/exponential.h"

float shade::processor_real ( uint32_t bits ) {

	return __builtin_bit_cast ( float, bits );

}

uint32_t shade::processor_bits ( float value ) {

	return __builtin_bit_cast ( uint32_t, value );

}

uint32_t shade::processor_bits_of ( double value ) {

	return processor_bits ( static_cast < float > ( value ) );

}

int32_t shade::processor_float_to_int ( float value ) {

	if ( value != value )
		return 0;

	if ( value >= 2147483647.0f )
		return 2147483647;

	if ( value <= -2147483648.0f )
		return static_cast < int32_t > ( 0x80000000u );

	return static_cast < int32_t > ( value );

}

uint32_t shade::processor_float_to_uint ( float value ) {

	if ( value != value || value <= 0.0f )
		return 0;

	if ( value >= 4294967295.0f )
		return 0xFFFFFFFFu;

	return static_cast < uint32_t > ( value );

}

bool shade::processor_is_binary ( uint32_t code ) {

	return ( code >= 128u && code <= 141u ) || ( code >= 164u && code <= 167u ) || ( code >= 170u && code <= 191u ) || ( code >= 194u && code <= 199u );

}

bool shade::processor_is_unary ( uint32_t code ) {

	return code == 83u || ( code >= 109u && code <= 115u ) || code == 124u || code == 126u || code == 127u || code == 156u || code == 157u || code == 168u || code == 200u || code == 204u || code == 205u;

}

bool shade::processor_binary ( uint32_t code, uint32_t a, uint32_t b, uint32_t& out ) {

	float x = processor_real ( a );
	float y = processor_real ( b );
	int32_t i = static_cast < int32_t > ( a );
	int32_t j = static_cast < int32_t > ( b );
	bool unordered = x != x || y != y;

	switch ( code ) {

		case 128u: out = a + b; return true;
		case 129u: out = processor_bits ( x + y ); return true;
		case 130u: out = a - b; return true;
		case 131u: out = processor_bits ( x - y ); return true;
		case 132u: out = a * b; return true;
		case 133u: out = processor_bits ( x * y ); return true;
		case 134u: out = b == 0 ? 0u : a / b; return true;
		case 135u: out = j == 0 ? 0u : ( i == static_cast < int32_t > ( 0x80000000u ) && j == -1 ) ? a : static_cast < uint32_t > ( i / j ); return true;
		case 136u: out = processor_bits ( x / y ); return true;
		case 137u: out = b == 0 ? 0u : a % b; return true;

		case 138u:
		case 139u: {

			if ( j == 0 || j == -1 ) {

				out = 0;

				return true;

			}

			int32_t rest = i % j;

			if ( code == 139u && rest != 0 && ( ( rest < 0 ) != ( j < 0 ) ) )
				rest += j;

			out = static_cast < uint32_t > ( rest );

			return true;

		}

		case 140u: out = processor_bits ( static_cast < float > ( static_cast < double > ( x ) - static_cast < double > ( y ) * stock::trunc ( static_cast < double > ( x ) / static_cast < double > ( y ) ) ) ); return true;
		case 141u: out = processor_bits ( x - y * stock::floor ( x / y ) ); return true;
		case 164u: out = ( a != 0 ) == ( b != 0 ) ? 1u : 0u; return true;
		case 165u: out = ( a != 0 ) != ( b != 0 ) ? 1u : 0u; return true;
		case 166u: out = ( a != 0 || b != 0 ) ? 1u : 0u; return true;
		case 167u: out = ( a != 0 && b != 0 ) ? 1u : 0u; return true;
		case 170u: out = a == b ? 1u : 0u; return true;
		case 171u: out = a != b ? 1u : 0u; return true;
		case 172u: out = a > b ? 1u : 0u; return true;
		case 173u: out = i > j ? 1u : 0u; return true;
		case 174u: out = a >= b ? 1u : 0u; return true;
		case 175u: out = i >= j ? 1u : 0u; return true;
		case 176u: out = a < b ? 1u : 0u; return true;
		case 177u: out = i < j ? 1u : 0u; return true;
		case 178u: out = a <= b ? 1u : 0u; return true;
		case 179u: out = i <= j ? 1u : 0u; return true;
		case 180u: out = x == y ? 1u : 0u; return true;
		case 181u: out = unordered || x == y ? 1u : 0u; return true;
		case 182u: out = !unordered && x != y ? 1u : 0u; return true;
		case 183u: out = x != y ? 1u : 0u; return true;
		case 184u: out = x < y ? 1u : 0u; return true;
		case 185u: out = unordered || x < y ? 1u : 0u; return true;
		case 186u: out = x > y ? 1u : 0u; return true;
		case 187u: out = unordered || x > y ? 1u : 0u; return true;
		case 188u: out = x <= y ? 1u : 0u; return true;
		case 189u: out = unordered || x <= y ? 1u : 0u; return true;
		case 190u: out = x >= y ? 1u : 0u; return true;
		case 191u: out = unordered || x >= y ? 1u : 0u; return true;
		case 194u: out = b < 32 ? a >> b : 0u; return true;
		case 195u: out = static_cast < uint32_t > ( i >> ( b < 32 ? b : 31u ) ); return true;
		case 196u: out = b < 32 ? a << b : 0u; return true;
		case 197u: out = a | b; return true;
		case 198u: out = a ^ b; return true;
		case 199u: out = a & b; return true;
		default: return false;

	}

}

bool shade::processor_unary ( uint32_t code, uint32_t a, uint32_t& out ) {

	float x = processor_real ( a );

	switch ( code ) {

		case 83u:
		case 113u:
		case 114u:
		case 115u:
		case 124u: out = a; return true;
		case 109u: out = processor_float_to_uint ( x ); return true;
		case 110u: out = static_cast < uint32_t > ( processor_float_to_int ( x ) ); return true;
		case 111u: out = processor_bits ( static_cast < float > ( static_cast < int32_t > ( a ) ) ); return true;
		case 112u: out = processor_bits ( static_cast < float > ( a ) ); return true;
		case 126u: out = 0u - a; return true;
		case 127u: out = a ^ 0x80000000u; return true;
		case 156u: out = x != x ? 1u : 0u; return true;
		case 157u: out = ( a & 0x7FFFFFFFu ) == 0x7F800000u ? 1u : 0u; return true;
		case 168u: out = a == 0 ? 1u : 0u; return true;
		case 200u: out = ~a; return true;
		case 204u: out = stock::reverse_bits_32 ( a ); return true;
		case 205u: out = static_cast < uint32_t > ( stock::bit_count ( a ) ); return true;
		default: return false;

	}

}

bool shade::processor_glsl_each ( uint32_t instruction, uint32_t a, uint32_t b, uint32_t c, uint32_t& out ) {

	float x = processor_real ( a );
	float y = processor_real ( b );
	float z = processor_real ( c );
	double d = x;
	int32_t i = static_cast < int32_t > ( a );
	int32_t j = static_cast < int32_t > ( b );
	int32_t k = static_cast < int32_t > ( c );

	switch ( instruction ) {

		case 1u: out = processor_bits ( stock::round ( x ) ); return true;
		case 2u: out = processor_bits ( stock::round_even ( x ) ); return true;
		case 3u: out = processor_bits ( stock::trunc ( x ) ); return true;
		case 4u: out = a & 0x7FFFFFFFu; return true;
		case 5u: out = static_cast < uint32_t > ( i < 0 ? 0 - i : i ); return true;
		case 6u: out = processor_bits ( x > 0.0f ? 1.0f : x < 0.0f ? -1.0f : x ); return true;
		case 7u: out = static_cast < uint32_t > ( i > 0 ? 1 : i < 0 ? -1 : 0 ); return true;
		case 8u: out = processor_bits ( stock::floor ( x ) ); return true;
		case 9u: out = processor_bits ( stock::ceil ( x ) ); return true;
		case 10u: out = processor_bits ( x - stock::floor ( x ) ); return true;
		case 11u: out = processor_bits_of ( d * 0.017453292519943295 ); return true;
		case 12u: out = processor_bits_of ( d * 57.29577951308232 ); return true;
		case 13u: out = processor_bits_of ( stock::sin ( d ) ); return true;
		case 14u: out = processor_bits_of ( stock::cos ( d ) ); return true;
		case 15u: out = processor_bits_of ( stock::tan ( d ) ); return true;
		case 16u: out = processor_bits_of ( stock::asin ( d ) ); return true;
		case 17u: out = processor_bits_of ( stock::acos ( d ) ); return true;
		case 18u: out = processor_bits_of ( stock::atan ( d ) ); return true;
		case 19u: out = processor_bits_of ( stock::sinh ( d ) ); return true;
		case 20u: out = processor_bits_of ( stock::cosh ( d ) ); return true;
		case 21u: out = processor_bits_of ( stock::tanh ( d ) ); return true;
		case 22u: out = processor_bits_of ( ( d < 0.0 ? -1.0 : 1.0 ) * stock::log ( stock::abs ( d ) + stock::sqrt ( d * d + 1.0 ) ) ); return true;
		case 23u: out = processor_bits_of ( stock::log ( d + stock::sqrt ( d * d - 1.0 ) ) ); return true;
		case 24u: out = processor_bits_of ( 0.5 * stock::log ( ( 1.0 + d ) / ( 1.0 - d ) ) ); return true;
		case 25u: out = processor_bits_of ( stock::atan2 ( d, static_cast < double > ( y ) ) ); return true;
		case 26u: out = processor_bits_of ( stock::pow ( d, static_cast < double > ( y ) ) ); return true;
		case 27u: out = processor_bits_of ( stock::exp ( d ) ); return true;
		case 28u: out = processor_bits_of ( stock::log ( d ) ); return true;
		case 29u: out = processor_bits_of ( stock::exp2 ( d ) ); return true;
		case 30u: out = processor_bits_of ( stock::log2 ( d ) ); return true;
		case 31u: out = processor_bits_of ( stock::sqrt ( d ) ); return true;
		case 32u: out = processor_bits_of ( 1.0 / stock::sqrt ( d ) ); return true;
		case 37u: out = y < x ? b : a; return true;
		case 38u: out = b < a ? b : a; return true;
		case 39u: out = j < i ? b : a; return true;
		case 40u: out = x < y ? b : a; return true;
		case 41u: out = a < b ? b : a; return true;
		case 42u: out = i < j ? b : a; return true;
		case 43u: out = processor_bits ( stock::min ( stock::max ( x, y ), z ) ); return true;
		case 44u: out = a < b ? b : a > c ? c : a; return true;
		case 45u: out = static_cast < uint32_t > ( i < j ? j : i > k ? k : i ); return true;
		case 46u: out = processor_bits ( x * ( 1.0f - z ) + y * z ); return true;
		case 48u: out = processor_bits ( y < x ? 0.0f : 1.0f ); return true;

		case 49u: {

			float t = stock::min ( stock::max ( ( z - x ) / ( y - x ), 0.0f ), 1.0f );

			out = processor_bits ( t * t * ( 3.0f - 2.0f * t ) );

			return true;

		}

		case 50u: out = processor_bits_of ( d * static_cast < double > ( y ) + static_cast < double > ( z ) ); return true;
		case 53u: out = processor_bits_of ( stock::scale_exponent ( d, j ) ); return true;
		case 73u: out = a == 0 ? 0xFFFFFFFFu : static_cast < uint32_t > ( stock::trailing_zeros ( a ) ); return true;
		case 74u: out = ( i == 0 || i == -1 ) ? 0xFFFFFFFFu : static_cast < uint32_t > ( stock::bit_width ( i < 0 ? ~a : a ) - 1 ); return true;
		case 75u: out = a == 0 ? 0xFFFFFFFFu : static_cast < uint32_t > ( stock::bit_width ( a ) - 1 ); return true;
		case 79u: out = x != x ? b : y != y ? a : y < x ? b : a; return true;
		case 80u: out = x != x ? b : y != y ? a : x < y ? b : a; return true;
		case 81u: out = processor_bits ( x != x ? y : stock::min ( stock::max ( x, y ), z ) ); return true;
		default: return false;

	}

}

bool shade::processor_glsl_whole ( uint32_t instruction, int32_t rows, const uint32_t* a, const uint32_t* b, const uint32_t* c, uint32_t* out ) {

	double dot_ab = 0.0;
	double dot_aa = 0.0;
	double gap = 0.0;

	for ( int32_t r = 0; r < rows; r++ ) {

		double x = processor_real ( a [ r ] );
		double y = b ? processor_real ( b [ r ] ) : 0.0;

		dot_ab += x * y;
		dot_aa += x * x;
		gap += ( x - y ) * ( x - y );

	}

	switch ( instruction ) {

		case 66u:

			out [ 0 ] = processor_bits_of ( stock::sqrt ( dot_aa ) );

			return true;

		case 67u:

			out [ 0 ] = processor_bits_of ( stock::sqrt ( gap ) );

			return true;

		case 68u: {

			double u [ 3 ] = { processor_real ( a [ 0 ] ), processor_real ( a [ 1 ] ), processor_real ( a [ 2 ] ) };
			double v [ 3 ] = { processor_real ( b [ 0 ] ), processor_real ( b [ 1 ] ), processor_real ( b [ 2 ] ) };

			out [ 0 ] = processor_bits_of ( u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ] );
			out [ 1 ] = processor_bits_of ( u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ] );
			out [ 2 ] = processor_bits_of ( u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] );

			return true;

		}

		case 69u: {

			double size = stock::sqrt ( dot_aa );

			for ( int32_t r = 0; r < rows; r++ )
				out [ r ] = processor_bits_of ( processor_real ( a [ r ] ) / size );

			return true;

		}

		case 70u: {

			double toward = 0.0;

			for ( int32_t r = 0; r < rows; r++ )
				toward += static_cast < double > ( processor_real ( c [ r ] ) ) * processor_real ( b [ r ] );

			for ( int32_t r = 0; r < rows; r++ )
				out [ r ] = toward < 0.0 ? a [ r ] : a [ r ] ^ 0x80000000u;

			return true;

		}

		case 71u:

			for ( int32_t r = 0; r < rows; r++ )
				out [ r ] = processor_bits_of ( processor_real ( a [ r ] ) - 2.0 * dot_ab * processor_real ( b [ r ] ) );

			return true;

		case 72u: {

			double eta = processor_real ( c [ 0 ] );
			double k = 1.0 - eta * eta * ( 1.0 - dot_ab * dot_ab );

			for ( int32_t r = 0; r < rows; r++ )
				out [ r ] = k < 0.0 ? 0u : processor_bits_of ( eta * processor_real ( a [ r ] ) - ( eta * dot_ab + stock::sqrt ( k ) ) * processor_real ( b [ r ] ) );

			return true;

		}

		default:

			return false;

	}

}

double shade::processor_determinant ( const double* matrix, int32_t size ) {

	double work [ 16 ] = { };
	double result = 1.0;

	for ( int32_t i = 0; i < size * size; i++ )
		work [ i ] = matrix [ i ];

	for ( int32_t c = 0; c < size; c++ ) {

		int32_t pivot = c;

		for ( int32_t r = c + 1; r < size; r++ )
			if ( stock::abs ( work [ c * size + r ] ) > stock::abs ( work [ c * size + pivot ] ) )
				pivot = r;

		if ( work [ c * size + pivot ] == 0.0 )
			return 0.0;

		if ( pivot != c ) {

			for ( int32_t k = 0; k < size; k++ ) {

				double kept = work [ k * size + c ];

				work [ k * size + c ] = work [ k * size + pivot ];
				work [ k * size + pivot ] = kept;

			}

			result = -result;

		}

		result *= work [ c * size + c ];

		for ( int32_t r = c + 1; r < size; r++ ) {

			double factor = work [ c * size + r ] / work [ c * size + c ];

			for ( int32_t k = c; k < size; k++ )
				work [ k * size + r ] -= factor * work [ k * size + c ];

		}

	}

	return result;

}

bool shade::processor_inverse ( const uint32_t* matrix, int32_t size, uint32_t* out ) {

	double work [ 4 ] [ 8 ] = { };

	for ( int32_t r = 0; r < size; r++ ) {

		for ( int32_t c = 0; c < size; c++ )
			work [ r ] [ c ] = processor_real ( matrix [ c * size + r ] );

		work [ r ] [ size + r ] = 1.0;

	}

	for ( int32_t c = 0; c < size; c++ ) {

		int32_t pivot = c;

		for ( int32_t r = c + 1; r < size; r++ )
			if ( stock::abs ( work [ r ] [ c ] ) > stock::abs ( work [ pivot ] [ c ] ) )
				pivot = r;

		if ( work [ pivot ] [ c ] == 0.0 )
			return false;

		for ( int32_t k = 0; k < size * 2; k++ ) {

			double kept = work [ c ] [ k ];

			work [ c ] [ k ] = work [ pivot ] [ k ];
			work [ pivot ] [ k ] = kept;

		}

		double scale = 1.0 / work [ c ] [ c ];

		for ( int32_t k = 0; k < size * 2; k++ )
			work [ c ] [ k ] *= scale;

		for ( int32_t r = 0; r < size; r++ ) {

			if ( r == c )
				continue;

			double factor = work [ r ] [ c ];

			for ( int32_t k = 0; k < size * 2; k++ )
				work [ r ] [ k ] -= factor * work [ c ] [ k ];

		}

	}

	for ( int32_t r = 0; r < size; r++ )
		for ( int32_t c = 0; c < size; c++ )
			out [ c * size + r ] = processor_bits_of ( work [ r ] [ size + c ] );

	return true;

}