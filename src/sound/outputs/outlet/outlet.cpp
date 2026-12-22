#include "sound/outputs/outlet/outlet.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool sound::outlet::make ( mixer& mixing, int32_t channel_count, int32_t rate ) {

	int32_t in = mixing.settings.channels;

	from = &mixing;
	channels = channel_count;
	sample_rate = rate;

	if ( !mixing.started ( ) || channels < 1 || channels > OUTLET_CHANNELS_MOST || rate < 8000 || rate > 768000 ) {

		from = nullptr;

		return false;

	}

	plain = channels == in && rate == mixing.settings.sample_rate;

	if ( plain )
		return true;

	int32_t kept = stock::min ( channels, SPEAKERS_MOST );

	folds = in > kept;
	step = resampler_step ( mixing.settings.sample_rate, rate, 1.0 );
	cursor = static_cast < uint64_t > ( RESAMPLER_BEFORE ) << 32;
	held = RESAMPLER_BEFORE;
	matrix.resize ( in * kept );
	speakers_fold ( in, kept, matrix.data ( ) );
	mixed.resize ( in * OUTLET_ROOM );
	bent.resize ( in * OUTLET_FRAMES );
	folded.resize ( kept * OUTLET_FRAMES );
	stock::bytes_zero ( mixed.data ( ), static_cast < int64_t > ( mixed.count ( ) ) * static_cast < int64_t > ( sizeof ( float ) ) );

	if ( folds && !guard.make ( kept, rate / 200, rate, mixing.settings.limiter_ceiling, mixing.settings.limiter_release ) )
		from = nullptr;

	return from != nullptr;

}

void sound::outlet::fill ( float* frames, int32_t count ) {

	if ( !from ) {

		stock::bytes_zero ( frames, static_cast < int64_t > ( count ) * channels * static_cast < int64_t > ( sizeof ( float ) ) );

		return;

	}

	if ( plain ) {

		from->mix ( frames, count );

		return;

	}

	int32_t in = from->settings.channels;
	int32_t kept = stock::min ( channels, SPEAKERS_MOST );
	float* planes [ MIXER_CHANNELS_MOST ];
	float* outs [ SPEAKERS_MOST ];

	for ( int32_t c = 0; c < in; c++ )
		planes [ c ] = bent.data ( ) + c * OUTLET_FRAMES;

	for ( int32_t c = 0; c < kept; c++ )
		outs [ c ] = folded.data ( ) + c * OUTLET_FRAMES;

	while ( count > 0 ) {

		int32_t now = stock::min ( count, OUTLET_FRAMES );

		bend ( planes, now );
		stock::bytes_zero ( folded.data ( ), static_cast < int64_t > ( folded.count ( ) ) * static_cast < int64_t > ( sizeof ( float ) ) );

		for ( int32_t g = 0; g < in * kept; g++ ) {

			float gain = matrix [ g ];

			if ( gain == 0.0f )
				continue;

			for ( int32_t i = 0; i < now; i++ )
				outs [ g % kept ] [ i ] += planes [ g / kept ] [ i ] * gain;

		}

		if ( folds )
			guard.process ( outs, now );

		for ( int32_t i = 0; i < now; i++ )
			for ( int32_t c = 0; c < channels; c++ )
				frames [ i * channels + c ] = c < kept ? outs [ c ] [ i ] : 0.0f;

		frames += static_cast < int64_t > ( now ) * channels;
		count -= now;

	}

}

void sound::outlet::bend ( float* const* into, int32_t frames ) {

	int32_t in = from->settings.channels;
	float* planes [ MIXER_CHANNELS_MOST ];

	if ( step == RESAMPLER_UNIT ) {

		from->mix_planes ( into, frames );

		return;

	}

	for ( int32_t done = 0; done < frames; ) {

		int32_t room = static_cast < int32_t > ( stock::min ( static_cast < uint64_t > ( frames - done ), ( static_cast < uint64_t > ( OUTLET_ROOM - RESAMPLER_TAPS * 2 ) << 32 ) / step ) );
		int32_t need = static_cast < int32_t > ( ( cursor + step * static_cast < uint64_t > ( room - 1 ) ) >> 32 ) + RESAMPLER_AFTER + 1;

		if ( need > held ) {

			for ( int32_t c = 0; c < in; c++ )
				planes [ c ] = mixed.data ( ) + c * OUTLET_ROOM + held;

			from->mix_planes ( planes, need - held );
			held = need;

		}

		for ( int32_t c = 0; c < in; c++ )
			planes [ c ] = into [ c ] + done;

		const float* reads [ MIXER_CHANNELS_MOST ];

		for ( int32_t c = 0; c < in; c++ )
			reads [ c ] = mixed.data ( ) + c * OUTLET_ROOM;

		resample ( resample_quality::SINC, reads, planes, in, room, cursor, step );
		cursor += step * static_cast < uint64_t > ( room );
		done += room;

		int32_t passed = static_cast < int32_t > ( cursor >> 32 ) - RESAMPLER_BEFORE;

		for ( int32_t c = 0; c < in; c++ )
			stock::bytes_move ( mixed.data ( ) + c * OUTLET_ROOM, mixed.data ( ) + c * OUTLET_ROOM + passed, static_cast < int64_t > ( held - passed ) * static_cast < int64_t > ( sizeof ( float ) ) );

		held -= passed;
		cursor -= static_cast < uint64_t > ( passed ) << 32;

	}

}