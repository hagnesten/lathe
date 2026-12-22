#include "sound/speech/microphone/microphone.h"

sound::microphone::~microphone ( ) {

	microphone_close ( *this );

}

bool sound::microphone_open ( microphone& of ) {

	microphone_close ( of );
	resampler_prepare ( );
	of.stream = os::sound_open_input ( nullptr, 0, microphone_take, &of );

	if ( !of.stream )
		return false;

	of.sample_rate = os::sound_facts ( of.stream ).sample_rate;

	if ( of.sample_rate > 0 && of.sample_rate <= MICROPHONE_RATE_MOST && os::sound_start ( of.stream ) )
		return true;

	microphone_close ( of );

	return false;

}

void sound::microphone_close ( microphone& of ) {

	if ( of.stream ) {

		os::sound_stop ( of.stream );
		os::sound_close ( of.stream );

	}

	of.stream = nullptr;
	of.written.store ( 0 );
	of.taken = 0;
	of.part = 0;

}

void sound::microphone_take ( void* given, const float* frames, int32_t frame_count, int32_t channels ) {

	microphone& of = *static_cast < microphone* > ( given );
	int64_t at = of.written.load ( );

	for ( int32_t i = 0; i < frame_count; i++ ) {

		float sum = 0.0f;

		for ( int32_t c = 0; c < channels; c++ )
			sum += frames [ i * channels + c ];

		of.ring [ ( at + i ) % MICROPHONE_ROOM ] = sum / static_cast < float > ( channels );

	}

	of.written.store ( at + frame_count );

}

void sound::microphone_skip ( microphone& of ) {

	of.taken = of.written.load ( );
	of.part = 0;

}

bool sound::microphone_frame ( microphone& of, float* out ) {

	uint64_t step = resampler_step ( of.sample_rate, SPEECH_RATE, 1.0 );
	int64_t have = of.written.load ( );
	int32_t needed = static_cast < int32_t > ( ( of.part + step * SPEECH_HOP ) >> 32 ) + RESAMPLER_AFTER;

	if ( have - of.taken > MICROPHONE_LATE )
		of.taken = have - needed;

	if ( have - of.taken < needed )
		return false;

	for ( int32_t i = 0; i < needed + RESAMPLER_BEFORE; i++ ) {

		int64_t at = of.taken + i - RESAMPLER_BEFORE;

		of.around [ i ] = at >= 0 ? of.ring [ at % MICROPHONE_ROOM ] : 0.0f;

	}

	const float* from = of.around + RESAMPLER_BEFORE;

	resample_sinc ( &from, &out, 1, SPEECH_HOP, of.part, step );
	of.part += step * SPEECH_HOP;
	of.taken += static_cast < int64_t > ( of.part >> 32 );
	of.part &= 0xFFFFFFFFull;

	return true;

}