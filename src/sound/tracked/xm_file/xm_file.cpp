#include "sound/tracked/xm_file/xm_file.h"
#include "sound/tracked/mod_file/mod_file.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

bool sound::xm_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why ) {

	int64_t at = 60 + from.wide ( 60 );
	int32_t orders = from.little ( 64 );
	int32_t patterns = from.little ( 70 );
	int32_t instruments = from.little ( 72 );

	out.kind = tracked_kind::XM;
	out.name = from.words ( 17, 20 );
	out.channels = from.little ( 68 );
	out.even = ( from.little ( 74 ) & 1 ) != 0;
	out.speed = from.little ( 76 );
	out.tempo = from.little ( 78 );
	out.restart = from.little ( 66 ) < orders ? from.little ( 66 ) : 0;

	if ( from.little ( 58 ) < 0x104 ) {

		why = stock::text ( "it is of a version before 1.04, which is not read" );

		return false;

	}

	if ( out.channels < 1 || out.channels > TRACKED_CHANNELS_MOST || orders > TRACKED_ORDERS_MOST || patterns > 256 || instruments > 255 || at > from.size ) {

		why = stock::text ( "its numbers of channels, patterns and instruments make no sense" );

		return false;

	}

	for ( int32_t i = 0; i < orders; i++ )
		out.orders.push ( from.byte ( 80 + i ) );

	for ( int32_t i = 0; i < patterns && at > 0; i++ )
		at = xm_file_pattern ( from, at, out );

	for ( int32_t i = 0; i < instruments && at > 0; i++ )
		at = xm_file_instrument ( from, at, out );

	if ( at <= 0 )
		why = stock::text ( "the file ends inside its patterns or instruments" );

	return at > 0;

}

int64_t sound::xm_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	int64_t data = at + from.wide ( at );
	int64_t end = data + from.little ( at + 7 );
	tracked_pattern made;

	made.rows = from.little ( at + 5 );

	if ( made.rows < 1 || made.rows > TRACKED_ROWS_MOST || data <= at || end > from.size )
		return -1;

	made.cells.resize ( made.rows * out.channels );

	for ( int32_t i = 0; i < made.cells.count ( ) && data < end; i++ ) {

		tracked_cell& cell = made.cells [ i ];
		int32_t parts [ 5 ] = { };
		int32_t mask = from.byte ( data );

		if ( ( mask & 128 ) != 0 )
			data++;
		else
			mask = 31;

		for ( int32_t k = 0; k < 5; k++ )
			parts [ k ] = ( mask & 1 << k ) != 0 ? from.byte ( data++ ) : 0;

		cell.note = static_cast < uint8_t > ( parts [ 0 ] == XM_FILE_LIFT ? TRACKED_NOTE_LIFT : parts [ 0 ] > 0 && parts [ 0 ] <= XM_FILE_NOTES ? parts [ 0 ] + 12 : 0 );
		cell.instrument = static_cast < uint8_t > ( parts [ 1 ] );
		cell.effects [ 0 ] = xm_file_effect ( parts [ 3 ], parts [ 4 ] );
		xm_file_volume ( parts [ 2 ], cell );

	}

	out.patterns.push ( stock::move ( made ) );

	return end;

}

int64_t sound::xm_file_instrument ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	int32_t count = from.little ( at + 27 );
	int32_t first = out.samples.count ( );
	int64_t heads = at + from.wide ( at );
	int64_t step = from.wide ( at + 29 );
	int64_t data = heads + count * step;
	const int32_t shapes [ 4 ] = { TRACKED_WAVE_ROUND, TRACKED_WAVE_SQUARE, TRACKED_WAVE_FALL, TRACKED_WAVE_RISE };
	tracked_instrument made;

	if ( heads <= at || heads > from.size || count > 128 || ( count > 0 && ( step < 40 || step > 1024 ) ) )
		return -1;

	for ( int32_t i = 0; i < XM_FILE_NOTES && count > 0; i++ )
		made.samples [ i + 12 ] = static_cast < int16_t > ( from.byte ( at + 33 + i ) < count ? first + from.byte ( at + 33 + i ) : -1 );

	if ( count > 0 ) {

		xm_file_envelope ( from, at + 129, at + 227, from.byte ( at + 225 ), from.byte ( at + 233 ), made.volume );
		xm_file_envelope ( from, at + 177, at + 230, from.byte ( at + 226 ), from.byte ( at + 234 ), made.place );
		made.fade = from.little ( at + 239 ) / XM_FILE_FADE;

	}

	for ( int32_t s = 0; s < count; s++ ) {

		int64_t head = heads + s * step;
		int64_t bytes = from.wide ( head );
		int32_t flags = from.byte ( head + 14 );
		int32_t width = ( flags & 16 ) != 0 ? 2 : 1;
		int32_t sum = 0;
		tracked_sample one;

		one.loop.start = static_cast < int32_t > ( stock::min ( from.wide ( head + 4 ) / width, static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) ) );
		one.loop.end = one.loop.start + static_cast < int32_t > ( stock::min ( from.wide ( head + 8 ) / width, static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) ) );
		one.loop.on = ( flags & 3 ) != 0;
		one.loop.both = ( flags & 2 ) != 0;
		one.volume = stock::min ( static_cast < int32_t > ( from.byte ( head + 12 ) ), 64 );
		one.rate = TRACKED_RATE * stock::exp2 ( ( static_cast < int8_t > ( from.byte ( head + 16 ) ) + static_cast < int8_t > ( from.byte ( head + 13 ) ) / 128.0 ) / 12.0 );
		one.place = from.byte ( head + 15 );
		one.shake_shape = shapes [ from.byte ( at + 235 ) & 3 ];
		one.shake_rise = from.byte ( at + 236 );
		one.shake_depth = from.byte ( at + 237 );
		one.shake_speed = from.byte ( at + 238 );

		for ( int64_t i = 0; i + width <= bytes && data + i + width <= from.size; i += width ) {

			sum += width == 2 ? from.little ( data + i ) : from.byte ( data + i ) << 8;
			one.data.push ( static_cast < float > ( static_cast < int16_t > ( sum ) ) / 32768.0f );

		}

		data += bytes;
		out.samples.push ( stock::move ( one ) );

	}

	out.instruments.push ( stock::move ( made ) );

	return data;

}

void sound::xm_file_envelope ( const tracked_bytes& from, int64_t at, int64_t marks, int32_t points, int32_t flags, tracked_envelope& out ) {

	int32_t count = stock::min ( points, XM_FILE_POINTS );

	for ( int32_t i = 0; i < count; i++ ) {

		tracked_point point;

		point.tick = from.little ( at + i * 4 );
		point.value = static_cast < float > ( stock::min ( from.little ( at + i * 4 + 2 ), 64 ) ) / 64.0f;
		out.points.push ( point );

	}

	out.on = ( flags & 1 ) != 0 && count > 0;
	out.held = ( flags & 2 ) != 0;
	out.loop = ( flags & 4 ) != 0;
	out.held_first = out.held_last = from.byte ( marks );
	out.loop_first = from.byte ( marks + 1 );
	out.loop_last = from.byte ( marks + 2 );

}

void sound::xm_file_volume ( int32_t value, tracked_cell& cell ) {

	const tracked_act acts [ 16 ] = { tracked_act::NONE, tracked_act::NONE, tracked_act::NONE, tracked_act::NONE, tracked_act::NONE, tracked_act::NONE, tracked_act::FADE, tracked_act::FADE, tracked_act::FINE_FADE_DOWN, tracked_act::FINE_FADE_UP, tracked_act::VIBRATO, tracked_act::VIBRATO, tracked_act::PLACE, tracked_act::PLACE_SLIDE, tracked_act::PLACE_SLIDE, tracked_act::GLIDE };
	int32_t group = value >> 4 & 15;
	int32_t low = value & 15;
	bool high = group == 7 || group == 10 || group == 14 || group == 15;

	if ( value >= 16 && value <= 80 )
		cell.volume = static_cast < uint8_t > ( value - 16 );

	cell.effects [ 1 ].act = acts [ group ];
	cell.effects [ 1 ].value = static_cast < uint8_t > ( group == 12 ? low * 17 : high ? low << 4 : low );

}

sound::tracked_effect sound::xm_file_effect ( int32_t which, int32_t value ) {

	tracked_effect out;

	if ( which < 16 )
		return mod_file_effect ( which, value );

	out.value = static_cast < uint8_t > ( value );

	switch ( which ) {

		case 16:

			out.act = tracked_act::SONG_VOLUME;
			out.value = static_cast < uint8_t > ( stock::min ( value, 64 ) * 2 );

			break;

		case 17:

			out.act = tracked_act::SONG_FADE;

			break;

		case 20:

			out.act = tracked_act::LIFT;

			break;

		case 21:

			out.act = tracked_act::ENVELOPE;

			break;

		case 25:

			out.act = tracked_act::PLACE_SLIDE;

			break;

		case 27:

			out.act = tracked_act::REPEAT;

			break;

		case 29:

			out.act = tracked_act::TREMOR;

			break;

		case 33:

			out.act = value >> 4 == 1 ? tracked_act::FINER_UP : value >> 4 == 2 ? tracked_act::FINER_DOWN : tracked_act::NONE;
			out.value = static_cast < uint8_t > ( value & 15 );

			break;

		default:

			break;

	}

	return out;

}