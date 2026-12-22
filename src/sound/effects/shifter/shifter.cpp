#include "sound/effects/shifter/shifter.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool sound::shifter::make ( int32_t channel_count, int32_t sample_rate ) {

	if ( channel_count < 1 || channel_count > SHIFTER_CHANNELS_MOST || sample_rate < 8000 )
		return false;

	int32_t size = 256;

	while ( size * 24 < sample_rate )
		size *= 2;

	if ( !fourier_prepare ( plan, size ) )
		return false;

	int32_t bins = fourier_bins ( plan );

	channels = channel_count;
	hop = size / SHIFTER_OVERLAP;
	fourier_window ( size, window );
	block.resize ( size );
	moved_real.resize ( bins );
	moved_imaginary.resize ( bins );
	power.resize ( bins );
	turned.resize ( bins );
	turned_before.resize ( bins );
	shifts.resize ( bins );
	boosts.resize ( bins );

	for ( int32_t c = 0; c < channels; c++ ) {

		heard [ c ].resize ( size );
		made [ c ].resize ( size );
		real [ c ].resize ( bins );
		imaginary [ c ].resize ( bins );
		real_before [ c ].resize ( bins );
		imaginary_before [ c ].resize ( bins );

	}

	reset ( );

	return true;

}

void sound::shifter::reset ( ) {

	at = 0;

	for ( int32_t c = 0; c < channels; c++ ) {

		stock::bytes_zero ( heard [ c ].data ( ), heard [ c ].count ( ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_zero ( made [ c ].data ( ), made [ c ].count ( ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_zero ( real [ c ].data ( ), real [ c ].count ( ) * static_cast < int64_t > ( sizeof ( float ) ) );
		stock::bytes_zero ( imaginary [ c ].data ( ), imaginary [ c ].count ( ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	stock::bytes_zero ( turned.data ( ), turned.count ( ) * static_cast < int64_t > ( sizeof ( double ) ) );

}

void sound::shifter::shape ( double semitones ) {

	ratio = stock::exp2 ( stock::clamp ( semitones, -SHIFTER_SEMITONES_MOST, SHIFTER_SEMITONES_MOST ) / 12.0 );

}

int32_t sound::shifter::latency ( ) const {

	return plan.size;

}

void sound::shifter::process ( float* const* planes, int32_t frames ) {

	for ( int32_t done = 0; done < frames; ) {

		int32_t count = stock::min ( hop - at % hop, frames - done );

		for ( int32_t c = 0; c < channels; c++ ) {

			float* plane = planes [ c ] + done;
			float* in = heard [ c ].data ( ) + at;
			float* out = made [ c ].data ( ) + at;

			for ( int32_t i = 0; i < count; i++ ) {

				in [ i ] = plane [ i ];
				plane [ i ] = out [ i ];
				out [ i ] = 0.0f;

			}

		}

		done += count;
		at = ( at + count ) & ( plan.size - 1 );

		if ( at % hop == 0 )
			frame ( );

	}

}

void sound::shifter::frame ( ) {

	int32_t bins = fourier_bins ( plan );
	int32_t mask = plan.size - 1;

	for ( int32_t k = 0; k < bins; k++ )
		power [ k ] = 0.0f;

	for ( int32_t c = 0; c < channels; c++ ) {

		stock::swap ( real [ c ], real_before [ c ] );
		stock::swap ( imaginary [ c ], imaginary_before [ c ] );

		for ( int32_t i = 0; i < plan.size; i++ )
			block [ i ] = heard [ c ] [ ( at + i ) & mask ] * window [ i ];

		fourier_forward ( plan, block.data ( ), real [ c ].data ( ), imaginary [ c ].data ( ) );

		for ( int32_t k = 0; k < bins; k++ )
			power [ k ] += real [ c ] [ k ] * real [ c ] [ k ] + imaginary [ c ] [ k ] * imaginary [ c ] [ k ];

	}

	plan_shifts ( );

	for ( int32_t c = 0; c < channels; c++ ) {

		move_bins ( c );
		fourier_back ( plan, moved_real.data ( ), moved_imaginary.data ( ), block.data ( ) );

		for ( int32_t i = 0; i < plan.size; i++ )
			made [ c ] [ ( at + i ) & mask ] += block [ i ] * window [ i ] * SHIFTER_SCALE;

	}

}

double sound::shifter::true_bin ( int32_t peak ) const {

	int32_t loudest = 0;
	float most = -1.0f;

	for ( int32_t c = 0; c < channels; c++ ) {

		float loud = real [ c ] [ peak ] * real [ c ] [ peak ] + imaginary [ c ] [ peak ] * imaginary [ c ] [ peak ];

		if ( loud <= most )
			continue;

		most = loud;
		loudest = c;

	}

	double now_real = real [ loudest ] [ peak ];
	double now_imaginary = imaginary [ loudest ] [ peak ];
	double was_real = real_before [ loudest ] [ peak ];
	double was_imaginary = imaginary_before [ loudest ] [ peak ];
	double moved = stock::atan2 ( now_imaginary * was_real - now_real * was_imaginary, now_real * was_real + now_imaginary * was_imaginary );
	double wanted = stock::tau * static_cast < double > ( peak % SHIFTER_OVERLAP ) / SHIFTER_OVERLAP;

	return static_cast < double > ( peak ) + stock::remainder ( moved - wanted, stock::tau ) * SHIFTER_OVERLAP / stock::tau;

}

void sound::shifter::plan_shifts ( ) {

	int32_t bins = fourier_bins ( plan );
	int32_t start = 0;
	int32_t peak = -1;

	stock::swap ( turned, turned_before );

	for ( int32_t k = 1; k <= bins; k++ ) {

		bool rises = k < bins && power [ k ] > SHIFTER_FLOOR && power [ k ] > power [ k - 1 ] && ( k < 2 || power [ k ] > power [ k - 2 ] ) && ( k + 1 >= bins || power [ k ] >= power [ k + 1 ] ) && ( k + 2 >= bins || power [ k ] >= power [ k + 2 ] );

		if ( !rises && k < bins )
			continue;

		int32_t end = bins;

		if ( peak >= 0 && k < bins ) {

			end = peak + 1;

			for ( int32_t j = peak + 1; j <= k; j++ )
				if ( power [ j ] < power [ end ] )
					end = j;

		}

		if ( peak >= 0 ) {

			double away = true_bin ( peak ) * ( ratio - 1.0 );
			double angle = stock::remainder ( turned_before [ peak ] + stock::tau * away / SHIFTER_OVERLAP, stock::tau );
			int32_t shift = stock::round_to_int32 ( away );
			double boost = 1.0 / shifter_kept ( away - static_cast < double > ( shift ) );

			for ( int32_t j = start; j < end; j++ ) {

				shifts [ j ] = shift;
				boosts [ j ] = boost;
				turned [ j ] = angle;

			}

			start = end;

		}

		peak = k;

	}

	for ( int32_t j = start; j < bins; j++ ) {

		shifts [ j ] = 0;
		boosts [ j ] = 1.0;
		turned [ j ] = 0.0;

	}

}

double sound::shifter_kept ( double bins_off ) {

	double square = bins_off * bins_off;
	double turn = stock::pi * bins_off;
	double level = stock::abs ( bins_off ) < 1e-6 ? 1.0 : stock::sin ( turn ) / turn;

	return level * 4.0 / ( ( 1.0 - square ) * ( 4.0 - square ) );

}

void sound::shifter::move_bins ( int32_t channel ) {

	int32_t bins = fourier_bins ( plan );
	const float* from_real = real [ channel ].data ( );
	const float* from_imaginary = imaginary [ channel ].data ( );

	stock::bytes_zero ( moved_real.data ( ), bins * static_cast < int64_t > ( sizeof ( float ) ) );
	stock::bytes_zero ( moved_imaginary.data ( ), bins * static_cast < int64_t > ( sizeof ( float ) ) );

	for ( int32_t k = 0; k < bins; ) {

		int32_t shift = shifts [ k ];
		double angle = turned [ k ];
		double boost = boosts [ k ];
		double sine = 0.0;
		double cosine = 0.0;

		stock::sin_cos ( angle, sine, cosine );

		float turn_real = static_cast < float > ( ( ( shift & 1 ) ? -cosine : cosine ) * boost );
		float turn_imaginary = static_cast < float > ( ( ( shift & 1 ) ? -sine : sine ) * boost );

		for ( ; k < bins && shifts [ k ] == shift && turned [ k ] == angle && boosts [ k ] == boost; k++ ) {

			int32_t to = k + shift;

			if ( to < 0 || to >= bins )
				continue;

			moved_real [ to ] += from_real [ k ] * turn_real - from_imaginary [ k ] * turn_imaginary;
			moved_imaginary [ to ] += from_real [ k ] * turn_imaginary + from_imaginary [ k ] * turn_real;

		}

	}

	moved_imaginary [ 0 ] = 0.0f;
	moved_imaginary [ bins - 1 ] = 0.0f;

}