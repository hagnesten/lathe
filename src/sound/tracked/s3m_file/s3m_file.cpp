#include "sound/tracked/s3m_file/s3m_file.h"
#include "sound/tracked/letters/letters.h"
#include "stock/math/scalar/scalar.h"

bool sound::s3m_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why ) {

	int32_t orders = from.little ( 32 );
	int32_t instruments = from.little ( 34 );
	int32_t patterns = from.little ( 36 );
	bool wide = ( from.byte ( 51 ) & 128 ) != 0;
	bool placed = from.byte ( 53 ) == 252;
	int64_t lists = 96 + static_cast < int64_t > ( orders );
	int64_t places = lists + ( static_cast < int64_t > ( instruments ) + patterns ) * 2;

	out.kind = tracked_kind::S3M;
	out.name = from.words ( 0, 28 );

	if ( orders > TRACKED_ORDERS_MOST || instruments > 255 || patterns > 254 || places > from.size ) {

		why = stock::text ( "the file ends inside its lists" );

		return false;

	}

	out.volume = stock::min ( static_cast < int32_t > ( from.byte ( 48 ) ), 64 ) * 2;
	out.speed = from.byte ( 49 );
	out.tempo = from.byte ( 50 );
	out.level = static_cast < float > ( stock::max ( from.byte ( 51 ) & 127, 16 ) ) / 96.0f;

	for ( int32_t i = 0; i < orders; i++ )
		out.orders.push ( from.byte ( 96 + i ) );

	for ( int32_t i = 0; i < S3M_FILE_CHANNELS; i++ ) {

		int32_t setting = from.byte ( 64 + i );
		int32_t place = from.byte ( places + i );

		if ( setting < 16 )
			out.channels = i + 1;

		if ( !wide )
			continue;

		out.places [ i ] = ( setting & 15 ) < 8 ? TRACKED_LEFT : TRACKED_RIGHT;

		if ( placed && ( place & 32 ) != 0 )
			out.places [ i ] = ( place & 15 ) * 17;

	}

	if ( out.channels == 0 ) {

		why = stock::text ( "every channel of it is off" );

		return false;

	}

	for ( int32_t i = 0; i < instruments; i++ )
		s3m_file_sample ( from, static_cast < int64_t > ( from.little ( lists + i * 2 ) ) * 16, i, from.little ( 42 ) == 1, out );

	for ( int32_t i = 0; i < patterns; i++ )
		s3m_file_pattern ( from, static_cast < int64_t > ( from.little ( lists + ( static_cast < int64_t > ( instruments ) + i ) * 2 ) ) * 16, out );

	return true;

}

void sound::s3m_file_sample ( const tracked_bytes& from, int64_t at, int32_t index, bool plain, tracked_song& out ) {

	tracked_sample made;
	tracked_instrument player;

	player.whole ( index );

	if ( at > 0 && from.byte ( at ) == 1 && from.byte ( at + 30 ) == 0 ) {

		int64_t data = ( static_cast < int64_t > ( from.byte ( at + 13 ) ) << 16 | from.little ( at + 14 ) ) * 16;
		int64_t frames = stock::min ( from.wide ( at + 16 ), static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) );
		int32_t flags = from.byte ( at + 31 );
		int32_t width = ( flags & 4 ) != 0 ? 2 : 1;

		made.loop.start = static_cast < int32_t > ( stock::min ( from.wide ( at + 20 ), static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) ) );
		made.loop.end = static_cast < int32_t > ( stock::min ( from.wide ( at + 24 ), static_cast < int64_t > ( TRACKED_SAMPLE_MOST ) ) );
		made.loop.on = ( flags & 1 ) != 0;
		made.volume = stock::min ( static_cast < int32_t > ( from.byte ( at + 28 ) ), 64 );
		made.rate = from.wide ( at + 32 ) > 0 ? static_cast < double > ( from.wide ( at + 32 ) ) : TRACKED_RATE;

		for ( int64_t i = 0; i < frames && data + ( i + 1 ) * width <= from.size; i++ ) {

			int32_t raw = width == 2 ? from.little ( data + i * 2 ) : from.byte ( data + i ) << 8;

			made.data.push ( static_cast < float > ( static_cast < int16_t > ( plain ? raw : raw ^ 0x8000 ) ) / 32768.0f );

		}

	}

	out.samples.push ( stock::move ( made ) );
	out.instruments.push ( stock::move ( player ) );

}

void sound::s3m_file_pattern ( const tracked_bytes& from, int64_t at, tracked_song& out ) {

	tracked_pattern made;
	int64_t end = stock::min ( at + from.little ( at ), from.size );

	made.rows = S3M_FILE_ROWS;
	made.cells.resize ( S3M_FILE_ROWS * out.channels );
	at += 2;

	for ( int32_t row = 0; row < S3M_FILE_ROWS && at > 2 && at < end; ) {

		int32_t what = from.byte ( at++ );
		int32_t channel = what & 31;
		tracked_cell none;
		tracked_cell& cell = channel < out.channels ? made.cells [ row * out.channels + channel ] : none;

		if ( what == 0 )
			row++;

		if ( ( what & 32 ) != 0 ) {

			int32_t note = from.byte ( at );
			int32_t place = ( note >> 4 ) * 12 + ( note & 15 ) + 12;

			cell.note = static_cast < uint8_t > ( note == 254 ? TRACKED_NOTE_CUT : note == 255 || place >= TRACKED_NOTES ? 0 : place + 1 );
			cell.instrument = from.byte ( at + 1 );
			at += 2;

		}

		if ( ( what & 64 ) != 0 )
			cell.volume = static_cast < uint8_t > ( stock::min ( static_cast < int32_t > ( from.byte ( at++ ) ), 64 ) );

		if ( ( what & 128 ) != 0 ) {

			cell.effects [ 0 ] = letters_effect ( from.byte ( at ), from.byte ( at + 1 ), tracked_kind::S3M );
			at += 2;

		}

	}

	out.patterns.push ( stock::move ( made ) );

}