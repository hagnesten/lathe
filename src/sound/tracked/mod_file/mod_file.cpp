#include "sound/tracked/mod_file/mod_file.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

int32_t sound::mod_file_channels ( const tracked_bytes& from ) {

	const char* four [ 4 ] = { "M.K.", "M!K!", "FLT4", "N.T." };
	int32_t first = from.byte ( 1080 ) - '0';
	int32_t second = from.byte ( 1081 ) - '0';

	for ( const char* one : four )
		if ( from.says ( 1080, one ) )
			return 4;

	if ( from.says ( 1080, "CD81" ) || from.says ( 1080, "OKTA" ) )
		return 8;

	if ( from.says ( 1081, "CHN" ) && first > 0 && first < 10 )
		return first;

	if ( ( from.says ( 1082, "CH" ) || from.says ( 1082, "CN" ) ) && first >= 0 && first < 10 && second >= 0 && second < 10 && first * 10 + second <= TRACKED_CHANNELS_MOST )
		return first * 10 + second;

	return 0;

}

bool sound::mod_file_read ( const tracked_bytes& from, tracked_song& out, stock::text& why ) {

	int32_t patterns = 0;

	out.kind = tracked_kind::MOD;
	out.channels = mod_file_channels ( from );

	if ( out.channels == 0 ) {

		why = stock::text ( "it is not a module of a kind that is known" );

		return false;

	}

	int32_t orders = stock::clamp ( static_cast < int32_t > ( from.byte ( 950 ) ), 1, 128 );

	out.name = from.words ( 0, 20 );
	out.restart = from.byte ( 951 ) < orders ? from.byte ( 951 ) : 0;

	for ( int32_t i = 0; i < 128; i++ ) {

		int32_t which = from.byte ( 952 + i );

		patterns = stock::max ( patterns, which < 128 ? which + 1 : 0 );

		if ( i < orders )
			out.orders.push ( static_cast < uint8_t > ( which ) );

	}

	for ( int32_t i = 0; i < out.channels; i++ )
		out.places [ i ] = ( i & 3 ) == 0 || ( i & 3 ) == 3 ? TRACKED_LEFT : TRACKED_RIGHT;

	int64_t at = MOD_FILE_PATTERNS;

	if ( at + static_cast < int64_t > ( patterns ) * MOD_FILE_ROWS * out.channels * 4 > from.size ) {

		why = stock::text ( "the file ends before its patterns do" );

		return false;

	}

	for ( int32_t p = 0; p < patterns; p++ ) {

		tracked_pattern made;

		made.rows = MOD_FILE_ROWS;

		for ( int32_t i = 0; i < MOD_FILE_ROWS * out.channels; i++, at += 4 ) {

			tracked_cell cell;
			int32_t period = ( from.byte ( at ) & 15 ) << 8 | from.byte ( at + 1 );

			cell.instrument = static_cast < uint8_t > ( ( from.byte ( at ) & 0x10 ) | from.byte ( at + 2 ) >> 4 );
			cell.effects [ 0 ] = mod_file_effect ( from.byte ( at + 2 ) & 15, from.byte ( at + 3 ) );

			if ( period > 0 )
				cell.note = static_cast < uint8_t > ( stock::clamp ( stock::round_to_int32 ( 12.0 * stock::log2 ( MOD_FILE_MIDDLE / period ) ) + TRACKED_MIDDLE, 0, TRACKED_NOTES - 1 ) + 1 );

			made.cells.push ( cell );

		}

		out.patterns.push ( stock::move ( made ) );

	}

	for ( int32_t i = 0; i < MOD_FILE_SAMPLES; i++ )
		mod_file_sample ( from, i, at, out );

	return true;

}

void sound::mod_file_sample ( const tracked_bytes& from, int32_t index, int64_t& at, tracked_song& out ) {

	int64_t head = 20 + static_cast < int64_t > ( index ) * 30;
	int32_t tune = from.byte ( head + 24 ) & 15;
	int32_t frames = from.big ( head + 22 ) * 2;
	tracked_sample made;
	tracked_instrument player;

	made.rate = TRACKED_RATE * stock::exp2 ( ( tune > 7 ? tune - 16 : tune ) / 96.0 );
	made.volume = stock::min ( static_cast < int32_t > ( from.byte ( head + 25 ) ), 64 );
	made.loop.start = from.big ( head + 26 ) * 2;
	made.loop.end = made.loop.start + from.big ( head + 28 ) * 2;
	made.loop.on = from.big ( head + 28 ) > 1;
	made.data.reserve ( frames );

	for ( int32_t i = 0; i < frames && at + i < from.size; i++ )
		made.data.push ( static_cast < float > ( static_cast < int8_t > ( from.byte ( at + i ) ) ) / 128.0f );

	at += frames;
	player.whole ( index );
	out.samples.push ( stock::move ( made ) );
	out.instruments.push ( stock::move ( player ) );

}

sound::tracked_effect sound::mod_file_effect ( int32_t which, int32_t value ) {

	const tracked_act acts [ 16 ] = { tracked_act::ARPEGGIO, tracked_act::SLIDE_UP, tracked_act::SLIDE_DOWN, tracked_act::GLIDE, tracked_act::VIBRATO, tracked_act::GLIDE_FADE, tracked_act::VIBRATO_FADE, tracked_act::TREMOLO, tracked_act::PLACE, tracked_act::OFFSET, tracked_act::FADE, tracked_act::JUMP, tracked_act::VOLUME, tracked_act::BREAK, tracked_act::NONE, tracked_act::SPEED };
	tracked_effect out;

	if ( which == 14 )
		return tracked_split ( value );

	out.act = acts [ which & 15 ];
	out.value = static_cast < uint8_t > ( out.act == tracked_act::BREAK ? tracked_tens ( value ) : value );

	if ( out.act == tracked_act::ARPEGGIO && value == 0 )
		out.act = tracked_act::NONE;

	if ( out.act == tracked_act::SPEED && value >= 32 )
		out.act = tracked_act::TEMPO;

	return out;

}