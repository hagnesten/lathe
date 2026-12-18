#include "sound/effects/limiter/limiter.h"
#include "sound/mixing/levels/levels.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

sound::limiter::~limiter ( ) {

	clear ( );

}

bool sound::limiter::make ( int32_t channel_count, int32_t lookahead_frames, int32_t sample_rate, float ceiling_gain, float release_seconds ) {

	clear ( );

	if ( channel_count < 1 || channel_count > LIMITER_CHANNELS_MOST || lookahead_frames < 0 || lookahead_frames > LIMITER_LOOKAHEAD_MOST || sample_rate < 1 || !( ceiling_gain > 0.0f ) )
		return false;

	channels = channel_count;
	lookahead = lookahead_frames;
	ceiling = ceiling_gain;
	release = release_seconds > 0.0f ? static_cast < float > ( 1.0 - stock::exp ( -1.0 / ( static_cast < double > ( release_seconds ) * sample_rate ) ) ) : 1.0f;

	if ( lookahead > 0 ) {

		delay = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( channels ) * lookahead * sizeof ( float ), stock::memory_tag::SOUND ) );
		window_values = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( lookahead + 1 ) * sizeof ( float ), stock::memory_tag::SOUND ) );
		window_times = static_cast < int64_t* > ( stock::allocate ( static_cast < int64_t > ( lookahead + 1 ) * sizeof ( int64_t ), stock::memory_tag::SOUND ) );
		box = static_cast < float* > ( stock::allocate ( static_cast < int64_t > ( lookahead ) * sizeof ( float ), stock::memory_tag::SOUND ) );

	}

	reset ( );

	return true;

}

void sound::limiter::clear ( ) {

	stock::release ( delay );
	stock::release ( window_values );
	stock::release ( window_times );
	stock::release ( box );
	delay = nullptr;
	window_values = nullptr;
	window_times = nullptr;
	box = nullptr;
	channels = 0;
	lookahead = 0;

}

void sound::limiter::reset ( ) {

	for ( int32_t i = 0; i < channels * lookahead; i++ )
		delay [ i ] = 0.0f;

	for ( int32_t i = 0; i < lookahead; i++ )
		box [ i ] = 1.0f;

	window_first = 0;
	window_count = 0;
	delay_at = 0;
	box_at = 0;
	box_sum = static_cast < double > ( lookahead );
	held = 1.0f;
	lowest = 1.0f;
	time = 0;

}

float sound::limiter::wanted_gain ( float peak ) const {

	return peak > ceiling ? ceiling / peak : 1.0f;

}

float sound::limiter::follow ( float peak ) {

	float target = wanted_gain ( peak );

	if ( lookahead > 0 ) {

		int32_t room = lookahead + 1;

		while ( window_count > 0 && window_values [ ( window_first + window_count - 1 ) % room ] >= target )
			window_count--;

		window_values [ ( window_first + window_count ) % room ] = target;
		window_times [ ( window_first + window_count ) % room ] = time;
		window_count++;

		while ( window_times [ window_first ] < time - lookahead ) {

			window_first = ( window_first + 1 ) % room;
			window_count--;

		}

		target = window_values [ window_first ];

	}

	float rose = held + ( 1.0f - held ) * release;

	held = rose < target ? rose : target;
	time++;

	if ( lookahead == 0 )
		return held;

	box_sum += static_cast < double > ( held ) - static_cast < double > ( box [ box_at ] );
	box [ box_at ] = held;
	box_at = box_at + 1 == lookahead ? 0 : box_at + 1;

	return static_cast < float > ( box_sum / lookahead );

}

void sound::limiter::process ( float* const* planes, int32_t frames ) {

	for ( int32_t i = 0; i < frames; i++ ) {

		float peak = 0.0f;

		for ( int32_t c = 0; c < channels; c++ ) {

			float value = planes [ c ] [ i ];

			if ( !stock::is_finite ( value ) ) {

				value = 0.0f;
				planes [ c ] [ i ] = 0.0f;

			}

			peak = stock::max ( peak, stock::abs ( value ) );

		}

		float gain = follow ( peak );

		lowest = stock::min ( lowest, gain );

		for ( int32_t c = 0; c < channels; c++ ) {

			float value = planes [ c ] [ i ];

			if ( lookahead > 0 ) {

				float* line = delay + static_cast < int64_t > ( c ) * lookahead;
				float late = line [ delay_at ];

				line [ delay_at ] = value;
				value = late;

			}

			planes [ c ] [ i ] = stock::clamp ( value * gain, -ceiling, ceiling );

		}

		if ( lookahead > 0 )
			delay_at = delay_at + 1 == lookahead ? 0 : delay_at + 1;

	}

}

int32_t sound::limiter::latency ( ) const {

	return lookahead;

}