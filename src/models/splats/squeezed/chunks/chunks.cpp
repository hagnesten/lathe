#include "models/splats/squeezed/chunks/chunks.h"
#include "jobs/crew/crew.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/threading/atomic/atomic.h"

bool models::squeezed_head ( squeezed_cloud& state, stock::text& why ) {

	int64_t at = stock::read_le16 ( state.bytes + 94 );
	uint32_t notes = stock::read_le32 ( state.bytes + 100 );
	const uint8_t* head = nullptr;
	int32_t length = 0;
	int32_t total = 0;

	for ( uint32_t i = 0; i < notes && !head && at + SQUEEZED_NOTE <= state.start; i++ ) {

		const uint8_t* note = state.bytes + at;

		length = stock::read_le16 ( note + 20 );
		head = stock::bytes_equal ( note + 2, "laszip encoded", 14 ) && stock::read_le16 ( note + 18 ) == SQUEEZED_NOTE_ID ? note + SQUEEZED_NOTE : nullptr;
		at += SQUEEZED_NOTE + length;

	}

	int32_t parts = head && at <= state.start && length >= SQUEEZED_HEAD ? stock::read_le16 ( head + 32 ) : 0;

	if ( parts < 1 || parts > SQUEEZED_PARTS_MOST || SQUEEZED_HEAD + parts * 6 > length ) {

		why = stock::text ( "the notes about its squeezing do not read" );

		return false;

	}

	state.way = stock::read_le16 ( head );
	state.chunk = state.way == SQUEEZED_WHOLE ? 0 : stock::read_le32 ( head + 12 );

	bool known = state.way >= SQUEEZED_WHOLE && state.way <= SQUEEZED_LAYERED && ( state.way == SQUEEZED_WHOLE || state.chunk > 0 );
	int32_t version = state.way == SQUEEZED_LAYERED ? 3 : 2;

	for ( int32_t i = 0; i < parts; i++ ) {

		const uint8_t* at_part = head + SQUEEZED_HEAD + i * 6;
		squeezed_part one { static_cast < squeezed_kind > ( stock::read_le16 ( at_part ) ), stock::read_le16 ( at_part + 2 ) };
		int32_t told = stock::read_le16 ( at_part + 4 );
		int32_t size = one.size;

		switch ( one.kind ) {

			case squeezed_kind::POINT: size = OLDER_POINT; break;
			case squeezed_kind::TIME: size = OLDER_TIME; break;
			case squeezed_kind::COLOR: case squeezed_kind::LONG_COLOR: size = OLDER_COLOR; break;
			case squeezed_kind::LONG_COLOR_NEAR: size = OLDER_COLOR + 2; break;
			case squeezed_kind::WAVE: case squeezed_kind::LONG_WAVE: size = OLDER_WAVE; break;
			case squeezed_kind::LONG_POINT: size = NEWER_POINT; break;
			case squeezed_kind::BYTES: case squeezed_kind::LONG_BYTES: break;
			default: known = false;

		}

		state.mended = told == 4;

		bool fresh = told == version || ( version == 3 && told == 4 ) || ( one.kind == squeezed_kind::WAVE && told == 1 );

		known = known && fresh && size == one.size && ( one.kind >= squeezed_kind::LONG_POINT ) == ( version == 3 ) && ( i == 0 ) == ( one.kind == squeezed_kind::POINT || one.kind == squeezed_kind::LONG_POINT );
		total += one.size;
		state.parts.push ( one );

	}

	if ( known && total == state.length )
		return true;

	why = stock::text ( known ? "the notes about its squeezing do not match its points" : "it is squeezed in a way of LASzip that Lathe does not know; save it as LAS" );

	return false;

}

bool models::squeezed_table ( squeezed_cloud& state ) {

	int64_t body = state.start + 8;

	if ( body > state.size )
		return false;

	uint64_t place = stock::read_le64 ( state.bytes + state.start );

	if ( place == ~0ull && state.size - 8 > body )
		place = stock::read_le64 ( state.bytes + state.size - 8 );

	if ( place < static_cast < uint64_t > ( body ) || place > static_cast < uint64_t > ( state.size - 8 ) )
		return false;

	const uint8_t* table = state.bytes + place;
	uint32_t count = stock::read_le32 ( table + 4 );
	bool varied = state.chunk == SQUEEZED_VARIED;
	squeezed_stream from;
	squeezed_number number;
	squeezed_chunk one;
	int32_t points = 0;
	int32_t length = 0;

	if ( count > ( place - static_cast < uint64_t > ( body ) ) / static_cast < uint32_t > ( state.length ) )
		return false;

	one.from = body;
	number.start ( 32, 2 );
	from.start ( table + 8, state.bytes + state.size );

	for ( uint32_t i = 0; i < count && one.first < state.count; i++ ) {

		points = varied ? number.next ( from, points, 0 ) : 0;
		length = number.next ( from, length, 1 );
		one.count = stock::min ( varied ? static_cast < int64_t > ( static_cast < uint32_t > ( points ) ) : static_cast < int64_t > ( state.chunk ), state.count - one.first );

		if ( from.cut || one.from + static_cast < uint32_t > ( length ) > static_cast < int64_t > ( place ) )
			return false;

		if ( one.count > 0 )
			state.chunks.push ( one );

		one.first += one.count;
		one.from += static_cast < uint32_t > ( length );

	}

	return one.first == state.count;

}

void models::squeezed_keep ( squeezed_cloud& state, int64_t index, const int32_t* place, int32_t bright, bool withheld, const uint16_t* color ) {

	if ( index % state.step != 0 )
		return;

	uint8_t* dot = state.dots.data ( ) + index / state.step * SQUEEZED_DOT;

	for ( int32_t c = 0; c < 3; c++ ) {

		stock::write_le32 ( dot + c * 4, static_cast < uint32_t > ( place [ c ] ) );
		stock::write_le16 ( dot + 20 + c * 2, color ? color [ c ] : 0 );

	}

	stock::write_le16 ( dot + 12, static_cast < uint16_t > ( bright ) );
	dot [ 15 ] = withheld ? 128 : 0;

}

int64_t models::squeezed_older ( squeezed_cloud& state, const squeezed_chunk& chunk ) {

	const uint8_t* at = state.bytes + chunk.from;
	older_point point;
	older_time time;
	older_color color;
	older_wave wave;
	stock::list < squeezed_model > rest;
	squeezed_stream from;
	bool colored = false;

	if ( state.size - chunk.from < state.length )
		return -1;

	for ( const squeezed_part& one : state.parts ) {

		switch ( one.kind ) {

			case squeezed_kind::POINT: point.start ( at ); break;
			case squeezed_kind::TIME: time.start ( at ); break;
			case squeezed_kind::COLOR: color.start ( at ); colored = true; break;
			case squeezed_kind::WAVE: wave.start ( at ); break;
			default: rest.resize ( rest.count ( ) + one.size ); break;

		}

		at += one.size;

	}

	squeezed_keep ( state, chunk.first, point.place, stock::read_le16 ( state.bytes + chunk.from + 12 ), ( point.last [ 15 ] & 128 ) != 0, colored ? color.last : nullptr );

	if ( chunk.count < 2 && chunk.first + 1 == state.count )
		return at - state.bytes;

	from.start ( at, state.bytes + state.size );

	for ( int64_t i = 1; i < chunk.count && !from.cut; i++ ) {

		int32_t loose = 0;

		for ( const squeezed_part& one : state.parts ) {

			switch ( one.kind ) {

				case squeezed_kind::POINT: point.next ( from ); break;
				case squeezed_kind::TIME: time.next ( from ); break;
				case squeezed_kind::COLOR: color.next ( from, color.last ); break;
				case squeezed_kind::WAVE: wave.next ( from ); break;

				default:

					for ( int32_t k = 0; k < one.size; k++ )
						from.symbol ( rest [ loose++ ], 256 );

			}

		}

		squeezed_keep ( state, chunk.first + i, point.place, stock::read_le16 ( point.last + 12 ), ( point.last [ 15 ] & 128 ) != 0, colored ? color.last : nullptr );

	}

	return from.cut ? -1 : from.at - state.bytes;

}

int64_t models::squeezed_newer ( squeezed_cloud& state, const squeezed_chunk& chunk ) {

	const uint8_t* at = state.bytes + chunk.from;
	newer_point point;
	newer_color color;
	bool colored = false;
	int32_t color_layer = -1;
	int32_t layers = 0;

	point.mended = state.mended;
	color.mended = state.mended;

	if ( state.size - chunk.from < state.length + 4 )
		return -1;

	for ( const squeezed_part& one : state.parts ) {

		if ( one.kind == squeezed_kind::LONG_POINT ) {

			point.start ( at );
			layers += NEWER_LAYERS;

		} else if ( one.kind == squeezed_kind::LONG_COLOR || one.kind == squeezed_kind::LONG_COLOR_NEAR ) {

			color.start ( at, point.passed );
			colored = true;
			color_layer = layers;
			layers += one.kind == squeezed_kind::LONG_COLOR ? 1 : 2;

		} else {

			layers += one.kind == squeezed_kind::LONG_WAVE ? 1 : one.size;

		}

		at += one.size;

	}

	const newer_channel& first = point.channels [ point.now ];

	squeezed_keep ( state, chunk.first, first.place, first.bright, ( first.flags & 4 ) != 0, colored ? color.channels [ color.shown ].last : nullptr );

	if ( state.bytes + state.size - at < 4 + layers * 4 )
		return -1;

	const uint8_t* sizes = at + 4;
	const uint8_t* body = sizes + layers * 4;

	for ( int32_t i = 0; i < layers; i++ ) {

		int64_t length = stock::read_le32 ( sizes + i * 4 );

		if ( length > state.bytes + state.size - body )
			return -1;

		squeezed_stream* to = i < NEWER_LAYERS ? &point.layers [ i ] : i == color_layer ? &color.layer : nullptr;

		if ( to && length > 0 )
			to->start ( body, body + length );

		body += length;

	}

	if ( !point.layers [ 0 ].at && chunk.count > 1 )
		return -1;

	for ( int64_t i = 1; i < chunk.count; i++ ) {

		point.next ( );

		if ( colored )
			color.next ( point.passed );

		if ( point.layers [ 0 ].cut || point.layers [ 1 ].cut || point.layers [ 3 ].cut || point.layers [ 4 ].cut || color.layer.cut )
			return -1;

		const newer_channel& one = point.channels [ point.now ];

		squeezed_keep ( state, chunk.first + i, one.place, one.bright, ( one.flags & 4 ) != 0, colored ? color.channels [ color.shown ].last : nullptr );

	}

	return body - state.bytes;

}

int64_t models::squeezed_one ( squeezed_cloud& state, const squeezed_chunk& chunk ) {

	return state.way == SQUEEZED_LAYERED ? squeezed_newer ( state, chunk ) : squeezed_older ( state, chunk );

}

bool models::squeezed_open ( squeezed_cloud& state, stock::text& why ) {

	if ( !squeezed_head ( state, why ) )
		return false;

	why = stock::text ( "the squeezed points are damaged or cut short" );

	if ( state.count / SQUEEZED_POINTS_A_BYTE > state.size )
		return false;

	int64_t kept = ( state.count + state.step - 1 ) / state.step;

	state.dots.fill ( static_cast < int32_t > ( kept * SQUEEZED_DOT ), 0 );

	if ( state.way != SQUEEZED_WHOLE && squeezed_table ( state ) ) {

		stock::atomic < int32_t > failed;
		jobs::pool* crew = jobs::crew_hold ( );

		if ( crew ) {

			jobs::parallel_for ( *crew, state.chunks.count ( ), 1, [ & ] ( const jobs::piece& part ) {

				if ( failed.load ( ) == 0 && squeezed_one ( state, state.chunks [ static_cast < int32_t > ( part.begin ) ] ) < 0 )
					failed.store ( 1 );

			} );

			jobs::crew_release ( crew );

		} else {

			for ( int32_t i = 0; i < state.chunks.count ( ) && failed.load ( ) == 0; i++ )
				if ( squeezed_one ( state, state.chunks [ i ] ) < 0 )
					failed.store ( 1 );

		}

		return failed.load ( ) == 0;

	}

	squeezed_chunk one;

	one.from = state.start + ( state.way == SQUEEZED_WHOLE ? 0 : 8 );

	while ( one.first < state.count ) {

		int64_t most = state.way == SQUEEZED_WHOLE ? state.count : state.chunk;

		if ( state.chunk == SQUEEZED_VARIED && ( state.way != SQUEEZED_LAYERED || state.size - one.from < state.length + 4 ) )
			return false;

		if ( state.chunk == SQUEEZED_VARIED )
			most = stock::read_le32 ( state.bytes + one.from + state.length );

		one.count = stock::min ( most, state.count - one.first );

		if ( one.count < 1 )
			return false;

		one.from = squeezed_one ( state, one );

		if ( one.from < 0 )
			return false;

		one.first += one.count;

	}

	return true;

}