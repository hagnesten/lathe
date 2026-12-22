#include "sound/effects/bands/bands.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool sound::band_levels::flat ( ) const {

	return of [ 0 ] == 1.0f && of [ 1 ] == 1.0f && of [ 2 ] == 1.0f;

}

bool sound::band_levels::same ( const band_levels& other ) const {

	return of [ 0 ] == other.of [ 0 ] && of [ 1 ] == other.of [ 1 ] && of [ 2 ] == other.of [ 2 ];

}

float sound::band_levels::most ( ) const {

	return stock::max ( of [ 0 ], stock::max ( of [ 1 ], of [ 2 ] ) );

}

double sound::band_answer::gain ( const float* levels ) const {

	double along = 0.0;
	double across = 0.0;

	for ( int32_t b = 0; b < BANDS_COUNT; b++ ) {

		along += real [ b ] * static_cast < double > ( levels [ b ] );
		across += turned [ b ] * static_cast < double > ( levels [ b ] );

	}

	return stock::sqrt ( along * along + across * across );

}

double sound::bands_share ( double edge, int32_t sample_rate ) {

	return 1.0 - stock::exp ( -2.0 * stock::pi * edge / static_cast < double > ( sample_rate ) );

}

double sound::bands_middle ( int32_t band ) {

	return band == 0 ? 250.0 : band == 1 ? 1500.0 : 8000.0;

}

sound::band_answer sound::bands_answer ( double frequency, int32_t sample_rate ) {

	const double shares [ 2 ] = { bands_share ( BANDS_LOW_EDGE, sample_rate ), bands_share ( BANDS_HIGH_EDGE, sample_rate ) };
	double angle = 2.0 * stock::pi * frequency / static_cast < double > ( sample_rate );
	double real [ 2 ] = { };
	double turned [ 2 ] = { };
	band_answer made;

	for ( int32_t i = 0; i < 2; i++ ) {

		double kept = 1.0 - shares [ i ];
		double under = 1.0 - kept * stock::cos ( angle );
		double beside = kept * stock::sin ( angle );
		double whole = under * under + beside * beside;

		real [ i ] = shares [ i ] * under / whole;
		turned [ i ] = -shares [ i ] * beside / whole;

	}

	made.real [ 0 ] = real [ 0 ];
	made.real [ 1 ] = real [ 1 ] - real [ 0 ];
	made.real [ 2 ] = 1.0 - real [ 1 ];
	made.turned [ 0 ] = turned [ 0 ];
	made.turned [ 1 ] = turned [ 1 ] - turned [ 0 ];
	made.turned [ 2 ] = -turned [ 1 ];

	return made;

}

void sound::bands::set ( const band_levels& levels, int32_t glide_frames ) {

	wanted = levels;
	left = stock::max ( glide_frames, 0 );

	if ( left == 0 )
		now = levels;

}

void sound::bands::process ( float* const* planes, int32_t channels, int32_t frames, int32_t sample_rate ) {

	if ( left == 0 && now.flat ( ) ) {

		skip ( );

		return;

	}

	double low_share = bands_share ( BANDS_LOW_EDGE, sample_rate );
	double high_share = bands_share ( BANDS_HIGH_EDGE, sample_rate );
	int32_t gliding = stock::min ( left, frames );
	double steps [ BANDS_COUNT ] = { };

	for ( int32_t b = 0; b < BANDS_COUNT && left > 0; b++ )
		steps [ b ] = ( static_cast < double > ( wanted.of [ b ] ) - static_cast < double > ( now.of [ b ] ) ) / static_cast < double > ( left );

	for ( int32_t c = 0; c < channels; c++ ) {

		double under = low [ c ];
		double below = lower [ c ];
		double gains [ BANDS_COUNT ] = { now.of [ 0 ], now.of [ 1 ], now.of [ 2 ] };

		for ( int32_t i = 0; i < frames; i++ ) {

			double value = static_cast < double > ( planes [ c ] [ i ] );

			for ( int32_t b = 0; b < BANDS_COUNT && i < gliding; b++ )
				gains [ b ] += steps [ b ];

			under += ( value - under ) * low_share;
			below += ( value - below ) * high_share;
			planes [ c ] [ i ] = static_cast < float > ( under * gains [ 0 ] + ( below - under ) * gains [ 1 ] + ( value - below ) * gains [ 2 ] );

		}

		low [ c ] = under;
		lower [ c ] = below;

	}

	for ( int32_t b = 0; b < BANDS_COUNT; b++ )
		now.of [ b ] = gliding == left ? wanted.of [ b ] : now.of [ b ] + static_cast < float > ( steps [ b ] * static_cast < double > ( gliding ) );

	left -= gliding;

}

void sound::bands::skip ( ) {

	now = wanted;
	left = 0;

	for ( int32_t c = 0; c < BANDS_CHANNELS_MOST; c++ ) {

		low [ c ] = 0.0;
		lower [ c ] = 0.0;

	}

}