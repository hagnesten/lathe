#include "sound/formats/pressed/pressed.h"
#include "stock/codecs/pressing/pressing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"

bool sound::pressed_is ( const uint8_t* bytes, int64_t size ) {

	return bytes && size >= 8 && stock::read_le64 ( bytes ) == PRESSED_SOUND_MARK;

}

void sound::pressed_write ( const clip& from, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > loose;

	loose.resize ( from.frames * from.channels * 2 );

	for ( int32_t c = 0; c < from.channels; c++ ) {

		const float* samples = from.plane ( c );
		uint8_t* low = loose.data ( ) + from.frames * c * 2;
		int32_t before = 0;

		for ( int32_t i = 0; i < from.frames; i++ ) {

			int32_t value = stock::clamp ( static_cast < int32_t > ( stock::round ( stock::clamp ( samples [ i ], -1.0f, 1.0f ) * 32768.0f ) ), -32768, 32767 );
			uint32_t moved = static_cast < uint32_t > ( value - before );

			low [ i ] = static_cast < uint8_t > ( moved );
			low [ from.frames + i ] = static_cast < uint8_t > ( moved >> 8 );
			before = value;

		}

	}

	out.clear ( );
	out.resize ( PRESSED_SOUND_HEAD );
	stock::write_le64 ( out.data ( ), PRESSED_SOUND_MARK );
	stock::write_le32 ( out.data ( ) + 8, static_cast < uint32_t > ( from.channels ) );
	stock::write_le32 ( out.data ( ) + 12, static_cast < uint32_t > ( from.sample_rate ) );
	stock::write_le32 ( out.data ( ) + 16, static_cast < uint32_t > ( from.frames ) );
	stock::write_le32 ( out.data ( ) + 20, static_cast < uint32_t > ( from.loop_start ) );
	stock::write_le32 ( out.data ( ) + 24, static_cast < uint32_t > ( from.loop_end ) );
	stock::press_all ( loose.data ( ), loose.count ( ), out );

}

bool sound::pressed_read ( const uint8_t* bytes, int64_t size, clip& into, stock::text& why ) {

	stock::list < uint8_t > loose;

	into.clear ( );
	why = stock::text ( "the cooked sound is damaged" );

	if ( !pressed_is ( bytes, size ) || size < PRESSED_SOUND_HEAD )
		return false;

	uint32_t channels = stock::read_le32 ( bytes + 8 );
	uint32_t rate = stock::read_le32 ( bytes + 12 );
	uint32_t frames = stock::read_le32 ( bytes + 16 );
	uint32_t loop_start = stock::read_le32 ( bytes + 20 );
	uint32_t loop_end = stock::read_le32 ( bytes + 24 );

	if ( channels == 0 || channels > CLIP_CHANNELS_MOST || rate == 0 || rate > PRESSED_SOUND_RATE_MOST || frames == 0 || frames > 0x7fffffffu / ( channels * 2 ) || loop_end > frames || loop_start > loop_end )
		return false;

	if ( !stock::unpress_all ( bytes + PRESSED_SOUND_HEAD, size - PRESSED_SOUND_HEAD, static_cast < int64_t > ( frames ) * channels * 2, loose ) || !into.make ( static_cast < int32_t > ( channels ), static_cast < int32_t > ( rate ), static_cast < int32_t > ( frames ) ) )
		return false;

	for ( uint32_t c = 0; c < channels; c++ ) {

		float* samples = into.plane ( static_cast < int32_t > ( c ) );
		const uint8_t* low = loose.data ( ) + frames * c * 2;
		uint32_t value = 0;

		for ( uint32_t i = 0; i < frames; i++ ) {

			value += low [ i ] | ( static_cast < uint32_t > ( low [ frames + i ] ) << 8 );
			samples [ i ] = static_cast < float > ( static_cast < int16_t > ( value ) ) / 32768.0f;

		}

	}

	if ( loop_end > loop_start )
		into.set_loop ( static_cast < int32_t > ( loop_start ), static_cast < int32_t > ( loop_end ) );

	why = stock::text ( );

	return true;

}