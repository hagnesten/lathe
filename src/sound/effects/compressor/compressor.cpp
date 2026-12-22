#include "sound/effects/compressor/compressor.h"
#include "sound/mixing/levels/levels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

void sound::compressor::shape ( double threshold_decibels, double ratio_wanted, double knee_decibels, double makeup_decibels, double attack_seconds, double release_seconds, int32_t sample_rate ) {

	threshold = threshold_decibels;
	ratio = stock::max ( ratio_wanted, 1.0 );
	knee = stock::max ( knee_decibels, 0.0 );
	makeup = makeup_decibels;
	attack_keep = compressor_keep ( attack_seconds, sample_rate );
	release_keep = compressor_keep ( release_seconds, sample_rate );
	quiet = stock::exp ( ( threshold - knee * 0.5 ) * LEVELS_NEPERS_IN_DECIBEL );

}

void sound::compressor::reset ( ) {

	reduction = 0.0;
	deepest = 0.0;
	fresh = true;

}

double sound::compressor::curve ( double level ) const {

	double over = level - threshold;
	double slope = 1.0 / ratio - 1.0;

	if ( knee > 0.0 && 2.0 * stock::abs ( over ) <= knee ) {

		double into = over + knee * 0.5;

		return slope * into * into / ( 2.0 * knee );

	}

	return over > 0.0 ? slope * over : 0.0;

}

void sound::compressor::process ( float* const* planes, const float* const* key, int32_t channels, int32_t frames ) {

	if ( fresh )
		makeup_before = makeup;

	const float* const* listen = key ? key : planes;
	double still = stock::exp ( makeup * LEVELS_NEPERS_IN_DECIBEL );
	double step = ( makeup - makeup_before ) / static_cast < double > ( frames );
	bool gliding = makeup_before != makeup;

	fresh = false;
	deepest = 0.0;

	for ( int32_t i = 0; i < frames; i++ ) {

		double peak = 0.0;

		for ( int32_t c = 0; c < channels; c++ )
			peak = stock::max ( peak, stock::abs ( static_cast < double > ( listen [ c ] [ i ] ) ) );

		double wanted = peak > quiet ? curve ( LEVELS_DECIBELS_IN_NEPER * stock::log ( peak ) ) : 0.0;
		double keep = wanted < reduction ? attack_keep : release_keep;

		reduction = keep * reduction + ( 1.0 - keep ) * wanted;

		if ( reduction > COMPRESSOR_SETTLED )
			reduction = 0.0;

		deepest = stock::min ( deepest, reduction );

		double lift = gliding ? makeup_before + step * static_cast < double > ( i + 1 ) : makeup;
		double gain = reduction == 0.0 && !gliding ? still : stock::exp ( ( reduction + lift ) * LEVELS_NEPERS_IN_DECIBEL );

		for ( int32_t c = 0; c < channels; c++ )
			planes [ c ] [ i ] = static_cast < float > ( static_cast < double > ( planes [ c ] [ i ] ) * gain );

	}

	makeup_before = makeup;

}

double sound::compressor_keep ( double seconds, int32_t sample_rate ) {

	if ( !( seconds > 0.0 ) || sample_rate <= 0 )
		return 0.0;

	return stock::exp ( -1.0 / ( seconds * static_cast < double > ( sample_rate ) ) );

}