#include "sound/effects/distortion/distortion.h"
#include "sound/mixing/levels/levels.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void sound::distortion::shape ( double drive_decibels, double tone_hertz, double level_decibels, double mix, int32_t sample_rate ) {

	drive = stock::exp ( drive_decibels * LEVELS_NEPERS_IN_DECIBEL );
	level = static_cast < float > ( stock::exp ( level_decibels * LEVELS_NEPERS_IN_DECIBEL ) );
	wet = static_cast < float > ( stock::saturate ( mix ) );
	tone.design ( biquad_shape::LOW_PASS, tone_hertz, DISTORTION_TONE_Q, 0.0, sample_rate );

}

void sound::distortion::reset ( ) {

	for ( double& each : last )
		each = 0.0;

	tone.reset ( );
	fresh = true;

}

void sound::distortion::process ( float* const* planes, int32_t channels, int32_t frames ) {

	float driven [ BIQUAD_CHANNELS_MOST ] [ DISTORTION_CHUNK ];
	float* parts [ BIQUAD_CHANNELS_MOST ] = { };

	if ( fresh ) {

		drive_before = drive;
		level_before = level;
		wet_before = wet;
		fresh = false;

	}

	for ( int32_t c = 0; c < channels; c++ )
		parts [ c ] = driven [ c ];

	float step = 1.0f / static_cast < float > ( frames );

	for ( int32_t at = 0; at < frames; at += DISTORTION_CHUNK ) {

		int32_t count = stock::min ( DISTORTION_CHUNK, frames - at );

		for ( int32_t c = 0; c < channels; c++ ) {

			double before = last [ c ];
			double root = stock::sqrt ( 1.0 + before * before );

			for ( int32_t i = 0; i < count; i++ ) {

				double along = static_cast < double > ( static_cast < float > ( at + i + 1 ) * step );
				double in = static_cast < double > ( planes [ c ] [ at + i ] ) * stock::lerp ( drive_before, drive, along );
				double next = stock::sqrt ( 1.0 + in * in );

				driven [ c ] [ i ] = static_cast < float > ( ( in + before ) / ( next + root ) );
				before = in;
				root = next;

			}

			last [ c ] = before;

		}

		tone.process ( parts, channels, count );

		for ( int32_t i = 0; i < count; i++ ) {

			float along = static_cast < float > ( at + i + 1 ) * step;
			float share = stock::lerp ( wet_before, wet, along );
			float loud = stock::lerp ( level_before, level, along ) * share;

			for ( int32_t c = 0; c < channels; c++ )
				planes [ c ] [ at + i ] = planes [ c ] [ at + i ] * ( 1.0f - share ) + driven [ c ] [ i ] * loud;

		}

	}

	drive_before = drive;
	level_before = level;
	wet_before = wet;

}