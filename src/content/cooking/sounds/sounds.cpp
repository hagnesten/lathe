#include "content/cooking/sounds/sounds.h"
#include "sound/formats/packing/packing.h"
#include "sound/formats/pressed/pressed.h"
#include "sound/formats/reading/reading.h"
#include "sound/formats/vorbis/encoding/encoding.h"
#include "sound/mixing/levels/levels.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"

bool content::sounds_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out, stock::text& why ) {

	sound::clip made;
	stock::text keep ( "exact" );
	stock::text quality ( "middle" );

	if ( !sound::reading_clip ( bytes, size, made, why ) )
		return false;

	why = stock::text ( made.frames == 0 ? "the sound is empty" : "the sound is too long for its settings" );

	if ( made.frames == 0 || static_cast < int64_t > ( made.frames ) * made.channels > SOUNDS_SAMPLES_MOST )
		return false;

	why = stock::text ( "the sound cannot be made with these settings" );

	if ( !sounds_cut ( made, cut ) )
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

		if ( name == "keep" )
			keep = one.value;

		if ( name == "quality" )
			quality = one.value;

	}

	sounds_turn ( made, cut.gain );

	if ( !sounds_keep ( made, keep, quality, out ) )
		return false;

	why = stock::text ( );

	return true;

}

bool content::sounds_keep ( const sound::clip& made, const stock::text& keep, const stock::text& quality, stock::list < uint8_t >& out ) {

	if ( keep == "vorbis" )
		return sound::encoding_ogg ( made, quality == "low" ? 2 : quality == "high" ? 7 : quality == "highest" ? 9 : 5, out );

	if ( keep == "packed" )
		return sound::packing_wav ( made, out );

	sound::pressed_write ( made, out );

	return true;

}

bool content::sounds_cut ( sound::clip& changed, const sound_cut& cut ) {

	double rate = changed.sample_rate;
	int32_t first = stock::round_to_int32 ( stock::min ( cut.start * rate, static_cast < double > ( changed.frames - 1 ) ) );
	int32_t last = cut.end > 0.0 ? stock::round_to_int32 ( stock::min ( cut.end * rate, static_cast < double > ( changed.frames ) ) ) : changed.frames;
	int32_t rise = stock::round_to_int32 ( stock::min ( cut.fade_in * rate, static_cast < double > ( changed.frames ) ) );
	int32_t fall = stock::round_to_int32 ( stock::min ( cut.fade_out * rate, static_cast < double > ( changed.frames ) ) );
	int32_t loop_start = changed.loop_start;
	int32_t loop_end = changed.loop_end;
	sound::clip kept;

	if ( cut.loop_end > cut.loop_start ) {

		loop_start = stock::round_to_int32 ( stock::min ( cut.loop_start * rate, static_cast < double > ( changed.frames ) ) );
		loop_end = stock::round_to_int32 ( stock::min ( cut.loop_end * rate, static_cast < double > ( changed.frames ) ) );

	}

	last = stock::max ( last, first + 1 );

	int32_t frames = last - first;

	if ( !kept.make ( changed.channels, changed.sample_rate, frames ) )
		return false;

	for ( int32_t c = 0; c < changed.channels; c++ ) {

		float* samples = kept.plane ( c );

		stock::bytes_copy ( samples, changed.plane ( c ) + first, static_cast < int64_t > ( frames ) * 4 );

		for ( int32_t i = 0; i < stock::min ( rise, frames ); i++ )
			samples [ i ] *= static_cast < float > ( i ) / static_cast < float > ( rise );

		for ( int32_t i = 1; i <= stock::min ( fall, frames ); i++ )
			samples [ frames - i ] *= static_cast < float > ( i ) / static_cast < float > ( fall );

	}

	loop_start = stock::clamp ( loop_start - first, 0, frames );
	loop_end = stock::clamp ( loop_end - first, 0, frames );

	if ( loop_end > loop_start )
		kept.set_loop ( loop_start, loop_end );

	changed = stock::move ( kept );

	return true;

}

void content::sounds_turn ( sound::clip& changed, double decibels ) {

	int64_t count = static_cast < int64_t > ( changed.frames ) * changed.channels;
	float gain = sound::decibels_to_gain ( static_cast < float > ( decibels ) );

	for ( int64_t i = 0; decibels != 0.0 && i < count; i++ )
		changed.samples [ i ] *= gain;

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