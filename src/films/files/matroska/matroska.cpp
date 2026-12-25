#include "films/files/matroska/matroska.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool films::matroska_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && packets_big ( bytes, 4 ) == MATROSKA_MARK;

}

int32_t films::matroska_number ( track_window& from, int64_t at, bool marked, int64_t& out ) {

	const uint8_t* bytes = packets_look ( from, at, 1 );

	if ( !bytes || bytes [ 0 ] == 0 )
		return 0;

	int32_t length = __builtin_clz ( bytes [ 0 ] ) - 23;

	bytes = packets_look ( from, at, length );

	if ( !bytes )
		return 0;

	uint64_t value = packets_big ( bytes, length );
	uint64_t mask = ( 1ull << ( 7 * length ) ) - 1;

	if ( marked )
		out = static_cast < int64_t > ( value );
	else
		out = ( value & mask ) == mask ? MATROSKA_UNKNOWN : static_cast < int64_t > ( value & mask );

	return length;

}

bool films::matroska_next ( track_window& from, int64_t& at, int64_t end, matroska_part& out ) {

	int64_t id = 0;
	int64_t size = 0;
	int32_t used = matroska_number ( from, at, true, id );

	if ( used == 0 || used > 4 )
		return false;

	int32_t more = matroska_number ( from, at + used, false, size );

	if ( more == 0 )
		return false;

	out.id = static_cast < uint32_t > ( id );
	out.at = at + used + more;
	out.size = size;
	at = out.at;

	if ( out.id == MATROSKA_SEGMENT || out.id == MATROSKA_CLUSTER )
		return true;

	if ( size == MATROSKA_UNKNOWN || out.at > end || size > end - out.at )
		return false;

	at += size;

	return true;

}

uint64_t films::matroska_whole ( track_window& from, const matroska_part& part ) {

	const uint8_t* bytes = part.size > 0 && part.size <= 8 ? packets_look ( from, part.at, static_cast < int32_t > ( part.size ) ) : nullptr;

	return bytes ? packets_big ( bytes, static_cast < int32_t > ( part.size ) ) : 0;

}

double films::matroska_real ( track_window& from, const matroska_part& part ) {

	uint64_t bits = matroska_whole ( from, part );
	double wide = 0.0;
	float narrow = 0.0f;

	if ( part.size == 4 ) {

		uint32_t half = static_cast < uint32_t > ( bits );

		stock::bytes_copy ( &narrow, &half, 4 );

		return static_cast < double > ( narrow );

	}

	if ( part.size == 8 )
		stock::bytes_copy ( &wide, &bits, 8 );

	return wide;

}

stock::text films::matroska_words ( track_window& from, const matroska_part& part ) {

	const uint8_t* bytes = part.size > 0 && part.size <= 256 ? packets_look ( from, part.at, static_cast < int32_t > ( part.size ) ) : nullptr;
	int32_t size = 0;

	while ( bytes && size < part.size && bytes [ size ] )
		size++;

	return bytes ? stock::text ( reinterpret_cast < const char* > ( bytes ), size ) : stock::text ( );

}

void films::matroska_info ( matroska_reading& of, const matroska_part& part ) {

	int64_t at = part.at;
	double length = 0.0;
	matroska_part one;

	while ( at < part.at + part.size && matroska_next ( of.from, at, part.at + part.size, one ) ) {

		if ( one.id == MATROSKA_SCALE )
			of.scale = static_cast < double > ( matroska_whole ( of.from, one ) ) * 1.0e-9;
		else if ( one.id == MATROSKA_LENGTH )
			length = matroska_real ( of.from, one );

	}

	length *= of.scale;

	if ( length > 0.0 && length < FILM_PACKETS_TIME_MOST )
		of.out->length = length;

}

void films::matroska_tracks ( matroska_reading& of, const matroska_part& part ) {

	int64_t at = part.at;
	matroska_part one;

	while ( at < part.at + part.size && matroska_next ( of.from, at, part.at + part.size, one ) ) {

		if ( one.id != MATROSKA_TRACK || of.out->tracks.count ( ) >= MATROSKA_LACES_MOST )
			continue;

		track made;

		made.channels = 1;
		made.sample_rate = 8000;
		matroska_track ( of, one, made, 0 );
		matroska_codec ( made );
		of.out->tracks.push ( stock::move ( made ) );

	}

}

void films::matroska_track ( matroska_reading& of, const matroska_part& part, track& to, int32_t depth ) {

	int64_t at = part.at;
	matroska_part one;

	while ( at < part.at + part.size && matroska_next ( of.from, at, part.at + part.size, one ) ) {

		uint64_t whole = matroska_whole ( of.from, one );
		int32_t small = static_cast < int32_t > ( stock::min < uint64_t > ( whole, 0x7fffffff ) );

		switch ( one.id ) {

			case MATROSKA_VIDEO:
			case MATROSKA_AUDIO:
			case MATROSKA_COLOR: {

				if ( depth < MATROSKA_DEEPEST )
					matroska_track ( of, one, to, depth + 1 );

				break;

			}

			case MATROSKA_SETUP: {

				if ( one.size <= FILM_PACKETS_SETUP_MOST )
					packets_load ( *of.from.from, one.at, one.size, to.setup );

				break;

			}

			case MATROSKA_MATRIX: {

				to.matrix_known = whole == 1 || whole == 5 || whole == 6 || whole == 9;
				to.matrix = whole == 9 ? frame_matrix::BT2020 : whole == 1 ? frame_matrix::BT709 : frame_matrix::BT601;
				break;

			}

			case MATROSKA_RANGE: {

				to.range_known = whole == 1 || whole == 2;
				to.wide = whole == 2;
				break;

			}

			case MATROSKA_NUMBER: to.number = static_cast < int64_t > ( whole ); break;
			case MATROSKA_KIND: to.picture = whole == 1; to.heard = whole == 2; break;
			case MATROSKA_CODEC: to.name = matroska_words ( of.from, one ); break;
			case MATROSKA_DELAY: to.delay = static_cast < int64_t > ( stock::min < uint64_t > ( whole, 1000000000000ull ) ); break;
			case MATROSKA_SEALED: to.sealed = true; break;
			case MATROSKA_WIDTH: to.width = small; break;
			case MATROSKA_HEIGHT: to.height = small; break;
			case MATROSKA_CLEAR: to.clear = whole == 1; break;
			case MATROSKA_RATE: to.sample_rate = static_cast < int32_t > ( stock::clamp ( matroska_real ( of.from, one ), 0.0, 1.0e6 ) ); break;
			case MATROSKA_CHANNELS: to.channels = small; break;
			case MATROSKA_BITS: to.bits = small; break;
			default: break;

		}

	}

}

void films::matroska_codec ( track& to ) {

	to.codec = track_codec::OTHER;

	if ( to.name == "V_VP8" )
		to.codec = track_codec::VP8;
	else if ( to.name == "V_VP9" )
		to.codec = track_codec::VP9;
	else if ( to.name == "V_AV1" )
		to.codec = track_codec::AV1;
	else if ( to.name == "V_MPEG4/ISO/AVC" )
		to.codec = track_codec::AVC;
	else if ( to.name == "V_MPEGH/ISO/HEVC" )
		to.codec = track_codec::HEVC;
	else if ( to.name == "A_OPUS" )
		to.codec = track_codec::OPUS;
	else if ( to.name == "A_VORBIS" )
		to.codec = track_codec::VORBIS;
	else if ( to.name == "A_PCM/INT/LIT" || to.name == "A_PCM/INT/BIG" || to.name == "A_PCM/FLOAT/IEEE" )
		to.codec = track_codec::WHOLE;

	to.real = to.name == "A_PCM/FLOAT/IEEE";
	to.big = to.name == "A_PCM/INT/BIG";

}

void films::matroska_more ( matroska_reading& of, const matroska_part& part, matroska_block& to, int32_t depth ) {

	int64_t at = part.at;
	uint64_t kind = 1;
	matroska_part held;
	matroska_part one;

	while ( at < part.at + part.size && matroska_next ( of.from, at, part.at + part.size, one ) ) {

		if ( one.id == MATROSKA_MORE && depth == 0 )
			matroska_more ( of, one, to, 1 );
		else if ( one.id == MATROSKA_MORE_KIND )
			kind = matroska_whole ( of.from, one );
		else if ( one.id == MATROSKA_MORE_BYTES )
			held = one;

	}

	if ( held.size > 0 && kind == 1 ) {

		to.clear_at = held.at;
		to.clear_size = held.size;

	}

}

void films::matroska_group ( matroska_reading& of, const matroska_part& part ) {

	int64_t at = part.at;
	matroska_block block;
	matroska_part one;

	while ( at < part.at + part.size && matroska_next ( of.from, at, part.at + part.size, one ) ) {

		if ( one.id == MATROSKA_BLOCK ) {

			block.at = one.at;
			block.size = one.size;

		} else if ( one.id == MATROSKA_BUILDS_ON )
			block.key = false;
		else if ( one.id == MATROSKA_ADDITIONS )
			matroska_more ( of, one, block, 0 );

	}

	if ( block.size > 0 )
		matroska_take ( of, block );

}

bool films::matroska_laces ( matroska_reading& of, const matroska_block& block, int64_t at, int32_t kind, stock::list < int64_t >& out, int64_t& first ) {

	const int64_t end = block.at + block.size;
	const uint8_t* head = packets_look ( of.from, at, 1 );

	if ( !head )
		return false;

	int32_t count = head [ 0 ] + 1;
	int64_t used = 0;

	at++;

	for ( int32_t i = 0; i < count - 1 && kind != 2; i++ ) {

		int64_t size = 0;

		if ( kind == 1 ) {

			for ( uint8_t part = 255; part == 255; ) {

				const uint8_t* byte = packets_look ( of.from, at++, 1 );

				if ( !byte )
					return false;

				part = byte [ 0 ];
				size += part;

			}

		} else {

			int32_t length = matroska_number ( of.from, at, false, size );

			if ( length == 0 || size == MATROSKA_UNKNOWN )
				return false;

			at += length;

			if ( i > 0 )
				size += out.back ( ) - ( ( 1ll << ( 7 * length - 1 ) ) - 1 );

		}

		if ( size < 0 || size > block.size )
			return false;

		out.push ( size );
		used += size;

	}

	int64_t left = end - at - used;

	if ( left < 0 )
		return false;

	first = at;

	if ( kind == 2 ) {

		if ( left % count != 0 )
			return false;

		for ( int32_t i = 0; i < count; i++ )
			out.push ( left / count );

	} else
		out.push ( left );

	return true;

}

void films::matroska_take ( matroska_reading& of, const matroska_block& block ) {

	int64_t number = 0;
	int32_t used = matroska_number ( of.from, block.at, false, number );
	const uint8_t* head = used > 0 ? packets_look ( of.from, block.at + used, 3 ) : nullptr;
	track* to = nullptr;

	if ( !head || used + 3 > block.size )
		return;

	for ( track& each : of.out->tracks )
		if ( each.number == number )
			to = &each;

	if ( !to || to->codec == track_codec::OTHER )
		return;

	int64_t moment = of.cluster + static_cast < int16_t > ( packets_big ( head, 2 ) );
	uint8_t flags = head [ 2 ];
	int32_t kind = ( flags >> 1 ) & 3;
	track_packet one;
	stock::list < int64_t > laces;
	int64_t at = block.at + used + 3;

	one.time = static_cast < double > ( moment ) * of.scale;
	one.key = block.simple ? ( flags & 0x80 ) != 0 : block.key;
	one.hidden = ( flags & 0x08 ) != 0;
	one.clear_at = block.clear_at;
	one.clear_size = static_cast < int32_t > ( stock::min < int64_t > ( block.clear_size, FILM_PACKETS_SIZE_MOST ) );

	if ( kind == 0 )
		laces.push ( block.at + block.size - at );
	else if ( !matroska_laces ( of, block, at, kind, laces, at ) )
		return;

	for ( int64_t size : laces ) {

		one.at = at;
		one.size = static_cast < int32_t > ( stock::min < int64_t > ( size, FILM_PACKETS_SIZE_MOST + 1 ) );
		packets_add ( *to, one );
		at += size;

	}

}

bool films::matroska_open ( matroska_reading& of, const sound::supply& from, track_set& out, stock::text& why ) {

	of.out = &out;

	if ( packets_window ( of.from, from ) )
		return true;

	why = stock::text ( "it cannot be read" );

	return false;

}

void films::matroska_grow ( matroska_reading& of, int64_t until ) {

	matroska_part one;

	while ( of.at < until && !of.done ) {

		of.done = of.at >= of.from.size || !matroska_next ( of.from, of.at, of.from.size, one );

		if ( of.done )
			return;

		if ( one.id == MATROSKA_INFO )
			matroska_info ( of, one );
		else if ( one.id == MATROSKA_TRACKS && of.out->tracks.empty ( ) )
			matroska_tracks ( of, one );
		else if ( one.id == MATROSKA_TIME )
			of.cluster = static_cast < int64_t > ( matroska_whole ( of.from, one ) & 0xffffffffffffull );
		else if ( one.id == MATROSKA_GROUP )
			matroska_group ( of, one );
		else if ( one.id == MATROSKA_SIMPLE ) {

			matroska_block block;

			block.at = one.at;
			block.size = one.size;
			block.simple = true;
			matroska_take ( of, block );

		}

	}

	of.done = of.done || of.at >= of.from.size;

}