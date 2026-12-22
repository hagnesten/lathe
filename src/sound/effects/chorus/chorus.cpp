#include "sound/effects/chorus/chorus.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

bool sound::chorus::make ( int32_t channel_count, int32_t rate ) {

	sample_rate = rate;
	fresh = true;

	return rate >= 8000 && line.make ( channel_count, static_cast < int32_t > ( ( CHORUS_DELAY_MOST + CHORUS_DEPTH_MOST ) * static_cast < double > ( rate ) ) + 8 );

}

void sound::chorus::reset ( ) {

	line.reset ( );
	turn = 0.0;
	fresh = true;

}

void sound::chorus::shape ( double hertz, double depth_seconds, double delay_seconds, double feedback_share, double mix ) {

	double rate = static_cast < double > ( sample_rate );

	turn_step = stock::tau * hertz / rate;
	middle = stock::clamp ( delay_seconds, 0.0, CHORUS_DELAY_MOST ) * rate + CHORUS_NEAREST;
	swing = stock::min ( stock::clamp ( depth_seconds, 0.0, CHORUS_DEPTH_MOST ) * rate, middle - CHORUS_NEAREST );
	feedback = static_cast < float > ( stock::clamp ( feedback_share, 0.0, CHORUS_FEEDBACK_MOST ) );
	wet = static_cast < float > ( stock::saturate ( mix ) );

}

void sound::chorus::process ( float* const* planes, int32_t frames ) {

	if ( fresh ) {

		middle_before = middle;
		swing_before = swing;
		wet_before = wet;
		fresh = false;

	}

	double step = 1.0 / static_cast < double > ( frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		double along = static_cast < double > ( i + 1 ) * step;
		double center = stock::lerp ( middle_before, middle, along );
		double depth = stock::lerp ( swing_before, swing, along );
		float share = stock::lerp ( wet_before, wet, static_cast < float > ( along ) );
		double sine = 0.0;
		double cosine = 0.0;

		stock::sin_cos ( turn, sine, cosine );

		for ( int32_t c = 0; c < line.channels; c++ ) {

			float in = planes [ c ] [ i ];
			float out = line.tap_smooth ( c, center + depth * ( ( c & 1 ) ? cosine : sine ) );

			line.write ( c, in + feedback * out );
			planes [ c ] [ i ] = in * ( 1.0f - share ) + out * share;

		}

		line.step ( );
		turn += turn_step;

		if ( turn >= stock::tau )
			turn -= stock::tau;

	}

	middle_before = middle;
	swing_before = swing;
	wet_before = wet;

}