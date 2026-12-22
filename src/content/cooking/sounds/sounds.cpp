#include "content/cooking/sounds/sounds.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/formats/reading/reading.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"

bool content::sounds_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out ) {

	sound::clip made;
	stock::text why;

	if ( !sound::reading_clip ( bytes, size, made, why ) || made.frames == 0 || static_cast < int64_t > ( made.frames ) * made.channels > SOUNDS_SAMPLES_MOST )
		return false;

	for ( const settled_setting& one : settled ) {

		stock::text name ( one.rule->name );
		int32_t rate = 0;

		if ( name == "channels" && one.value == "one" && !sounds_join ( made ) )
			return false;

		if ( name == "rate" && stock::scan_number ( one.value.get ( ), one.value.size ( ), rate ).fine && !sounds_slow ( made, rate ) )
			return false;

		if ( name == "level" && one.value == "yes" )
			sounds_raise ( made );

		if ( name == "loop" && one.value == "none" )
			made.clear_loop ( );

		if ( name == "loop" && one.value == "whole" )
			made.set_loop ( 0, made.frames );

	}

	sound::pressed_write ( made, out );

	return true;

}

bool content::sounds_join ( sound::clip& changed ) {

	sound::clip joined;

	if ( changed.channels == 1 )
		return true;

	if ( !joined.make ( 1, changed.sample_rate, changed.frames ) )
		return false;

	for ( int32_t c = 0; c < changed.channels; c++ )
		for ( int32_t i = 0; i < changed.frames; i++ )
			joined.samples [ i ] += changed.plane ( c ) [ i ] / static_cast < float > ( changed.channels );

	joined.set_loop ( changed.loop_start, changed.loop_end );
	changed = stock::move ( joined );

	return true;

}

bool content::sounds_slow ( sound::clip& changed, int32_t rate ) {

	if ( changed.sample_rate <= rate )
		return true;

	int64_t from = changed.sample_rate;
	int32_t frames = static_cast < int32_t > ( ( static_cast < int64_t > ( changed.frames ) * rate + from - 1 ) / from );
	uint64_t step = sound::resampler_step ( changed.sample_rate, rate, 1.0 );
	stock::list < float > room;
	sound::clip slower;

	if ( !slower.make ( changed.channels, rate, frames ) )
		return false;

	sound::resampler_prepare ( );
	room.resize ( RESAMPLER_BEFORE + changed.frames + RESAMPLER_TAPS );

	for ( int32_t c = 0; c < changed.channels; c++ ) {

		const float* input = room.data ( ) + RESAMPLER_BEFORE;
		float* output = slower.plane ( c );

		stock::bytes_copy ( room.data ( ) + RESAMPLER_BEFORE, changed.plane ( c ), static_cast < int64_t > ( changed.frames ) * 4 );
		sound::resample_sinc ( &input, &output, 1, frames, 0, step );

	}

	slower.set_loop ( static_cast < int32_t > ( changed.loop_start * static_cast < int64_t > ( rate ) / from ), static_cast < int32_t > ( changed.loop_end * static_cast < int64_t > ( rate ) / from ) );
	changed = stock::move ( slower );

	return true;

}

void content::sounds_raise ( sound::clip& changed ) {

	int64_t count = static_cast < int64_t > ( changed.frames ) * changed.channels;
	float loudest = 0.0f;

	for ( int64_t i = 0; i < count; i++ )
		loudest = stock::max ( loudest, stock::abs ( changed.samples [ i ] ) );

	if ( loudest == 0.0f )
		return;

	for ( int64_t i = 0; i < count; i++ )
		changed.samples [ i ] *= SOUNDS_FULL_LEVEL / loudest;

}