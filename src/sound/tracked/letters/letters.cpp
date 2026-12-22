#include "sound/tracked/letters/letters.h"
#include "stock/math/scalar/scalar.h"

sound::tracked_effect sound::letters_effect ( int32_t letter, int32_t value, tracked_kind kind ) {

	const tracked_act acts [ 26 ] = {
		tracked_act::SPEED, tracked_act::JUMP, tracked_act::BREAK, tracked_act::FADE, tracked_act::SLIDE_DOWN, tracked_act::SLIDE_UP, tracked_act::GLIDE,
		tracked_act::VIBRATO, tracked_act::TREMOR, tracked_act::ARPEGGIO, tracked_act::VIBRATO_FADE, tracked_act::GLIDE_FADE, tracked_act::CHANNEL_VOLUME,
		tracked_act::CHANNEL_FADE, tracked_act::OFFSET, tracked_act::PLACE_SLIDE, tracked_act::REPEAT, tracked_act::TREMOLO, tracked_act::NONE, tracked_act::TEMPO,
		tracked_act::FINE_VIBRATO, tracked_act::SONG_VOLUME, tracked_act::SONG_FADE, tracked_act::PLACE, tracked_act::PLACE_SHAKE, tracked_act::NONE
	};
	bool plain = kind == tracked_kind::S3M;
	tracked_effect out;

	if ( letter < 1 || letter > 26 )
		return out;

	if ( letter == 19 )
		return letters_special ( value );

	if ( letter == 26 ) {

		out.act = value < 128 ? tracked_act::CUTOFF : value < 144 ? tracked_act::RESONANCE : tracked_act::NONE;
		out.value = static_cast < uint8_t > ( value < 128 ? value : ( value - 128 ) * 8 );

		return out;

	}

	out.act = acts [ letter - 1 ];

	if ( out.act == tracked_act::BREAK && plain )
		value = tracked_tens ( value );

	if ( out.act == tracked_act::SONG_VOLUME && plain )
		value = stock::min ( value, 64 ) * 2;

	if ( out.act == tracked_act::PLACE && plain )
		value = stock::min ( value * 2, 255 );

	out.value = static_cast < uint8_t > ( value );

	return out;

}

sound::tracked_effect sound::letters_special ( int32_t value ) {

	const tracked_act acts [ 16 ] = {
		tracked_act::NONE, tracked_act::STEPPED, tracked_act::TUNE, tracked_act::VIBRATO_SHAPE, tracked_act::TREMOLO_SHAPE, tracked_act::PLACE_SHAPE, tracked_act::HOLD_TICKS, tracked_act::PAST,
		tracked_act::PLACE, tracked_act::NONE, tracked_act::OFFSET_HIGH, tracked_act::ROUND, tracked_act::CUT, tracked_act::LATE, tracked_act::HOLD_ROWS, tracked_act::NONE
	};
	tracked_effect out;

	out.act = acts [ value >> 4 & 15 ];
	out.value = static_cast < uint8_t > ( ( value & 15 ) * ( out.act == tracked_act::PLACE ? 17 : 1 ) );

	return out;

}