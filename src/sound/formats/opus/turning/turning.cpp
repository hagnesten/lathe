#include "sound/formats/opus/turning/turning.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

void sound::opus_turning_open ( opus_turning& to, int32_t half ) {

	int32_t quarter = half / 2;

	to.half = half;
	to.cosines.resize ( quarter );
	to.sines.resize ( quarter );
	to.shift_cosines.resize ( quarter );
	to.shift_sines.resize ( quarter );
	to.work.resize ( quarter * 4 );

	for ( int32_t i = 0; i < quarter; i++ ) {

		double angle = stock::tau * i / quarter;
		double shift = stock::pi * ( i + 0.125 ) / half;

		to.cosines [ i ] = static_cast < float > ( stock::cos ( angle ) );
		to.sines [ i ] = static_cast < float > ( stock::sin ( angle ) );
		to.shift_cosines [ i ] = static_cast < float > ( stock::cos ( shift ) );
		to.shift_sines [ i ] = static_cast < float > ( stock::sin ( shift ) );

	}

}

void sound::opus_turning_circle ( opus_turning& of ) {

	int32_t total = of.half / 2;
	int32_t count = total;
	int32_t step = 1;
	float* from = of.work.data ( );
	float* to = from + total * 2;

	while ( count > 1 ) {

		int32_t ways = count % 4 == 0 ? 4 : count % 2 == 0 ? 2 : count % 3 == 0 ? 3 : 5;
		int32_t each = count / ways;

		for ( int32_t i = 0; i < each; i++ ) {

			for ( int32_t w = 0; w < ways; w++ ) {

				float cosines [ 5 ] = { };
				float sines [ 5 ] = { };

				for ( int32_t q = 0; q < ways; q++ ) {

					int32_t at = ( i + each * q ) * w % count * step;

					cosines [ q ] = of.cosines [ at ];
					sines [ q ] = of.sines [ at ];

				}

				for ( int32_t j = 0; j < step; j++ ) {

					float real = 0.0f;
					float other = 0.0f;

					for ( int32_t q = 0; q < ways; q++ ) {

						const float* one = from + ( ( i + each * q ) * step + j ) * 2;

						real += one [ 0 ] * cosines [ q ] - one [ 1 ] * sines [ q ];
						other += one [ 0 ] * sines [ q ] + one [ 1 ] * cosines [ q ];

					}

					float* put = to + ( ( i * ways + w ) * step + j ) * 2;

					put [ 0 ] = real;
					put [ 1 ] = other;

				}

			}

		}

		float* swap = from;

		from = to;
		to = swap;
		count = each;
		step *= ways;

	}

	if ( from != of.work.data ( ) )
		stock::bytes_copy ( to, from, total * 2 * 4 );

}

void sound::opus_turning_flat ( opus_turning& of, const float* from, int32_t step, float* flat ) {

	int32_t half = of.half;
	int32_t quarter = half / 2;
	float* work = of.work.data ( );

	for ( int32_t i = 0; i < quarter; i++ ) {

		float a = from [ 2 * i * step ];
		float b = -from [ ( half - 1 - 2 * i ) * step ];

		work [ 2 * i ] = a * of.shift_cosines [ i ] - b * of.shift_sines [ i ];
		work [ 2 * i + 1 ] = a * of.shift_sines [ i ] + b * of.shift_cosines [ i ];

	}

	opus_turning_circle ( of );

	for ( int32_t i = 0; i < quarter; i++ ) {

		flat [ 2 * i ] = work [ 2 * i ] * of.shift_cosines [ i ] - work [ 2 * i + 1 ] * of.shift_sines [ i ];
		flat [ half - 1 - 2 * i ] = work [ 2 * i ] * of.shift_sines [ i ] + work [ 2 * i + 1 ] * of.shift_cosines [ i ];

	}

}

float sound::opus_turning_weight ( int32_t half, int32_t i, const float* slope, int32_t& at ) {

	float weight = i < OPUS_OVERLAP ? slope [ i ] : i >= half ? slope [ half + OPUS_OVERLAP - 1 - i ] : 1.0f;

	at = i + half - OPUS_OVERLAP / 2;

	if ( at < half )
		return weight;

	at = at < 2 * half ? 2 * half - 1 - at : at - 2 * half;

	return -weight;

}

void sound::opus_turning_back ( opus_turning& of, const float* from, int32_t step, const float* slope, float* out ) {

	float flat [ OPUS_TURNING_MOST ] = { };
	int32_t at = 0;

	opus_turning_flat ( of, from, step, flat );

	for ( int32_t i = 0; i < of.half + OPUS_OVERLAP; i++ ) {

		float weight = opus_turning_weight ( of.half, i, slope, at );

		out [ i ] += flat [ at ] * weight;

	}

}

void sound::opus_turning_forth ( opus_turning& of, const float* from, int32_t step, const float* slope, float* out ) {

	float flat [ OPUS_TURNING_MOST ] = { };
	float turned [ OPUS_TURNING_MOST ] = { };
	float scale = 2.0f / static_cast < float > ( of.half );
	int32_t at = 0;

	for ( int32_t i = 0; i < of.half + OPUS_OVERLAP; i++ ) {

		float weight = opus_turning_weight ( of.half, i, slope, at );

		flat [ at ] += from [ i ] * weight;

	}

	opus_turning_flat ( of, flat, 1, turned );

	for ( int32_t i = 0; i < of.half; i++ )
		out [ i * step ] = turned [ i ] * scale;

}