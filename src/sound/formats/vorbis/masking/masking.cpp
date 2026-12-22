#include "sound/formats/vorbis/masking/masking.h"
#include "sound/formats/vorbis/floors/floors.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

double sound::masking_quiet ( double hertz ) {

	double kilo = stock::max ( hertz, 20.0 ) / 1000.0;
	double dip = kilo - 3.3;

	return 3.64 * stock::pow ( kilo, -0.8 ) - 6.5 * stock::exp ( -0.6 * dip * dip ) + 0.001 * kilo * kilo * kilo * kilo;

}

void sound::masking_prepare ( vorbis_masking& plan, int32_t half, int32_t rate ) {

	double bin = rate * 0.5 / half;
	int32_t least = half >= 512 ? 4 : 2;

	plan = vorbis_masking ( );
	plan.half = half;

	for ( int32_t at = 0; at < half && plan.bands < MASKING_BANDS_MOST; ) {

		double low = floors_bark ( at * bin );
		int32_t end = at + least;

		while ( end < half && floors_bark ( end * bin ) - low < MASKING_BAND )
			end++;

		if ( half - end < least || plan.bands == MASKING_BANDS_MOST - 1 )
			end = half;

		double middle = ( at + end ) * 0.5 * bin;

		plan.starts [ plan.bands ] = at;
		plan.barks [ plan.bands ] = floors_bark ( middle );
		plan.quiet [ plan.bands ] = stock::pow ( 10.0, ( stock::min ( masking_quiet ( middle ), 60.0 ) - MASKING_FULL ) * 0.1 );
		plan.bands++;
		plan.starts [ plan.bands ] = end;
		at = end;

	}

	plan.spread.resize ( plan.bands * plan.bands );

	for ( int32_t to = 0; to < plan.bands; to++ ) {

		for ( int32_t from = 0; from < plan.bands; from++ ) {

			double away = plan.barks [ to ] - plan.barks [ from ];

			plan.spread [ to * plan.bands + from ] = stock::pow ( 10.0, -( away > 0.0 ? away * MASKING_ABOVE : -away * MASKING_BELOW ) * 0.1 );

		}

	}

}

void sound::masking_steps ( const vorbis_masking& plan, const float* spectrum, int32_t quality, double* out ) {

	double hidden [ MASKING_BANDS_MOST ] = { };
	double better = ( quality - MASKING_MIDDLE ) * MASKING_QUALITY;

	for ( int32_t b = 0; b < plan.bands; b++ ) {

		double sum = 0.0;
		double logs = 0.0;
		int32_t count = plan.starts [ b + 1 ] - plan.starts [ b ];

		for ( int32_t i = plan.starts [ b ]; i < plan.starts [ b + 1 ]; i++ ) {

			double power = static_cast < double > ( spectrum [ i ] ) * static_cast < double > ( spectrum [ i ] ) + 1.0e-20;

			sum += power;
			logs += stock::log10 ( power );

		}

		double mean = sum / count;
		double flat = 10.0 * ( logs / count - stock::log10 ( mean ) );
		double judged = stock::saturate ( ( count - MASKING_FEW ) / MASKING_ENOUGH );
		double tonal = stock::lerp ( 1.0, stock::saturate ( ( -flat - MASKING_FLAT ) / MASKING_PEAKED ), judged );
		double under = stock::lerp ( MASKING_NOISE, MASKING_TONE, tonal ) + better;

		hidden [ b ] = mean * stock::pow ( 10.0, -under * 0.1 );

	}

	for ( int32_t to = 0; to < plan.bands; to++ ) {

		double masked = 0.0;

		for ( int32_t from = 0; from < plan.bands; from++ )
			masked += hidden [ from ] * plan.spread [ to * plan.bands + from ];

		out [ to ] = 10.0 * stock::log10 ( stock::max ( masked, plan.quiet [ to ] ) ) + MASKING_STEP;

	}

}

double sound::masking_at ( const vorbis_masking& plan, const double* steps, int32_t bin ) {

	double before = 0.0;

	for ( int32_t b = 0; b < plan.bands; b++ ) {

		double middle = ( plan.starts [ b ] + plan.starts [ b + 1 ] ) * 0.5;

		if ( bin <= middle )
			return b == 0 ? steps [ 0 ] : stock::lerp ( steps [ b - 1 ], steps [ b ], ( bin - before ) / ( middle - before ) );

		before = middle;

	}

	return steps [ plan.bands - 1 ];

}