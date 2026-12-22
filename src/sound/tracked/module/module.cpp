#include "sound/tracked/module/module.h"
#include "sound/tracked/mod_file/mod_file.h"
#include "sound/tracked/s3m_file/s3m_file.h"
#include "sound/tracked/xm_file/xm_file.h"
#include "sound/tracked/it_file/it_file.h"
#include "stock/math/scalar/scalar.h"

sound::tracked_instrument::tracked_instrument ( ) {

	whole ( -1 );

}

void sound::tracked_instrument::whole ( int32_t sample ) {

	for ( int32_t i = 0; i < TRACKED_NOTES; i++ ) {

		samples [ i ] = static_cast < int16_t > ( sample );
		notes [ i ] = static_cast < uint8_t > ( i );

	}

}

sound::tracked_song::tracked_song ( ) {

	for ( int32_t i = 0; i < TRACKED_CHANNELS_MOST; i++ ) {

		places [ i ] = 128;
		volumes [ i ] = 64;

	}

}

uint8_t sound::tracked_bytes::byte ( int64_t at ) const {

	return at >= 0 && at < size ? from [ at ] : 0;

}

int32_t sound::tracked_bytes::little ( int64_t at ) const {

	return byte ( at ) | byte ( at + 1 ) << 8;

}

int32_t sound::tracked_bytes::big ( int64_t at ) const {

	return byte ( at ) << 8 | byte ( at + 1 );

}

int64_t sound::tracked_bytes::wide ( int64_t at ) const {

	return static_cast < int64_t > ( little ( at ) ) | static_cast < int64_t > ( little ( at + 2 ) ) << 16;

}

bool sound::tracked_bytes::says ( int64_t at, const char* words ) const {

	for ( int32_t i = 0; words [ i ]; i++ )
		if ( byte ( at + i ) != static_cast < uint8_t > ( words [ i ] ) )
			return false;

	return true;

}

stock::text sound::tracked_bytes::words ( int64_t at, int32_t most ) const {

	int32_t count = 0;

	while ( count < most && byte ( at + count ) >= 32 && byte ( at + count ) < 127 )
		count++;

	while ( count > 0 && byte ( at + count - 1 ) == 32 )
		count--;

	return count > 0 ? stock::text ( reinterpret_cast < const char* > ( from + at ), count ) : stock::text ( );

}

bool sound::tracked_known ( const stock::text& path ) {

	const char* endings [ 4 ] = { ".mod", ".s3m", ".xm", ".it" };

	for ( const char* one : endings )
		if ( path.ends ( one ) )
			return true;

	return false;

}

bool sound::tracked_read ( const uint8_t* bytes, int64_t size, tracked_song& out, stock::text& why ) {

	tracked_bytes from = { bytes, size };

	out = tracked_song ( );

	if ( from.says ( 0, "Extended Module: " ) )
		return xm_file_read ( from, out, why ) && tracked_check ( out, why );

	if ( from.says ( 0, "IMPM" ) )
		return it_file_read ( from, out, why ) && tracked_check ( out, why );

	if ( from.says ( 44, "SCRM" ) )
		return s3m_file_read ( from, out, why ) && tracked_check ( out, why );

	return mod_file_read ( from, out, why ) && tracked_check ( out, why );

}

bool sound::tracked_check ( tracked_song& song, stock::text& why ) {

	bool plays = false;

	for ( uint8_t one : song.orders ) {

		if ( one == TRACKED_ORDER_END )
			break;

		plays = plays || one < song.patterns.count ( );

	}

	if ( !plays ) {

		why = stock::text ( "it has no pattern to play" );

		return false;

	}

	for ( tracked_sample& one : song.samples ) {

		tracked_loop* loops [ 2 ] = { &one.loop, &one.held };

		for ( tracked_loop* each : loops ) {

			each->end = stock::clamp ( each->end, 0, one.data.count ( ) );
			each->on = each->on && each->start >= 0 && each->start < each->end;

		}

	}

	song.speed = song.speed > 0 ? song.speed : 6;
	song.tempo = song.tempo >= 32 ? song.tempo : 125;

	return true;

}

int32_t sound::tracked_tens ( int32_t value ) {

	return ( value >> 4 ) * 10 + ( value & 15 );

}

sound::tracked_effect sound::tracked_split ( int32_t value ) {

	const tracked_act acts [ 16 ] = { tracked_act::NONE, tracked_act::FINE_UP, tracked_act::FINE_DOWN, tracked_act::STEPPED, tracked_act::VIBRATO_SHAPE, tracked_act::TUNE, tracked_act::ROUND, tracked_act::TREMOLO_SHAPE, tracked_act::PLACE, tracked_act::REPEAT_PLAIN, tracked_act::FINE_FADE_UP, tracked_act::FINE_FADE_DOWN, tracked_act::CUT, tracked_act::LATE, tracked_act::HOLD_ROWS, tracked_act::NONE };
	tracked_effect out;

	out.act = acts [ value >> 4 & 15 ];
	out.value = static_cast < uint8_t > ( value & 15 );

	if ( out.act == tracked_act::PLACE )
		out.value = static_cast < uint8_t > ( out.value * 17 );

	return out;

}