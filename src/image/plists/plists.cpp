#include "image/plists/plists.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

uint64_t image::plist_reader::number ( int64_t at, int32_t bytes ) const {

	uint64_t made = 0;

	for ( int32_t i = 0; i < bytes && at >= 0 && at + bytes <= size; i++ )
		made = made << 8 | data [ at + i ];

	return made;

}

bool image::plist_reader::amount ( int64_t& at, int64_t& out ) const {

	out = data [ at++ ] & 15;

	if ( out < 15 )
		return true;

	if ( at >= size || data [ at ] >> 4 != 1 || ( data [ at ] & 15 ) > 3 )
		return false;

	int32_t bytes = 1 << ( data [ at ] & 15 );
	uint64_t made = number ( at + 1, bytes );

	at += 1 + bytes;
	out = static_cast < int64_t > ( made );

	return made <= static_cast < uint64_t > ( size );

}

bool image::plists_is ( const uint8_t* data, int64_t size ) {

	return data && size >= PLISTS_MARK && stock::bytes_equal ( data, "bplist", 6 );

}

void image::plists_letter ( plist_reader& from, uint32_t code ) {

	if ( code == '<' )
		from.out.add ( "&lt;" );
	else if ( code == '>' )
		from.out.add ( "&gt;" );
	else if ( code == '&' )
		from.out.add ( "&amp;" );
	else if ( code >= ' ' || code == '\t' || code == '\n' )
		from.out.code ( code );

}

bool image::plists_words ( plist_reader& from, int64_t at, int64_t length, bool wide ) {

	int64_t bytes = wide ? length * 2 : length;

	from.letters += bytes;

	if ( at > from.size || bytes > from.size - at || from.letters > PLISTS_LETTERS_MOST )
		return false;

	for ( int64_t i = 0; i < length; i++ ) {

		uint32_t code = wide ? static_cast < uint32_t > ( from.number ( at + i * 2, 2 ) ) : from.data [ at + i ];

		if ( wide && code >= 0xD800 && code < 0xDC00 && i + 1 < length ) {

			uint32_t second = static_cast < uint32_t > ( from.number ( at + i * 2 + 2, 2 ) );

			if ( second >= 0xDC00 && second < 0xE000 ) {

				code = 0x10000 + ( ( code - 0xD800 ) << 10 ) + ( second - 0xDC00 );
				i++;

			}

		}

		plists_letter ( from, code >= 0xD800 && code < 0xE000 ? 0xFFFD : code );

	}

	return true;

}

bool image::plists_group ( plist_reader& from, int64_t at, int64_t length, bool pairs, int32_t depth ) {

	int64_t each = pairs ? 2 : 1;

	if ( at > from.size || length > ( from.size - at ) / ( from.name_bytes * each ) )
		return false;

	from.out.add ( pairs ? "<dict>" : "<array>" );

	for ( int64_t i = 0; i < length; i++ )
		if ( ( pairs && !plists_thing ( from, from.number ( at + i * from.name_bytes, from.name_bytes ), depth + 1, true ) ) || !plists_thing ( from, from.number ( at + ( i + ( pairs ? length : 0 ) ) * from.name_bytes, from.name_bytes ), depth + 1, false ) )
			return false;

	from.out.add ( pairs ? "</dict>" : "</array>" );

	return true;

}

bool image::plists_thing ( plist_reader& from, uint64_t which, int32_t depth, bool named ) {

	if ( depth > PLISTS_DEPTH_MOST || ++from.things > PLISTS_THINGS_MOST || which >= static_cast < uint64_t > ( from.count ) )
		return false;

	uint64_t place = from.number ( from.places + static_cast < int64_t > ( which ) * from.place_bytes, from.place_bytes );

	if ( place < PLISTS_MARK || place >= static_cast < uint64_t > ( from.places ) )
		return false;

	int64_t at = static_cast < int64_t > ( place );
	int32_t kind = from.data [ at ] >> 4;
	int32_t less = from.data [ at ] & 15;
	int64_t length = 0;

	if ( kind == 5 || kind == 6 ) {

		if ( !from.amount ( at, length ) )
			return false;

		from.out.add ( named ? "<key>" : "<string>" );

		if ( !plists_words ( from, at, length, kind == 6 ) )
			return false;

		from.out.add ( named ? "</key>" : "</string>" );

		return true;

	}

	if ( named )
		return false;

	if ( kind == 10 || kind == 12 || kind == 13 )
		return from.amount ( at, length ) && plists_group ( from, at, length, kind == 13, depth );

	if ( kind == 1 && less <= 4 ) {

		int32_t bytes = stock::min ( 1 << less, 8 );

		from.out.add ( "<integer>" ).number ( static_cast < int64_t > ( from.number ( at + 1 + ( 1 << less ) - bytes, bytes ) ) ).add ( "</integer>" );

	} else if ( kind == 2 && less == 2 ) {

		from.out.add ( "<real>" ).real ( static_cast < double > ( __builtin_bit_cast ( float, static_cast < uint32_t > ( from.number ( at + 1, 4 ) ) ) ) ).add ( "</real>" );

	} else if ( kind == 2 && less == 3 ) {

		from.out.add ( "<real>" ).real ( __builtin_bit_cast ( double, from.number ( at + 1, 8 ) ) ).add ( "</real>" );

	} else if ( kind == 0 && ( less == 8 || less == 9 ) ) {

		from.out.add ( less == 9 ? "<true/>" : "<false/>" );

	} else {

		from.out.add ( "<string></string>" );

	}

	return true;

}

bool image::plists_write ( const uint8_t* data, int64_t size, stock::text& out ) {

	plist_reader from;
	int64_t end = size - PLISTS_END;

	if ( !plists_is ( data, size ) || end < PLISTS_MARK )
		return false;

	from.data = data;
	from.size = size;
	from.place_bytes = data [ end + 6 ];
	from.name_bytes = data [ end + 7 ];

	uint64_t count = from.number ( end + 8, 8 );
	uint64_t top = from.number ( end + 16, 8 );
	uint64_t places = from.number ( end + 24, 8 );

	if ( from.place_bytes < 1 || from.place_bytes > 8 || from.name_bytes < 1 || from.name_bytes > 8 || places < PLISTS_MARK || places > static_cast < uint64_t > ( end ) || count > ( static_cast < uint64_t > ( end ) - places ) / static_cast < uint64_t > ( from.place_bytes ) )
		return false;

	from.count = static_cast < int64_t > ( count );
	from.places = static_cast < int64_t > ( places );
	from.out.add ( "<plist version=\"1.0\">" );

	if ( !plists_thing ( from, top, 0, false ) )
		return false;

	out = from.out.add ( "</plist>" ).take ( );

	return true;

}