#include "stock/codecs/pressing/pressing.h"
#include "stock/codecs/varint/varint.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/bits/bits.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

void stock::press_block ( const uint8_t* from, int32_t size, list < uint8_t >& out ) {

	LATHE_CHECK ( size > 0 && size <= PRESS_BLOCK_MOST );

	match_finder finder;
	press_streams made;
	press_past past;
	int32_t at = 0;
	int32_t written = 0;

	finder.begin ( from, size, size, PRESS_LEAST, max ( size, PRESS_LEAST ) );

	while ( at < size ) {

		press_match best = press_find ( finder, past, at );

		if ( best.length == 0 ) {

			at += 1 + ( at - written ) / 128;
			finder.place ( min ( at, size ) );

			continue;

		}

		while ( best.length < PRESS_ENOUGH && at + 1 < size ) {

			press_match next = press_find ( finder, past, at + 1 );

			if ( next.gain <= best.gain + 5 )
				break;

			best = next;
			at++;

		}

		for ( int32_t i = written; i < at; i++ ) {

			made.plain.push ( from [ i ] );
			made.turned.push ( static_cast < uint8_t > ( from [ i ] - ( i >= past.distances [ 0 ] ? from [ i - past.distances [ 0 ] ] : 0 ) ) );

		}

		press_value ( static_cast < uint32_t > ( at - written ), made.runs, made.extra );
		press_value ( static_cast < uint32_t > ( best.length - PRESS_AGAIN_LEAST ), made.lengths, made.extra );
		press_value ( static_cast < uint32_t > ( best.place ), made.places, made.extra );
		press_turn ( past, best.place, best.distance );
		at += best.length;
		written = at;
		finder.place ( at );

	}

	for ( int32_t i = written; i < size; i++ ) {

		made.plain.push ( from [ i ] );
		made.turned.push ( static_cast < uint8_t > ( from [ i ] - ( i >= past.distances [ 0 ] ? from [ i - past.distances [ 0 ] ] : 0 ) ) );

	}

	list < uint8_t > plain;
	list < uint8_t > turned;

	press_stream ( made.plain, plain );
	press_stream ( made.turned, turned );

	bool turn = turned.count ( ) < plain.count ( );

	out.push ( turn ? 1 : 0 );
	out.add ( turn ? turned.data ( ) : plain.data ( ), turn ? turned.count ( ) : plain.count ( ) );
	press_stream ( made.runs, out );
	press_stream ( made.lengths, out );
	press_stream ( made.places, out );
	made.extra.finish ( );
	out.add ( made.extra.bytes.data ( ), made.extra.bytes.count ( ) );

}

stock::press_match stock::press_find ( match_finder& finder, const press_past& past, int32_t at ) {

	press_match best;
	int32_t limit = finder.size - at;
	int32_t distance = 0;

	for ( int32_t i = 0; i < PRESS_PAST; i++ ) {

		int32_t back = past.distances [ i ];
		int32_t length = back <= at ? finder.common ( at - back, at, limit ) : 0;
		int32_t gain = length * 6 - 3 - i;

		if ( length >= PRESS_AGAIN_LEAST && gain > best.gain )
			best = { length, back, i, gain };

	}

	int32_t length = finder.find ( at, distance, 0, PRESS_DEPTH, PRESS_ENOUGH );
	int32_t gain = length * 6 - 6 - bit_width ( static_cast < uint64_t > ( distance ) );

	if ( length > 0 && gain > best.gain )
		best = { length, distance, distance + PRESS_NEW_PLACE, gain };

	return best;

}

void stock::press_value ( uint32_t value, list < uint8_t >& codes, pack_writer& extra ) {

	if ( value < 16 ) {

		codes.push ( static_cast < uint8_t > ( value ) );

		return;

	}

	int32_t low = bit_width ( value ) - 3;

	codes.push ( static_cast < uint8_t > ( 16 + ( low - 2 ) * 4 + static_cast < int32_t > ( value >> low & 3 ) ) );
	extra.bits ( value, low );

}

uint32_t stock::press_value_read ( uint32_t code, pack_reader& extra ) {

	if ( code < 16 )
		return code;

	int32_t low = static_cast < int32_t > ( code - 16 ) / 4 + 2;

	return low > 18 ? PRESS_BLOCK_MOST * 2 : ( 4 + ( code & 3 ) ) << low | extra.bits ( low );

}

int32_t stock::press_turn ( press_past& past, int32_t place, int32_t distance ) {

	int32_t used = place < PRESS_PAST ? past.distances [ place ] : distance;

	for ( int32_t i = min ( place, PRESS_PAST - 1 ); i > 0; i-- )
		past.distances [ i ] = past.distances [ i - 1 ];

	past.distances [ 0 ] = used;

	return used;

}

void stock::press_stream ( const list < uint8_t >& bytes, list < uint8_t >& out ) {

	list < uint8_t > coded;

	rans_encode ( bytes.data ( ), bytes.count ( ), coded );
	varint_put ( out, static_cast < uint32_t > ( bytes.count ( ) ) );

	bool shorter = coded.count ( ) < bytes.count ( );

	out.push ( shorter ? PRESS_CODED : PRESS_PLAIN );
	out.add ( shorter ? coded.data ( ) : bytes.data ( ), shorter ? coded.count ( ) : bytes.count ( ) );

}

bool stock::press_stream_read ( const uint8_t*& at, const uint8_t* end, int32_t most, rans_slot* slots, list < uint8_t >& out ) {

	uint32_t count = 0;

	if ( !varint_take ( at, end, count ) || count > static_cast < uint32_t > ( most ) || at >= end )
		return false;

	uint32_t kind = *at++;

	out.resize ( static_cast < int32_t > ( count ) );

	if ( kind == PRESS_CODED )
		return rans_decode ( at, end, out.data ( ), out.count ( ), slots );

	if ( kind != PRESS_PLAIN || count > static_cast < uint64_t > ( end - at ) )
		return false;

	bytes_copy ( out.data ( ), at, count );
	at += count;

	return true;

}

bool stock::unpress_block ( const uint8_t* from, int32_t size, uint8_t* out, int32_t wanted, press_room& room ) {

	const uint8_t* at = from + 1;
	const uint8_t* end = from + size;
	int32_t matches = wanted / PRESS_AGAIN_LEAST;

	if ( size < 1 || wanted < 0 || wanted > PRESS_BLOCK_MOST || from [ 0 ] > 1 )
		return false;

	if ( !press_stream_read ( at, end, wanted, room.slots, room.plain ) || !press_stream_read ( at, end, matches, room.slots, room.runs ) || !press_stream_read ( at, end, matches, room.slots, room.lengths ) || !press_stream_read ( at, end, matches, room.slots, room.places ) )
		return false;

	if ( room.lengths.count ( ) != room.runs.count ( ) || room.places.count ( ) != room.runs.count ( ) )
		return false;

	pack_reader extra ( at, static_cast < int32_t > ( end - at ) );
	press_past past;
	const uint8_t* plain = room.plain.data ( );
	int32_t plain_left = room.plain.count ( );
	int32_t made = 0;
	bool turned = from [ 0 ] == 1;

	for ( int32_t i = 0; i <= room.runs.count ( ); i++ ) {

		bool last = i == room.runs.count ( );
		int32_t run = last ? plain_left : static_cast < int32_t > ( press_value_read ( room.runs [ i ], extra ) );

		if ( run > plain_left || run > wanted - made )
			return false;

		if ( turned )
			for ( int32_t k = made; k < made + run; k++ )
				out [ k ] = static_cast < uint8_t > ( plain [ k - made ] + ( k >= past.distances [ 0 ] ? out [ k - past.distances [ 0 ] ] : 0 ) );
		else
			bytes_copy ( out + made, plain, run );

		plain += run;
		plain_left -= run;
		made += run;

		if ( last )
			break;

		int32_t length = static_cast < int32_t > ( press_value_read ( room.lengths [ i ], extra ) ) + PRESS_AGAIN_LEAST;
		int32_t place = static_cast < int32_t > ( press_value_read ( room.places [ i ], extra ) );
		int32_t distance = press_turn ( past, place, place - PRESS_NEW_PLACE );

		if ( extra.failed || distance > made || length > wanted - made )
			return false;

		if ( distance >= 8 ) {

			int32_t k = 0;

			for ( ; k + 8 <= length; k += 8 )
				bytes_copy ( out + made + k, out + made + k - distance, 8 );

			for ( ; k < length; k++ )
				out [ made + k ] = out [ made + k - distance ];

		} else {

			for ( int32_t k = made; k < made + length; k++ )
				out [ k ] = out [ k - distance ];

		}

		made += length;

	}

	return made == wanted;

}

void stock::press_all ( const uint8_t* from, int64_t size, list < uint8_t >& out ) {

	for ( int64_t at = 0; at < size; at += PRESS_BLOCK_MOST ) {

		int32_t raw = static_cast < int32_t > ( min ( size - at, static_cast < int64_t > ( PRESS_BLOCK_MOST ) ) );
		int32_t head = out.count ( );

		out.resize ( head + 4 );
		press_block ( from + at, raw, out );

		int32_t packed = out.count ( ) - head - 4;
		bool stored = packed >= raw;

		if ( stored ) {

			out.cut ( head + 4 );
			out.add ( from + at, raw );

		}

		write_le32 ( out.data ( ) + head, stored ? static_cast < uint32_t > ( raw ) | PRESS_STORED : static_cast < uint32_t > ( packed ) );

	}

}

bool stock::unpress_all ( const uint8_t* from, int64_t size, int64_t wanted, list < uint8_t >& out ) {

	int64_t blocks = ( wanted + PRESS_BLOCK_MOST - 1 ) / PRESS_BLOCK_MOST;
	list < press_room > room;

	out.clear ( );

	if ( wanted < 0 || wanted > 0x7fffffff || size < blocks * 4 )
		return false;

	room.resize ( 1 );

	for ( int64_t left = wanted; left > 0; left -= PRESS_BLOCK_MOST ) {

		int32_t raw = static_cast < int32_t > ( min ( left, static_cast < int64_t > ( PRESS_BLOCK_MOST ) ) );

		if ( size < 4 )
			return false;

		uint32_t head = read_le32 ( from );
		int64_t packed = head & ~PRESS_STORED;
		bool stored = ( head & PRESS_STORED ) != 0;

		if ( packed > size - 4 || ( stored && packed != raw ) )
			return false;

		out.resize ( out.count ( ) + raw );

		uint8_t* to = out.data ( ) + out.count ( ) - raw;

		if ( stored )
			bytes_copy ( to, from + 4, raw );
		else if ( !unpress_block ( from + 4, static_cast < int32_t > ( packed ), to, raw, room [ 0 ] ) )
			return false;

		from += 4 + packed;
		size -= 4 + packed;

	}

	return size == 0;

}