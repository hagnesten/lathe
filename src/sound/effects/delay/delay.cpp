#include "sound/effects/delay/delay.h"
#include "stock/math/scalar/scalar.h"

bool sound::delay::make ( int32_t channel_count, int32_t rate ) {

	sample_rate = rate;
	fresh = true;

	if ( rate < 8000 || !line.make ( channel_count, static_cast < int32_t > ( DELAY_SECONDS_MOST * static_cast < double > ( rate ) ) + 4 ) )
		return false;

	shape ( 0.25, 0.35, 0.3 );

	return true;

}

void sound::delay::reset ( ) {

	line.reset ( );
	fresh = true;

}

void sound::delay::shape ( double seconds, double feedback_share, double mix ) {

	wanted = stock::clamp ( seconds * static_cast < double > ( sample_rate ), 1.0, static_cast < double > ( line.room - 2 ) );
	feedback = static_cast < float > ( stock::clamp ( feedback_share, 0.0, DELAY_FEEDBACK_MOST ) );
	wet = static_cast < float > ( stock::clamp ( mix, 0.0, 1.0 ) );

}

void sound::delay::process ( float* const* planes, int32_t frames ) {

	if ( fresh ) {

		length = wanted;
		wet_before = wet;
		fresh = false;

	}

	float step = 1.0f / static_cast < float > ( frames );

	for ( int32_t i = 0; i < frames; i++ ) {

		float along = static_cast < float > ( i + 1 ) * step;
		float wet_now = wet_before == wet ? wet : wet_before + ( wet - wet_before ) * along;
		float dry = 1.0f - wet_now;

		for ( int32_t c = 0; c < line.channels; c++ ) {

			float in = planes [ c ] [ i ];
			float out = line.tap ( c, wanted );

			if ( length != wanted ) {

				float was = line.tap ( c, length );

				out = was + ( out - was ) * along;

			}

			line.write ( c, in + feedback * out );
			planes [ c ] [ i ] = in * dry + out * wet_now;

		}

		line.step ( );

	}

	length = wanted;
	wet_before = wet;

}