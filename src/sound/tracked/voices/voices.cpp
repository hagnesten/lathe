#include "sound/tracked/voices/voices.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

const sound::tracked_loop* sound::tracked_voice_loop ( const tracked_voice& voice ) {

	if ( voice.held && voice.sample->held.on )
		return &voice.sample->held;

	return voice.sample->loop.on ? &voice.sample->loop : nullptr;

}

int32_t sound::tracked_voice_spot ( const tracked_voice& voice, int64_t place ) {

	const tracked_loop* loop = tracked_voice_loop ( voice );

	if ( place < 0 )
		return -1;

	if ( !loop || place < loop->end )
		return place < voice.sample->data.count ( ) ? static_cast < int32_t > ( place ) : -1;

	int32_t length = loop->end - loop->start;
	int32_t in = static_cast < int32_t > ( ( place - loop->start ) % ( loop->both ? length * 2 : length ) );

	return loop->start + ( in < length ? in : length * 2 - 1 - in );

}

void sound::tracked_voice_lift ( tracked_voice& voice ) {

	if ( !voice.held )
		return;

	int64_t whole = static_cast < int64_t > ( voice.at );
	int32_t spot = tracked_voice_spot ( voice, whole );

	if ( voice.sample->held.on && spot >= 0 )
		voice.at = spot + ( voice.at - static_cast < double > ( whole ) );

	voice.held = false;

}

void sound::tracked_voice_filter ( tracked_voice& voice, double cutoff, int32_t rate ) {

	if ( cutoff >= TRACKED_CUTOFF_OPEN && voice.resonance == 0 && !voice.filtered )
		return;

	double hertz = stock::min ( 110.0 * stock::exp2 ( cutoff / 24.0 + 0.25 ), rate * 0.45 );
	double turn = 2.0 * stock::pi * hertz / rate;
	double damped = stock::pow ( 10.0, -voice.resonance * 24.0 / 128.0 / 20.0 );
	double first = ( 2.0 * damped - stock::min ( ( 1.0 - 2.0 * damped ) * turn, 2.0 ) ) / turn;
	double second = 1.0 / ( turn * turn );
	double whole = 1.0 + first + second;

	voice.pass [ 0 ] = static_cast < float > ( 1.0 / whole );
	voice.pass [ 1 ] = static_cast < float > ( ( first + second * 2.0 ) / whole );
	voice.pass [ 2 ] = static_cast < float > ( -second / whole );
	voice.filtered = true;

}

float sound::tracked_envelope_at ( const tracked_envelope& envelope, int32_t tick ) {

	const stock::list < tracked_point >& points = envelope.points;

	for ( int32_t i = 1; i < points.count ( ); i++ ) {

		const tracked_point& from = points [ i - 1 ];
		const tracked_point& to = points [ i ];

		if ( tick < to.tick )
			return from.value + ( to.value - from.value ) * static_cast < float > ( tick - from.tick ) / static_cast < float > ( to.tick - from.tick );

	}

	return points [ points.count ( ) - 1 ].value;

}

void sound::tracked_envelope_step ( const tracked_envelope& envelope, tracked_ramp& ramp, bool held, bool early ) {

	int32_t count = envelope.points.count ( );
	bool holds = envelope.held && held;
	int32_t first = holds ? envelope.held_first : envelope.loop_first;
	int32_t last = holds ? envelope.held_last : envelope.loop_last;

	if ( !envelope.on )
		return;

	ramp.tick++;

	if ( ( holds || envelope.loop ) && first <= last && last < count && ramp.tick > envelope.points [ last ].tick - ( early && !holds ? 1 : 0 ) )
		ramp.tick = envelope.points [ first ].tick;

	ramp.ended = ramp.tick >= envelope.points [ count - 1 ].tick;

}

void sound::tracked_voice_run ( tracked_voice& voice, float* left, float* right, int32_t frames ) {

	int64_t base = static_cast < int64_t > ( voice.at );
	uint64_t position = static_cast < uint64_t > ( ( voice.at - static_cast < double > ( base ) ) * static_cast < double > ( RESAMPLER_UNIT ) );
	uint64_t pace = static_cast < uint64_t > ( voice.step * static_cast < double > ( RESAMPLER_UNIT ) );
	int32_t count = static_cast < int32_t > ( ( position + pace * static_cast < uint64_t > ( frames ) ) >> 32 ) + RESAMPLER_TAPS;
	float window [ TRACKED_WINDOW ];
	float samples [ TRACKED_BLOCK ];
	const float* input = window + RESAMPLER_BEFORE;
	float* plane = samples;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t spot = tracked_voice_spot ( voice, base - RESAMPLER_BEFORE + i );

		window [ i ] = spot < 0 ? 0.0f : voice.sample->data [ spot ];

	}

	resample_sinc ( &input, &plane, 1, frames, position, pace );

	if ( voice.fresh ) {

		voice.gains [ 0 ] = voice.goals [ 0 ];
		voice.gains [ 1 ] = voice.goals [ 1 ];
		voice.fresh = false;

	}

	for ( int32_t i = 0; i < frames; i++ ) {

		float value = samples [ i ];

		if ( voice.filtered ) {

			value = value * voice.pass [ 0 ] + voice.past [ 0 ] * voice.pass [ 1 ] + voice.past [ 1 ] * voice.pass [ 2 ];
			voice.past [ 1 ] = voice.past [ 0 ];
			voice.past [ 0 ] = value;

		}

		for ( int32_t c = 0; c < 2; c++ )
			voice.gains [ c ] += stock::clamp ( voice.goals [ c ] - voice.gains [ c ], -1.0f / TRACKED_FALL, 1.0f / TRACKED_FALL );

		left [ i ] += value * voice.gains [ 0 ];
		right [ i ] += value * voice.gains [ 1 ];

	}

	tracked_voice_go ( voice, frames );

}

void sound::tracked_voice_skip ( tracked_voice& voice, int32_t frames ) {

	voice.gains [ 0 ] = voice.goals [ 0 ];
	voice.gains [ 1 ] = voice.goals [ 1 ];
	voice.fresh = false;
	tracked_voice_go ( voice, frames );

}

void sound::tracked_voice_go ( tracked_voice& voice, int32_t frames ) {

	const tracked_loop* loop = tracked_voice_loop ( voice );

	voice.at += voice.step * frames;

	if ( loop ) {

		int32_t length = ( loop->end - loop->start ) * ( loop->both ? 2 : 1 );

		if ( voice.at >= static_cast < double > ( loop->end ) + length * 2.0 )
			voice.at -= stock::floor ( ( voice.at - loop->end - length ) / length ) * length;

	}

	bool past = !loop && voice.at >= voice.sample->data.count ( ) + RESAMPLER_BEFORE;
	bool silent = voice.falls && voice.gains [ 0 ] == 0.0f && voice.gains [ 1 ] == 0.0f;

	if ( past || silent )
		voice.sample = nullptr;

}