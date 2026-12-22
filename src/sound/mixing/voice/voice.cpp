#include "sound/mixing/voice/voice.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void sound::ramp::set ( float value ) {

	now = value;
	from = value;
	target = value;
	share = 0.0f;
	total = 0;
	done = 0;

}

void sound::ramp::go ( float wanted, int32_t frames, bool keep_power ) {

	if ( frames <= 0 || wanted == now ) {

		set ( wanted );

		return;

	}

	from = now;
	target = wanted;
	total = frames;
	done = 0;
	share = 1.0f / static_cast < float > ( frames );
	even_power = keep_power;

}

float sound::ramp::value_after ( int32_t frames ) const {

	float along = static_cast < float > ( frames ) * share;

	if ( even_power ) {

		double angle = static_cast < double > ( along ) * stock::half_pi;

		along = static_cast < float > ( target > from ? stock::sin ( angle ) : 1.0 - stock::cos ( angle ) );

	}

	return from + ( target - from ) * along;

}

bool sound::ramp::moving ( ) const {

	return done < total;

}

int32_t sound::ramp::left ( ) const {

	return total - done;

}

float sound::ramp::value_at ( int32_t ahead ) const {

	int32_t reached = done + ahead + 1;

	if ( reached >= total )
		return target;

	return value_after ( reached );

}

void sound::ramp::apply ( float* into, int32_t frames ) {

	if ( !moving ( ) ) {

		if ( now != 1.0f )
			for ( int32_t i = 0; i < frames; i++ )
				into [ i ] *= now;

		return;

	}

	for ( int32_t i = 0; i < frames; i++ )
		into [ i ] *= value_at ( i );

	skip ( frames );

}

void sound::ramp::skip ( int32_t frames ) {

	if ( !moving ( ) )
		return;

	done = done + frames < total ? done + frames : total;

	if ( done >= total )
		set ( target );
	else
		now = value_after ( done );

}

int64_t sound::voice::whole ( ) const {

	return passed + static_cast < int64_t > ( cursor >> 32 );

}

int64_t sound::voice::ahead ( int32_t frames ) const {

	return passed + static_cast < int64_t > ( ( cursor + static_cast < uint64_t > ( frames ) * step ) >> 32 );

}

int64_t sound::voice::heard ( ) const {

	return whole ( ) - static_cast < int64_t > ( ( static_cast < uint64_t > ( lag ) * step ) >> 32 );

}

int64_t sound::voice::loop_start ( ) const {

	return source->has_loop ( ) ? source->loop_start : 0;

}

int64_t sound::voice::loop_end ( ) const {

	return source->has_loop ( ) ? source->loop_end : source->frames;

}

void sound::voice::gather ( int32_t channel, int64_t first, int32_t count, float* into ) const {

	if ( stream ) {

		stream_gather ( *stream, channel, first, count, into );

		return;

	}

	const float* plane = source->plane ( channel );
	int64_t frames = source->frames;
	int64_t start = loop_start ( );
	int64_t end = loop_end ( );
	bool cycling = looping && end > start;
	int32_t done = 0;

	while ( done < count ) {

		int64_t at = first + done;
		int64_t run = count - done;

		if ( at < 0 ) {

			run = stock::min ( run, -at );
			stock::bytes_zero ( into + done, run * static_cast < int64_t > ( sizeof ( float ) ) );

		} else if ( !cycling ) {

			if ( at >= frames ) {

				stock::bytes_zero ( into + done, run * static_cast < int64_t > ( sizeof ( float ) ) );

			} else {

				run = stock::min ( run, frames - at );
				stock::bytes_copy ( into + done, plane + at, run * static_cast < int64_t > ( sizeof ( float ) ) );

			}

		} else {

			int64_t mapped = at < end ? at : start + ( at - start ) % ( end - start );

			run = stock::min ( run, end - mapped );
			stock::bytes_copy ( into + done, plane + mapped, run * static_cast < int64_t > ( sizeof ( float ) ) );

		}

		done += static_cast < int32_t > ( run );

	}

}

void sound::voice::advance ( int32_t frames ) {

	cursor += static_cast < uint64_t > ( frames ) * step;

	if ( !stream ) {

		wrap ( );

		return;

	}

	stream_release ( *stream, whole ( ) - RESAMPLER_BEFORE );

	if ( whole ( ) - passed >= VOICE_CURSOR_MOST ) {

		passed += VOICE_CURSOR_MOST;
		cursor -= static_cast < uint64_t > ( VOICE_CURSOR_MOST ) << 32;

	}

}

void sound::voice::skip_ramps ( int32_t frames ) {

	volume.skip ( frames );
	fader.skip ( frames );
	presence.skip ( frames );
	tone.skip ( );
	echo.skip ( frames );

	for ( int32_t i = 0; i < VOICE_MATRIX_ROOM; i++ )
		matrix_now [ i ] = matrix_wanted [ i ];

}

bool sound::voice::waits ( int32_t frames ) {

	if ( !stream )
		return false;

	int32_t reached = stream->epoch_done.load ( );

	if ( reached != epoch ) {

		epoch = reached;
		cursor = 0;
		passed = 0;
		lag = 0;

	}

	return stream_holds ( *stream, ahead ( frames ) + RESAMPLER_AFTER );

}

bool sound::voice::ended ( ) const {

	if ( stream )
		return epoch == stream->epoch_done.load ( ) && stream_ended ( *stream, heard ( ) );

	return !looping && heard ( ) >= source->frames;

}

int64_t sound::voice::position ( ) const {

	return stream ? stream_position ( *stream, heard ( ) ) : stock::max ( heard ( ), 0ll );

}

void sound::voice::wrap ( ) {

	if ( !looping || stream )
		return;

	int64_t start = loop_start ( );
	int64_t end = loop_end ( );
	int64_t span = end - start;
	int64_t at = whole ( );

	if ( span <= 0 )
		return;

	int64_t edge = end + RESAMPLER_AFTER;

	if ( at >= edge + span ) {

		int64_t turns = ( at - edge ) / span;

		cursor -= static_cast < uint64_t > ( turns * span ) << 32;

	}

}

float sound::voice::loudness ( ) const {

	float most = 0.0f;

	for ( int32_t i = 0; i < VOICE_MATRIX_ROOM; i++ )
		most = stock::max ( most, stock::abs ( matrix_wanted [ i ] ) );

	return volume.target * fader.target * most * tone.wanted.most ( );

}