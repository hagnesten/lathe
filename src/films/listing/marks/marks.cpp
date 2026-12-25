#include "films/listing/marks/marks.h"
#include "films/files/boxes/boxes.h"
#include "films/files/matroska/matroska.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

os::file_error films::marks_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	const stock::list < uint8_t >& bytes = *static_cast < const stock::list < uint8_t >* > ( given );

	got = offset < 0 || offset >= bytes.count ( ) ? 0 : stock::min < int64_t > ( size, bytes.count ( ) - offset );

	if ( got > 0 )
		stock::bytes_copy ( into, bytes.data ( ) + offset, got );

	return os::file_error::NONE;

}

void films::marks_supply ( const stock::list < uint8_t >& bytes, sound::supply& to ) {

	to.close ( );
	to.owner = const_cast < stock::list < uint8_t >* > ( &bytes );
	to.reads = marks_supply_read;
	to.length = bytes.count ( );

}

bool films::marks_read ( const stock::list < uint8_t >& bytes, const stock::list < uint8_t >& head, const listing_piece& from, stock::list < listing_piece >& out ) {

	return bytes.count ( ) >= 4 && packets_big ( bytes.data ( ), 4 ) == MARKS_CUES ? marks_cues ( bytes, head, from, out ) : marks_boxes ( bytes, from, out );

}

bool films::marks_boxes ( const stock::list < uint8_t >& bytes, const listing_piece& from, stock::list < listing_piece >& out ) {

	sound::supply held;
	track_window window;
	int64_t at = 0;
	box one;

	marks_supply ( bytes, held );
	packets_window ( window, held );

	while ( one.name != BOXES_NAME ( 's', 'i', 'd', 'x' ) )
		if ( !boxes_next ( window, at, bytes.count ( ), one ) )
			return false;

	if ( one.size < 24 )
		return false;

	const uint8_t* table = bytes.data ( ) + one.at;
	bool wide = table [ 0 ] >= 1;
	double scale = stock::read_be32 ( table + 8 );
	int32_t step = wide ? 28 : 20;

	if ( !( scale > 0.0 ) || one.size < step + 4 )
		return false;

	uint64_t moment = wide ? stock::read_be64 ( table + 12 ) : stock::read_be32 ( table + 12 );
	uint64_t passed = wide ? stock::read_be64 ( table + 20 ) : stock::read_be32 ( table + 16 );
	int32_t count = stock::read_be16 ( table + step + 2 );
	int64_t place = from.from + at;

	if ( moment > static_cast < uint64_t > ( FILM_PACKETS_TIME_MOST * scale ) || passed > 0x4000000000000000ull || one.size < step + 4 + static_cast < int64_t > ( count ) * 12 )
		return false;

	place += static_cast < int64_t > ( passed );

	for ( int32_t i = 0; i < count && out.count ( ) < LISTING_PIECES_MOST; i++ ) {

		const uint8_t* cell = table + step + 4 + i * 12;
		uint32_t said = stock::read_be32 ( cell );
		uint32_t length = stock::read_be32 ( cell + 4 );
		listing_piece made = from;

		made.index = ( said >> 31 ) != 0;
		made.from = place;
		made.size = said & 0x7fffffffu;
		made.start = static_cast < double > ( moment ) / scale - from.base;
		made.length = length / scale;

		if ( made.size < 1 || made.size > LISTING_PIECE_MOST || place > 0x7000000000000000ll )
			return false;

		place += made.size;
		moment += length;
		out.push ( made );

	}

	return count > 0;

}

bool films::marks_cues ( const stock::list < uint8_t >& bytes, const stock::list < uint8_t >& head, const listing_piece& from, stock::list < listing_piece >& out ) {

	sound::supply held;
	sound::supply first;
	matroska_reading reading;
	track_window window;
	track_set set;
	matroska_part part;
	matroska_part one;
	int64_t zero = -1;
	int64_t at = 0;
	int32_t began = out.count ( );

	reading.out = &set;
	marks_supply ( head, first );
	marks_supply ( bytes, held );
	packets_window ( reading.from, first );
	packets_window ( window, held );

	while ( at < head.count ( ) && matroska_next ( reading.from, at, head.count ( ), part ) ) {

		if ( part.id == MATROSKA_SEGMENT )
			zero = part.at;

		if ( part.id == MATROSKA_INFO )
			matroska_info ( reading, part );

	}

	at = 0;

	if ( zero < 0 || !( reading.scale > 0.0 ) || !matroska_next ( window, at, bytes.count ( ), part ) || part.id != MARKS_CUES )
		return false;

	for ( int64_t cue = part.at; cue < part.at + part.size && matroska_next ( window, cue, part.at + part.size, one ) && out.count ( ) < LISTING_PIECES_MOST; ) {

		int64_t inside = one.at;
		int64_t end = one.at + one.size;
		int64_t place = -1;
		uint64_t moment = 0;
		listing_piece made = from;
		matroska_part cell;

		while ( one.id == MARKS_CUE && inside < end && matroska_next ( window, inside, end, cell ) ) {

			if ( cell.id == MARKS_CUE_TIME )
				moment = matroska_whole ( window, cell );

			int64_t deep = cell.at;
			matroska_part leaf;

			while ( cell.id == MARKS_CUE_PLACE && place < 0 && deep < cell.at + cell.size && matroska_next ( window, deep, cell.at + cell.size, leaf ) )
				if ( leaf.id == MARKS_CUE_CLUSTER )
					place = static_cast < int64_t > ( matroska_whole ( window, leaf ) & 0x3fffffffffffffffull );

		}

		if ( place < 0 )
			continue;

		made.index = false;
		made.from = zero + place;
		made.size = -1;
		made.start = static_cast < double > ( moment ) * reading.scale - from.base;

		if ( !( made.start < LISTING_TIME_MOST ) )
			return false;

		if ( out.count ( ) > began ) {

			listing_piece& before = out.back ( );

			if ( made.from <= before.from )
				continue;

			before.size = made.from - before.from;
			before.length = made.start - before.start;

			if ( before.size > LISTING_PIECE_MOST || !( before.length >= 0.0 ) )
				return false;

		}

		out.push ( made );

	}

	if ( out.count ( ) == began )
		return false;

	out.back ( ).length = stock::max ( from.start + from.length - out.back ( ).start, 0.0 );

	if ( from.from > out.back ( ).from )
		out.back ( ).size = stock::min < int64_t > ( from.from - out.back ( ).from, LISTING_PIECE_MOST );

	return true;

}