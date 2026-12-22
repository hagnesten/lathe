#include "sound/effects/delay/delay.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

sound::delay::~delay ( ) {

	clear ( );

}

bool sound::delay::make ( int32_t channel_count, int32_t rate ) {

	clear ( );

	if ( channel_count < 1 || channel_count > DELAY_CHANNELS_MOST || rate < 8000 )
		return false;

	channels = channel_count;
	sample_rate = rate;
	room = static_cast < int32_t > ( DELAY_SECONDS_MOST * static_cast < double > ( rate ) ) + 4;
	memory = static_cast < float* > ( stock::allocate_zeroed ( static_cast < int64_t > ( room ) * channels * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );

	if ( !memory )
		return false;

	for ( int32_t c = 0; c < channels; c++ )
		lines [ c ] = memory + static_cast < int64_t > ( c ) * room;

	fresh = true;
	shape ( 0.25, 0.35, 0.3 );

	return true;

}

void sound::delay::clear ( ) {

	stock::release ( memory );
	memory = nullptr;
	room = 0;
	at = 0;
	channels = 0;

	for ( int32_t c = 0; c < DELAY_CHANNELS_MOST; c++ )
		lines [ c ] = nullptr;

}

void sound::delay::reset ( ) {

	if ( memory )
		stock::bytes_zero ( memory, static_cast < int64_t > ( room ) * channels * static_cast < int64_t > ( sizeof ( float ) ) );

	at = 0;
	fresh = true;

}

void sound::delay::shape ( double seconds, double feedback_share, double mix ) {

	if ( !memory )
		return;

	wanted = stock::clamp ( seconds * static_cast < double > ( sample_rate ), 1.0, static_cast < double > ( room - 2 ) );
	feedback = static_cast < float > ( stock::clamp ( feedback_share, 0.0, DELAY_FEEDBACK_MOST ) );
	wet = static_cast < float > ( stock::clamp ( mix, 0.0, 1.0 ) );

}

float sound::delay::tap ( int32_t channel, double behind ) const {

	double read = static_cast < double > ( at ) - behind;

	if ( read < 0.0 )
		read += static_cast < double > ( room );

	const float* line = lines [ channel ];
	int32_t whole = static_cast < int32_t > ( read );
	int32_t next = whole + 1 < room ? whole + 1 : 0;
	float part = static_cast < float > ( read - static_cast < double > ( whole ) );

	return line [ whole ] + part * ( line [ next ] - line [ whole ] );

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

		for ( int32_t c = 0; c < channels; c++ ) {

			float in = planes [ c ] [ i ];
			float out = tap ( c, wanted );

			if ( length != wanted ) {

				float was = tap ( c, length );

				out = was + ( out - was ) * along;

			}

			lines [ c ] [ at ] = in + feedback * out;
			planes [ c ] [ i ] = in * dry + out * wet_now;

		}

		at = at + 1 < room ? at + 1 : 0;

	}

	length = wanted;
	wet_before = wet;

}