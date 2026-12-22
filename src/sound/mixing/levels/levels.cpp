#include "sound/mixing/levels/levels.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/exponential/exponential.h"

float sound::decibels_to_gain ( float decibels ) {

	if ( decibels <= LEVELS_SILENT_DECIBELS )
		return 0.0f;

	return static_cast < float > ( stock::exp ( decibels * LEVELS_NEPERS_IN_DECIBEL ) );

}

float sound::gain_to_decibels ( float gain ) {

	if ( !( gain > 0.0f ) )
		return LEVELS_SILENT_DECIBELS;

	return stock::max ( static_cast < float > ( LEVELS_DECIBELS_IN_NEPER * stock::log ( static_cast < double > ( gain ) ) ), LEVELS_SILENT_DECIBELS );

}

void sound::pan_gains ( float pan, float& left, float& right ) {

	double angle = ( stock::clamp ( static_cast < double > ( pan ), -1.0, 1.0 ) + 1.0 ) * stock::quarter_pi;

	left = static_cast < float > ( stock::cos ( angle ) );
	right = static_cast < float > ( stock::sin ( angle ) );

	if ( pan <= -1.0f )
		right = 0.0f;

	if ( pan >= 1.0f )
		left = 0.0f;

}

void sound::default_matrix ( int32_t in_channels, int32_t out_channels, float pan, float* gains ) {

	for ( int32_t i = 0; i < in_channels * out_channels; i++ )
		gains [ i ] = 0.0f;

	if ( in_channels <= 0 || out_channels <= 0 )
		return;

	if ( out_channels == 1 ) {

		for ( int32_t i = 0; i < in_channels; i++ )
			gains [ i ] = 1.0f / static_cast < float > ( in_channels );

		return;

	}

	if ( in_channels == 1 ) {

		pan_gains ( pan, gains [ 0 ], gains [ 1 ] );

		return;

	}

	if ( in_channels == 2 ) {

		double side = stock::clamp ( static_cast < double > ( pan ), -1.0, 1.0 );

		gains [ 0 ] = side > 0.0 ? static_cast < float > ( stock::cos ( side * stock::half_pi ) ) : 1.0f;
		gains [ out_channels + 1 ] = side < 0.0 ? static_cast < float > ( stock::cos ( -side * stock::half_pi ) ) : 1.0f;

		if ( side >= 1.0 )
			gains [ 0 ] = 0.0f;

		if ( side <= -1.0 )
			gains [ out_channels + 1 ] = 0.0f;

		return;

	}

	for ( int32_t i = 0; i < in_channels; i++ )
		gains [ i * out_channels + i % out_channels ] = 1.0f;

}