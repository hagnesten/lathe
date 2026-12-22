#include "sound/formats/vorbis/transform/transform.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool sound::transform_prepare ( vorbis_transform& out, int32_t size ) {

	int32_t half = size / 2;
	int32_t quarter = size / 4;
	int32_t bits = 0;

	if ( size < 8 || ( size & ( size - 1 ) ) != 0 )
		return false;

	while ( ( 1 << bits ) < quarter )
		bits++;

	out = vorbis_transform ( );
	out.size = size;
	out.turn_cos.resize ( quarter / 2 > 0 ? quarter / 2 : 1 );
	out.turn_sin.resize ( out.turn_cos.count ( ) );
	out.shift_cos.resize ( quarter );
	out.shift_sin.resize ( quarter );
	out.reverse.resize ( quarter );
	out.real.resize ( quarter );
	out.imaginary.resize ( quarter );
	out.folded.resize ( half );

	for ( int32_t j = 0; j < out.turn_cos.count ( ); j++ ) {

		double angle = stock::tau * j / quarter;

		out.turn_cos [ j ] = static_cast < float > ( stock::cos ( angle ) );
		out.turn_sin [ j ] = static_cast < float > ( stock::sin ( angle ) );

	}

	for ( int32_t m = 0; m < quarter; m++ ) {

		double angle = stock::pi * ( m + 0.125 ) / half;
		int32_t flipped = 0;

		out.shift_cos [ m ] = static_cast < float > ( stock::cos ( angle ) );
		out.shift_sin [ m ] = static_cast < float > ( stock::sin ( angle ) );

		for ( int32_t b = 0; b < bits; b++ )
			if ( m & ( 1 << b ) )
				flipped |= 1 << ( bits - 1 - b );

		out.reverse [ m ] = flipped;

	}

	return true;

}

void sound::transform_fft ( const vorbis_transform& plan, float* real, float* imaginary ) {

	int32_t count = plan.size / 4;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t j = plan.reverse [ i ];

		if ( j <= i )
			continue;

		float swap = real [ i ];

		real [ i ] = real [ j ];
		real [ j ] = swap;
		swap = imaginary [ i ];
		imaginary [ i ] = imaginary [ j ];
		imaginary [ j ] = swap;

	}

	for ( int32_t span = 2; span <= count; span *= 2 ) {

		int32_t half = span / 2;
		int32_t step = count / span;

		for ( int32_t start = 0; start < count; start += span ) {

			for ( int32_t k = 0; k < half; k++ ) {

				float c = plan.turn_cos [ k * step ];
				float s = plan.turn_sin [ k * step ];
				int32_t a = start + k;
				int32_t b = a + half;
				float br = real [ b ] * c - imaginary [ b ] * s;
				float bi = real [ b ] * s + imaginary [ b ] * c;

				real [ b ] = real [ a ] - br;
				imaginary [ b ] = imaginary [ a ] - bi;
				real [ a ] += br;
				imaginary [ a ] += bi;

			}

		}

	}

}

void sound::transform_turn ( vorbis_transform& plan, const float* spectrum ) {

	int32_t half = plan.size / 2;
	int32_t quarter = plan.size / 4;
	float* real = plan.real.data ( );
	float* imaginary = plan.imaginary.data ( );
	float* folded = plan.folded.data ( );

	for ( int32_t m = 0; m < quarter; m++ ) {

		float a = spectrum [ 2 * m ];
		float b = -spectrum [ half - 1 - 2 * m ];
		float c = plan.shift_cos [ m ];
		float s = plan.shift_sin [ m ];

		real [ m ] = a * c - b * s;
		imaginary [ m ] = a * s + b * c;

	}

	transform_fft ( plan, real, imaginary );

	for ( int32_t p = 0; p < quarter; p++ ) {

		float c = plan.shift_cos [ p ];
		float s = plan.shift_sin [ p ];

		folded [ 2 * p ] = real [ p ] * c - imaginary [ p ] * s;
		folded [ half - 1 - 2 * p ] = real [ p ] * s + imaginary [ p ] * c;

	}

}

void sound::transform_forward ( vorbis_transform& plan, const float* block, float* spectrum ) {

	int32_t half = plan.size / 2;
	int32_t quarter = plan.size / 4;

	for ( int32_t k = 0; k < quarter; k++ ) {

		spectrum [ k ] = -block [ half + quarter - 1 - k ] - block [ half + quarter + k ];
		spectrum [ quarter + k ] = block [ k ] - block [ half - 1 - k ];

	}

	transform_turn ( plan, spectrum );

	for ( int32_t k = 0; k < half; k++ )
		spectrum [ k ] = plan.folded [ k ] / static_cast < float > ( quarter );

}

void sound::transform_inverse ( vorbis_transform& plan, const float* spectrum, float* out ) {

	int32_t size = plan.size;
	int32_t half = size / 2;
	const float* folded = plan.folded.data ( );

	transform_turn ( plan, spectrum );

	for ( int32_t n = 0; n < size; n++ ) {

		int32_t t = n + half / 2;

		if ( t < half )
			out [ n ] = folded [ t ];
		else if ( t < 2 * half )
			out [ n ] = -folded [ 2 * half - 1 - t ];
		else
			out [ n ] = -folded [ t - 2 * half ];

	}

}

void sound::transform_slope ( int32_t length, stock::list < float >& out ) {

	out.resize ( length );

	for ( int32_t j = 0; j < length; j++ ) {

		double inner = stock::sin ( ( j + 0.5 ) / length * stock::half_pi );

		out [ j ] = static_cast < float > ( stock::sin ( stock::half_pi * inner * inner ) );

	}

}

void sound::transform_window ( float* block, int32_t size, const float* left, int32_t left_length, const float* right, int32_t right_length ) {

	int32_t left_start = size / 4 - left_length / 2;
	int32_t right_start = size * 3 / 4 - right_length / 2;

	for ( int32_t i = 0; i < size; i++ ) {

		float weight = 1.0f;

		if ( i < left_start )
			weight = 0.0f;
		else if ( i < left_start + left_length )
			weight = left [ i - left_start ];
		else if ( i >= right_start + right_length )
			weight = 0.0f;
		else if ( i >= right_start )
			weight = right [ right_length - 1 - ( i - right_start ) ];

		block [ i ] *= weight;

	}

}