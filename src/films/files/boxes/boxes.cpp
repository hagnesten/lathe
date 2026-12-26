#include "films/files/boxes/boxes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool films::boxes_is ( const uint8_t* bytes, int64_t size ) {

	uint32_t name = size >= 8 ? stock::read_be32 ( bytes + 4 ) : 0;

	return name == BOXES_NAME ( 'f', 't', 'y', 'p' ) || name == BOXES_NAME ( 'm', 'o', 'o', 'v' ) || name == BOXES_NAME ( 'm', 'd', 'a', 't' ) || name == BOXES_NAME ( 'w', 'i', 'd', 'e' );

}

bool films::boxes_next ( track_window& from, int64_t& at, int64_t end, box& out ) {

	const uint8_t* head = at <= end - 8 ? packets_look ( from, at, 8 ) : nullptr;

	if ( !head )
		return false;

	int64_t size = stock::read_be32 ( head );
	int64_t used = 8;

	out.name = stock::read_be32 ( head + 4 );

	if ( size == 1 ) {

		head = packets_look ( from, at + 8, 8 );
		size = head ? static_cast < int64_t > ( stock::read_be64 ( head ) & 0x7fffffffffffffffull ) : 0;
		used = 16;

	} else if ( size == 0 )
		size = end - at;

	if ( size < used || size > end - at )
		return false;

	out.at = at + used;
	out.size = size - used;
	at += size;

	return true;

}

void films::boxes_walk ( box_reading& of, const box& part, box_track* to, int32_t depth ) {

	int64_t at = part.at;
	box one;

	while ( depth < BOXES_DEEPEST && boxes_next ( of.from, at, part.at + part.size, one ) )
		boxes_take ( of, one, to, depth );

}

void films::boxes_take ( box_reading& of, const box& one, box_track* to, int32_t depth ) {

	switch ( one.name ) {

		case BOXES_NAME ( 'm', 'v', 'e', 'x' ): of.split = true; boxes_walk ( of, one, to, depth + 1 ); return;
		case BOXES_NAME ( 'm', 'o', 'o', 'v' ):
		case BOXES_NAME ( 'm', 'd', 'i', 'a' ):
		case BOXES_NAME ( 'm', 'i', 'n', 'f' ):
		case BOXES_NAME ( 's', 't', 'b', 'l' ):
		case BOXES_NAME ( 'e', 'd', 't', 's' ): boxes_walk ( of, one, to, depth + 1 ); return;
		case BOXES_NAME ( 'm', 'v', 'h', 'd' ): boxes_movie ( of, one ); return;
		case BOXES_NAME ( 'm', 'e', 'h', 'd' ): boxes_whole ( of, one ); return;
		case BOXES_NAME ( 't', 'r', 'e', 'x' ): boxes_usual ( of, one ); return;
		default: break;

	}

	if ( one.name == BOXES_NAME ( 't', 'r', 'a', 'k' ) && !to && of.tracks.count ( ) < BOXES_TRACKS_MOST ) {

		of.tracks.push ( box_track ( ) );
		boxes_walk ( of, one, &of.tracks.back ( ), depth + 1 );

		return;

	}

	if ( !to )
		return;

	switch ( one.name ) {

		case BOXES_NAME ( 't', 'k', 'h', 'd' ): {

			const uint8_t* head = packets_look ( of.from, one.at, 24 );

			if ( head && one.size >= 24 )
				to->made.number = stock::read_be32 ( head + ( head [ 0 ] == 1 ? 20 : 12 ) );

			break;

		}

		case BOXES_NAME ( 'h', 'd', 'l', 'r' ): {

			const uint8_t* head = one.size >= 12 ? packets_look ( of.from, one.at, 12 ) : nullptr;
			uint32_t kind = head ? stock::read_be32 ( head + 8 ) : 0;

			to->made.picture = to->made.picture || kind == BOXES_NAME ( 'v', 'i', 'd', 'e' );
			to->made.heard = to->made.heard || kind == BOXES_NAME ( 's', 'o', 'u', 'n' );
			break;

		}

		case BOXES_NAME ( 'm', 'd', 'h', 'd' ): boxes_scale ( of, one, *to ); break;
		case BOXES_NAME ( 'e', 'l', 's', 't' ): boxes_edit ( of, one, *to ); break;
		case BOXES_NAME ( 's', 't', 's', 'd' ): boxes_codec ( of, one, *to, depth ); break;
		case BOXES_NAME ( 's', 't', 't', 's' ): boxes_table ( of, one, to->times ); break;
		case BOXES_NAME ( 'c', 't', 't', 's' ): boxes_table ( of, one, to->shifts ); break;
		case BOXES_NAME ( 's', 't', 's', 'z' ): boxes_table ( of, one, to->sizes ); break;
		case BOXES_NAME ( 's', 't', 's', 'c' ): boxes_table ( of, one, to->runs ); break;
		case BOXES_NAME ( 's', 't', 'c', 'o' ): boxes_table ( of, one, to->places ); break;
		case BOXES_NAME ( 'c', 'o', '6', '4' ): boxes_table ( of, one, to->places ); to->wide = true; break;
		case BOXES_NAME ( 's', 't', 's', 's' ): boxes_table ( of, one, to->keys ); to->all_keys = false; break;
		default: break;

	}

}

void films::boxes_movie ( box_reading& of, const box& one ) {

	const uint8_t* head = one.size >= 32 ? packets_look ( of.from, one.at, 32 ) : nullptr;

	if ( !head )
		return;

	bool wide = head [ 0 ] == 1;
	double length = wide ? static_cast < double > ( stock::read_be64 ( head + 24 ) ) : static_cast < double > ( stock::read_be32 ( head + 16 ) );

	of.scale = stock::read_be32 ( head + ( wide ? 20 : 12 ) );
	length = of.scale > 0.0 ? length / of.scale : 0.0;
	of.length = length < FILM_PACKETS_TIME_MOST ? length : 0.0;

}

void films::boxes_whole ( box_reading& of, const box& one ) {

	const uint8_t* head = one.size >= 8 ? packets_look ( of.from, one.at, static_cast < int32_t > ( stock::min < int64_t > ( one.size, 12 ) ) ) : nullptr;

	if ( !head || ( head [ 0 ] == 1 && one.size < 12 ) || !( of.scale > 0.0 ) )
		return;

	double length = ( head [ 0 ] == 1 ? static_cast < double > ( stock::read_be64 ( head + 4 ) ) : static_cast < double > ( stock::read_be32 ( head + 4 ) ) ) / of.scale;

	of.length = length < FILM_PACKETS_TIME_MOST ? stock::max ( of.length, length ) : of.length;

}

void films::boxes_scale ( box_reading& of, const box& one, box_track& to ) {

	const uint8_t* head = one.size >= 24 ? packets_look ( of.from, one.at, 24 ) : nullptr;

	if ( head )
		to.scale = stock::read_be32 ( head + ( head [ 0 ] == 1 ? 20 : 12 ) );

}

void films::boxes_edit ( box_reading& of, const box& one, box_track& to ) {

	stock::list < uint8_t > table;

	boxes_table ( of, one, table );

	bool wide = !table.empty ( ) && table [ 0 ] == 1;
	int64_t count = boxes_cell ( table, 4 );
	int64_t step = wide ? 20 : 12;

	for ( int64_t i = 0; i < count && 8 + ( i + 1 ) * step <= table.count ( ); i++ ) {

		const uint8_t* each = table.data ( ) + 8 + i * step;
		int64_t start = wide ? static_cast < int64_t > ( stock::read_be64 ( each + 8 ) ) : static_cast < int32_t > ( stock::read_be32 ( each + 4 ) );
		double length = wide ? static_cast < double > ( stock::read_be64 ( each ) ) : static_cast < double > ( stock::read_be32 ( each ) );

		if ( start >= 0 ) {

			to.ahead = start;

			return;

		}

		to.waits += of.scale > 0.0 ? length / of.scale : 0.0;

	}

}

void films::boxes_codec ( box_reading& of, const box& one, box_track& to, int32_t depth ) {

	int64_t at = one.at + 8;
	box entry;

	if ( one.size < 16 || !boxes_next ( of.from, at, one.at + one.size, entry ) )
		return;

	const char letters [ 5 ] = { static_cast < char > ( entry.name >> 24 ), static_cast < char > ( entry.name >> 16 ), static_cast < char > ( entry.name >> 8 ), static_cast < char > ( entry.name ), 0 };
	int32_t head_size = to.made.picture ? BOXES_PICTURE_HEAD : BOXES_SOUND_HEAD;
	const uint8_t* head = entry.size >= head_size ? packets_look ( of.from, entry.at, head_size ) : nullptr;

	to.made.name = stock::text ( letters );
	boxes_known ( to.made, entry.name );

	if ( !head )
		return;

	if ( to.made.picture ) {

		to.made.width = stock::read_be16 ( head + 24 );
		to.made.height = stock::read_be16 ( head + 26 );

	} else {

		to.made.channels = stock::read_be16 ( head + 16 );
		to.made.bits = to.made.bits > 0 ? to.made.bits : stock::read_be16 ( head + 18 );
		to.made.sample_rate = static_cast < int32_t > ( stock::read_be32 ( head + 24 ) >> 16 );

	}

	box part;
	int64_t inside = entry.at + head_size;

	while ( depth < BOXES_DEEPEST && boxes_next ( of.from, inside, entry.at + entry.size, part ) ) {

		if ( part.name == BOXES_NAME ( 'c', 'o', 'l', 'r' ) )
			boxes_colors ( of, part, to.made );
		else if ( part.name == BOXES_NAME ( 'a', 'v', '1', 'C' ) || part.name == BOXES_NAME ( 'a', 'v', 'c', 'C' ) || part.name == BOXES_NAME ( 'h', 'v', 'c', 'C' ) || part.name == BOXES_NAME ( 'd', 'O', 'p', 's' ) )
			packets_load ( *of.from.from, part.at, stock::min < int64_t > ( part.size, FILM_PACKETS_SETUP_MOST ), to.made.setup );

	}

}

void films::boxes_known ( track& to, uint32_t name ) {

	to.codec = track_codec::WHOLE;

	switch ( name ) {

		case BOXES_NAME ( 'v', 'p', '0', '8' ): to.codec = track_codec::VP8; break;
		case BOXES_NAME ( 'v', 'p', '0', '9' ): to.codec = track_codec::VP9; break;
		case BOXES_NAME ( 'a', 'v', '0', '1' ): to.codec = track_codec::AV1; break;
		case BOXES_NAME ( 'a', 'v', 'c', '1' ):
		case BOXES_NAME ( 'a', 'v', 'c', '3' ): to.codec = track_codec::AVC; break;
		case BOXES_NAME ( 'h', 'v', 'c', '1' ):
		case BOXES_NAME ( 'h', 'e', 'v', '1' ): to.codec = track_codec::HEVC; break;
		case BOXES_NAME ( 'O', 'p', 'u', 's' ): to.codec = track_codec::OPUS; break;
		case BOXES_NAME ( 's', 'o', 'w', 't' ): to.bits = 16; break;
		case BOXES_NAME ( 't', 'w', 'o', 's' ): to.bits = 16; to.big = true; break;
		case BOXES_NAME ( 'i', 'n', '2', '4' ): to.bits = 24; to.big = true; break;
		case BOXES_NAME ( 'i', 'n', '3', '2' ): to.bits = 32; to.big = true; break;
		case BOXES_NAME ( 'f', 'l', '3', '2' ): to.bits = 32; to.big = true; to.real = true; break;
		case BOXES_NAME ( 'e', 'n', 'c', 'v' ):
		case BOXES_NAME ( 'e', 'n', 'c', 'a' ): to.codec = track_codec::OTHER; to.sealed = true; break;
		default: to.codec = track_codec::OTHER; break;

	}

}

void films::boxes_colors ( box_reading& of, const box& one, track& to ) {

	const uint8_t* head = one.size >= 10 ? packets_look ( of.from, one.at, static_cast < int32_t > ( stock::min < int64_t > ( one.size, 11 ) ) ) : nullptr;

	if ( !head )
		return;

	uint32_t kind = stock::read_be32 ( head );
	uint32_t matrix = stock::read_be16 ( head + 8 );

	if ( kind != BOXES_NAME ( 'n', 'c', 'l', 'x' ) && kind != BOXES_NAME ( 'n', 'c', 'l', 'c' ) )
		return;

	to.matrix_known = matrix == 1 || matrix == 5 || matrix == 6 || matrix == 9;
	to.matrix = matrix == 9 ? frame_matrix::BT2020 : matrix == 1 ? frame_matrix::BT709 : frame_matrix::BT601;
	to.range_known = kind == BOXES_NAME ( 'n', 'c', 'l', 'x' ) && one.size >= 11;
	to.wide = to.range_known && ( head [ 10 ] & 0x80 ) != 0;

}

void films::boxes_table ( box_reading& of, const box& one, stock::list < uint8_t >& to ) {

	if ( one.size <= BOXES_TABLE_MOST && !packets_load ( *of.from.from, one.at, one.size, to ) )
		to.clear ( );

}

uint32_t films::boxes_cell ( const stock::list < uint8_t >& table, int64_t at ) {

	return at >= 0 && at + 4 <= table.count ( ) ? stock::read_be32 ( table.data ( ) + at ) : 0;

}

void films::boxes_add ( box_track& to, int64_t at, uint32_t size, int64_t moment, bool key ) {

	track& made = to.made;
	track_packet one;

	one.at = at;
	one.size = static_cast < int32_t > ( stock::min < uint32_t > ( size, FILM_PACKETS_SIZE_MOST + 1 ) );
	one.time = to.scale > 0.0 ? static_cast < double > ( moment - to.ahead ) / to.scale + to.waits : 0.0;
	one.key = key;

	if ( made.codec == track_codec::WHOLE && !made.packets.empty ( ) && made.packets.back ( ).at + made.packets.back ( ).size == at && one.size <= BOXES_JOINED_MOST - made.packets.back ( ).size )
		made.packets.back ( ).size += one.size;
	else if ( made.codec != track_codec::OTHER )
		packets_add ( made, one );

}

void films::boxes_samples ( box_track& of ) {

	const uint32_t same = boxes_cell ( of.sizes, 4 );
	const int64_t count = stock::min < int64_t > ( boxes_cell ( of.sizes, 8 ), same > 0 ? 0xffffffffll : ( of.sizes.count ( ) - 12 ) / 4 );
	const int64_t chunks = stock::min < int64_t > ( boxes_cell ( of.places, 4 ), ( of.places.count ( ) - 8 ) / ( of.wide ? 8 : 4 ) );
	const int64_t runs = stock::min < int64_t > ( boxes_cell ( of.runs, 4 ), ( of.runs.count ( ) - 8 ) / 12 );
	int64_t which = 0;
	int64_t run = 0;
	int64_t time_at = 8;
	uint32_t time_left = boxes_cell ( of.times, time_at );
	int64_t shift_at = 8;
	uint32_t shift_left = boxes_cell ( of.shifts, shift_at );
	int64_t key_at = 8;
	int64_t moment = 0;

	for ( int64_t c = 0; c < chunks && which < count; c++ ) {

		int64_t at = of.wide ? static_cast < int64_t > ( stock::read_be64 ( of.places.data ( ) + 8 + c * 8 ) & 0x7fffffffffffffffull ) : boxes_cell ( of.places, 8 + c * 4 );

		while ( run + 1 < runs && boxes_cell ( of.runs, 8 + ( run + 1 ) * 12 ) <= c + 1 )
			run++;

		uint32_t inside = runs > 0 ? boxes_cell ( of.runs, 12 + run * 12 ) : 0;

		for ( uint32_t i = 0; i < inside && which < count; i++, which++ ) {

			uint32_t size = same > 0 ? same : boxes_cell ( of.sizes, 12 + which * 4 );

			while ( time_left == 0 && time_at + 16 <= of.times.count ( ) ) {

				time_at += 8;
				time_left = boxes_cell ( of.times, time_at );

			}

			while ( shift_left == 0 && shift_at + 16 <= of.shifts.count ( ) ) {

				shift_at += 8;
				shift_left = boxes_cell ( of.shifts, shift_at );

			}

			while ( key_at < of.keys.count ( ) && boxes_cell ( of.keys, key_at ) < which + 1 )
				key_at += 4;

			int64_t shift = shift_left > 0 ? static_cast < int32_t > ( boxes_cell ( of.shifts, shift_at + 4 ) ) : 0;

			if ( of.made.packets.count ( ) >= FILM_PACKETS_MOST || at > 0x7fffffffffffffffll - size )
				return;

			boxes_add ( of, at, size, moment + shift, of.all_keys || boxes_cell ( of.keys, key_at ) == which + 1 );
			at += size;
			moment += time_left > 0 ? boxes_cell ( of.times, time_at + 4 ) : 0;
			time_left -= time_left > 0 ? 1 : 0;
			shift_left -= shift_left > 0 ? 1 : 0;

			if ( same > 0 && of.made.packets.empty ( ) )
				return;

		}

	}

	of.passed = moment;

}

void films::boxes_usual ( box_reading& of, const box& one ) {

	const uint8_t* head = one.size >= 24 ? packets_look ( of.from, one.at, 24 ) : nullptr;

	for ( box_track& each : of.tracks )
		if ( head && each.made.number == stock::read_be32 ( head + 4 ) ) {

			each.usual_time = stock::read_be32 ( head + 12 );
			each.usual_size = stock::read_be32 ( head + 16 );
			each.usual_flags = stock::read_be32 ( head + 20 );

		}

}

void films::boxes_fragment ( box_reading& of, const box& part ) {

	int64_t at = part.at;
	box_track* to = nullptr;
	box_run usual;
	box one;

	while ( boxes_next ( of.from, at, part.at + part.size, one ) ) {

		const uint8_t* head = packets_look ( of.from, one.at, static_cast < int32_t > ( stock::min < int64_t > ( one.size, 40 ) ) );

		if ( one.name == BOXES_NAME ( 't', 'f', 'h', 'd' ) && head && one.size >= 8 ) {

			uint32_t flags = stock::read_be32 ( head ) & 0xffffffu;
			const uint8_t* next = head + 8;
			const uint8_t* end = head + stock::min < int64_t > ( one.size, 40 );

			for ( box_track& each : of.tracks )
				if ( each.made.number == stock::read_be32 ( head + 4 ) )
					to = &each;

			if ( !to || next + ( flags & 1 ? 8 : 0 ) + ( flags & 2 ? 4 : 0 ) + ( flags & 8 ? 4 : 0 ) + ( flags & 16 ? 4 : 0 ) + ( flags & 32 ? 4 : 0 ) > end )
				return;

			usual = box_run { of.fragment, to->usual_time, to->usual_size, to->usual_flags };

			if ( flags & 1 ) {

				usual.at = static_cast < int64_t > ( stock::read_be64 ( next ) & 0x3fffffffffffffffull );
				next += 8;

			}

			next += flags & 2 ? 4 : 0;

			if ( flags & 8 ) {

				usual.time = stock::read_be32 ( next );
				next += 4;

			}

			if ( flags & 16 ) {

				usual.size = stock::read_be32 ( next );
				next += 4;

			}

			if ( flags & 32 )
				usual.flags = stock::read_be32 ( next );

		} else if ( one.name == BOXES_NAME ( 't', 'f', 'd', 't' ) && head && to && one.size >= ( head [ 0 ] == 1 ? 12 : 8 ) )
			to->passed = head [ 0 ] == 1 ? static_cast < int64_t > ( stock::read_be64 ( head + 4 ) & 0x3fffffffffffffffull ) : stock::read_be32 ( head + 4 );
		else if ( one.name == BOXES_NAME ( 't', 'r', 'u', 'n' ) && to )
			boxes_run ( of, one, *to, usual );

	}

}

void films::boxes_run ( box_reading& of, const box& one, box_track& to, const box_run& usual ) {

	stock::list < uint8_t > table;

	boxes_table ( of, one, table );

	uint32_t flags = boxes_cell ( table, 0 ) & 0xffffffu;
	int64_t count = boxes_cell ( table, 4 );
	int64_t at = 8;
	int64_t place = usual.at;
	uint32_t first = usual.flags;
	int64_t step = ( flags & 0x100 ? 4 : 0 ) + ( flags & 0x200 ? 4 : 0 ) + ( flags & 0x400 ? 4 : 0 ) + ( flags & 0x800 ? 4 : 0 );

	if ( flags & 1 ) {

		place += static_cast < int32_t > ( boxes_cell ( table, at ) );
		at += 4;

	}

	if ( flags & 4 ) {

		first = boxes_cell ( table, at );
		at += 4;

	}

	count = stock::min < int64_t > ( count, step > 0 ? ( table.count ( ) - at ) / step : FILM_PACKETS_MOST );

	for ( int64_t i = 0; i < count && place >= 0 && place < of.from.size; i++ ) {

		uint32_t time = usual.time;
		uint32_t size = usual.size;
		uint32_t said = i == 0 ? first : usual.flags;
		int64_t shift = 0;

		if ( flags & 0x100 ) {

			time = boxes_cell ( table, at );
			at += 4;

		}

		if ( flags & 0x200 ) {

			size = boxes_cell ( table, at );
			at += 4;

		}

		if ( flags & 0x400 ) {

			said = boxes_cell ( table, at );
			at += 4;

		}

		if ( flags & 0x800 ) {

			shift = static_cast < int32_t > ( boxes_cell ( table, at ) );
			at += 4;

		}

		if ( size == 0 && step == 0 )
			return;

		boxes_add ( to, place, size, to.passed + shift, ( said & 0x10000 ) == 0 );
		place += size;
		to.passed += time;

	}

}

bool films::boxes_open ( box_reading& of, const sound::supply& from, track_set& out, stock::text& why ) {

	box one;
	int64_t at = 0;

	of.out = &out;

	if ( !packets_window ( of.from, from ) ) {

		why = stock::text ( "it cannot be read" );
		return false;

	}

	while ( of.tracks.empty ( ) && boxes_next ( of.from, at, of.from.size, one ) )
		if ( one.name == BOXES_NAME ( 'm', 'o', 'o', 'v' ) )
			boxes_take ( of, one, nullptr, 0 );

	if ( of.tracks.empty ( ) ) {

		why = stock::text ( "its table of contents is missing; it may not have been finished" );
		return false;

	}

	for ( box_track& each : of.tracks ) {

		if ( each.made.codec == track_codec::OPUS && each.scale > 0.0 && each.ahead > 0 && static_cast < double > ( each.ahead ) / each.scale < FILM_PACKETS_TIME_MOST ) {

			each.made.delay = static_cast < int64_t > ( static_cast < double > ( each.ahead ) / each.scale * 1.0e9 );
			each.ahead = 0;

		}

		boxes_samples ( each );
		out.tracks.push ( each.made );
		each.made.packets.clear ( );

	}

	out.length = of.length;
	of.done = !of.split;

	return true;

}

void films::boxes_grow ( box_reading& of, int64_t until ) {

	while ( of.at < until && !of.done ) {

		box one;
		box part;

		of.fragment = of.at;
		of.done = !boxes_next ( of.from, of.at, of.from.size, one );

		int64_t inside = one.at;

		while ( !of.done && one.name == BOXES_NAME ( 'm', 'o', 'o', 'f' ) && boxes_next ( of.from, inside, one.at + one.size, part ) )
			if ( part.name == BOXES_NAME ( 't', 'r', 'a', 'f' ) )
				boxes_fragment ( of, part );

	}

	of.done = of.done || of.at >= of.from.size;
	boxes_give ( of );

}

void films::boxes_give ( box_reading& of ) {

	for ( int32_t i = 0; i < of.tracks.count ( ); i++ ) {

		for ( const track_packet& one : of.tracks [ i ].made.packets )
			packets_add ( of.out->tracks [ i ], one );

		of.tracks [ i ].made.packets.clear ( );

	}

}