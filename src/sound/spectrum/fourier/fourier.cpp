#include "sound/spectrum/fourier/fourier.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool sound::fourier_prepare ( fourier& plan, int32_t size ) {

	if ( size < FOURIER_LEAST || size > FOURIER_MOST || ( size & ( size - 1 ) ) != 0 )
		return false;

	int32_t half = size / 2;

	plan.size = size;
	plan.reverse.resize ( half );
	plan.turn_cos.resize ( half );
	plan.turn_sin.resize ( half );
	plan.split_cos.resize ( half / 2 + 1 );
	plan.split_sin.resize ( half / 2 + 1 );
	plan.reverse [ 0 ] = 0;
	plan.turn_cos [ 0 ] = 1.0f;
	plan.turn_sin [ 0 ] = 0.0f;

	for ( int32_t i = 1; i < half; i++ )
		plan.reverse [ i ] = plan.reverse [ i >> 1 ] / 2 + ( ( i & 1 ) ? half / 2 : 0 );

	for ( int32_t span = 1; span < half; span *= 2 ) {

		for ( int32_t i = 0; i < span; i++ ) {

			double angle = -stock::pi * static_cast < double > ( i ) / static_cast < double > ( span );

			plan.turn_cos [ span + i ] = static_cast < float > ( stock::cos ( angle ) );
			plan.turn_sin [ span + i ] = static_cast < float > ( stock::sin ( angle ) );

		}

	}

	for ( int32_t i = 0; i <= half / 2; i++ ) {

		double angle = -stock::tau * static_cast < double > ( i ) / static_cast < double > ( size );

		plan.split_cos [ i ] = static_cast < float > ( stock::cos ( angle ) );
		plan.split_sin [ i ] = static_cast < float > ( stock::sin ( angle ) );

	}

	return true;

}

int32_t sound::fourier_bins ( const fourier& plan ) {

	return plan.size / 2 + 1;

}

void sound::fourier_pass ( const fourier& plan, float* real, float* imaginary ) {

	int32_t half = plan.size / 2;

	for ( int32_t span = 1; span < half; span *= 2 ) {

		const float* cosines = plan.turn_cos.data ( ) + span;
		const float* sines = plan.turn_sin.data ( ) + span;

		for ( int32_t start = 0; start < half; start += span * 2 ) {

			float* low_real = real + start;
			float* low_imaginary = imaginary + start;
			float* high_real = low_real + span;
			float* high_imaginary = low_imaginary + span;

			for ( int32_t i = 0; i < span; i++ ) {

				float turned_real = high_real [ i ] * cosines [ i ] - high_imaginary [ i ] * sines [ i ];
				float turned_imaginary = high_real [ i ] * sines [ i ] + high_imaginary [ i ] * cosines [ i ];

				high_real [ i ] = low_real [ i ] - turned_real;
				high_imaginary [ i ] = low_imaginary [ i ] - turned_imaginary;
				low_real [ i ] += turned_real;
				low_imaginary [ i ] += turned_imaginary;

			}

		}

	}

}

void sound::fourier_forward ( const fourier& plan, const float* block, float* real, float* imaginary ) {

	int32_t half = plan.size / 2;

	for ( int32_t i = 0; i < half; i++ ) {

		int32_t from = plan.reverse [ i ] * 2;

		real [ i ] = block [ from ];
		imaginary [ i ] = block [ from + 1 ];

	}

	fourier_pass ( plan, real, imaginary );

	float first = real [ 0 ];

	real [ 0 ] = first + imaginary [ 0 ];
	real [ half ] = first - imaginary [ 0 ];
	imaginary [ 0 ] = 0.0f;
	imaginary [ half ] = 0.0f;

	for ( int32_t i = 1; i <= half / 2; i++ ) {

		int32_t other = half - i;
		float even_real = ( real [ i ] + real [ other ] ) * 0.5f;
		float even_imaginary = ( imaginary [ i ] - imaginary [ other ] ) * 0.5f;
		float odd_real = ( imaginary [ i ] + imaginary [ other ] ) * 0.5f;
		float odd_imaginary = ( real [ other ] - real [ i ] ) * 0.5f;
		float turned_real = odd_real * plan.split_cos [ i ] - odd_imaginary * plan.split_sin [ i ];
		float turned_imaginary = odd_real * plan.split_sin [ i ] + odd_imaginary * plan.split_cos [ i ];

		real [ i ] = even_real + turned_real;
		imaginary [ i ] = even_imaginary + turned_imaginary;
		real [ other ] = even_real - turned_real;
		imaginary [ other ] = turned_imaginary - even_imaginary;

	}

}

void sound::fourier_back ( const fourier& plan, float* real, float* imaginary, float* block ) {

	int32_t half = plan.size / 2;
	float scale = 1.0f / static_cast < float > ( half );
	float first = real [ 0 ];

	real [ 0 ] = ( first + real [ half ] ) * 0.5f;
	imaginary [ 0 ] = ( first - real [ half ] ) * 0.5f;

	for ( int32_t i = 1; i <= half / 2; i++ ) {

		int32_t other = half - i;
		float even_real = ( real [ i ] + real [ other ] ) * 0.5f;
		float even_imaginary = ( imaginary [ i ] - imaginary [ other ] ) * 0.5f;
		float turned_real = ( real [ i ] - real [ other ] ) * 0.5f;
		float turned_imaginary = ( imaginary [ i ] + imaginary [ other ] ) * 0.5f;
		float odd_real = turned_real * plan.split_cos [ i ] + turned_imaginary * plan.split_sin [ i ];
		float odd_imaginary = turned_imaginary * plan.split_cos [ i ] - turned_real * plan.split_sin [ i ];

		real [ i ] = even_real - odd_imaginary;
		imaginary [ i ] = even_imaginary + odd_real;
		real [ other ] = even_real + odd_imaginary;
		imaginary [ other ] = odd_real - even_imaginary;

	}

	for ( int32_t i = 0; i < half; i++ ) {

		int32_t to = plan.reverse [ i ];

		if ( to <= i )
			continue;

		stock::swap ( real [ i ], real [ to ] );
		stock::swap ( imaginary [ i ], imaginary [ to ] );

	}

	fourier_pass ( plan, imaginary, real );

	for ( int32_t i = 0; i < half; i++ ) {

		block [ i * 2 ] = real [ i ] * scale;
		block [ i * 2 + 1 ] = imaginary [ i ] * scale;

	}

}

void sound::fourier_window ( int32_t size, stock::list < float >& out ) {

	out.resize ( size );

	for ( int32_t i = 0; i < size; i++ )
		out [ i ] = static_cast < float > ( 0.5 - 0.5 * stock::cos ( stock::tau * static_cast < double > ( i ) / static_cast < double > ( size ) ) );

}