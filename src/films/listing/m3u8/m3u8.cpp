#include "films/listing/m3u8/m3u8.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"

bool films::m3u8_is ( const char* letters, int32_t size ) {

	return stock::text ( letters, stock::min ( size, 16 ) ).find ( M3U8_MARK ) >= 0;

}

bool films::m3u8_line ( const char* letters, int32_t size, int32_t& at, stock::text& out ) {

	while ( at < size ) {

		int32_t from = at;

		while ( at < size && letters [ at ] != '\n' && letters [ at ] != '\r' )
			at++;

		int32_t until = at++;

		while ( from < until && static_cast < uint8_t > ( letters [ from ] ) <= ' ' )
			from++;

		while ( until > from && static_cast < uint8_t > ( letters [ until - 1 ] ) <= ' ' )
			until--;

		if ( until == from )
			continue;

		out = stock::text ( letters + from, until - from );

		return true;

	}

	return false;

}

bool films::m3u8_value ( const stock::text& line, const char* name, stock::text& out ) {

	int32_t at = line.find ( ":" ) + 1;

	while ( at > 0 && at < line.size ( ) ) {

		int32_t equal = line.find ( "=", at );

		if ( equal < 0 )
			return false;

		stock::text called = line.part ( at, equal - at );
		bool quoted = equal + 1 < line.size ( ) && line [ equal + 1 ] == '"';
		int32_t from = equal + ( quoted ? 2 : 1 );
		int32_t until = line.find ( quoted ? "\"" : ",", from );

		until = until < 0 ? line.size ( ) : until;

		while ( called.starts ( " " ) )
			called = called.part ( 1, called.size ( ) - 1 );

		if ( called == name ) {

			out = line.part ( from, until - from );

			return true;

		}

		at = quoted ? line.find ( ",", until ) + 1 : until + 1;

	}

	return false;

}

int64_t films::m3u8_whole ( const stock::text& line, const char* name ) {

	stock::text value;
	int64_t made = 0;

	return m3u8_value ( line, name, value ) && stock::scan_number ( value.get ( ), value.size ( ), made ).fine && made > 0 ? made : 0;

}

bool films::m3u8_part ( const stock::text& from, int64_t& at, int64_t& size ) {

	int32_t mark = from.find ( "@" );
	int32_t end = mark < 0 ? from.size ( ) : mark;

	if ( !stock::scan_number ( from.get ( ), end, size ).fine || size <= 0 || size > LISTING_PIECE_MOST )
		return false;

	return mark < 0 || ( stock::scan_number ( from.get ( ) + mark + 1, from.size ( ) - mark - 1, at ).fine && at >= 0 );

}

bool films::m3u8_stream ( const stock::text& line, listing_side& to ) {

	stock::text value;

	to.rate = m3u8_whole ( line, "BANDWIDTH" );
	to.picture = true;
	to.heard = true;
	m3u8_value ( line, "CODECS", to.codecs );
	m3u8_value ( line, "AUDIO", to.sound );

	if ( m3u8_value ( line, "RESOLUTION", value ) ) {

		int32_t cross = value.find ( "x" );

		if ( cross < 1 || !stock::scan_number ( value.get ( ), cross, to.width ).fine || !stock::scan_number ( value.get ( ) + cross + 1, value.size ( ) - cross - 1, to.height ).fine || to.width < 1 || to.height < 1 )
			return false;

	}

	for ( int32_t at = 0; at >= 0 && at < to.codecs.size ( ) && to.family.empty ( ); ) {

		int32_t comma = to.codecs.find ( ",", at );
		int32_t until = comma < 0 ? to.codecs.size ( ) : comma;

		while ( at < until && to.codecs [ at ] == ' ' )
			at++;

		stock::text one = to.codecs.part ( at, stock::min ( until - at, 4 ) );

		if ( listing_known ( one, true ) )
			to.family = one;

		at = comma < 0 ? -1 : comma + 1;

	}

	return to.width > 0 || to.codecs.empty ( ) || listing_known ( to.codecs, true ) || to.codecs.find ( "avc" ) >= 0 || to.codecs.find ( "hvc" ) >= 0 || to.codecs.find ( "hev" ) >= 0;

}

void films::m3u8_sound ( const stock::text& line, const stock::text& base, listing& out ) {

	stock::text kind;
	stock::text where;
	stock::text usual;
	listing_side made;

	if ( !m3u8_value ( line, "TYPE", kind ) || kind != "AUDIO" || !m3u8_value ( line, "URI", where ) || !listing_join ( base, where, made.list ) )
		return;

	made.heard = true;
	made.usual = m3u8_value ( line, "DEFAULT", usual ) && usual == "YES";
	m3u8_value ( line, "GROUP-ID", made.sound );
	out.sides.push ( made );

}

bool films::m3u8_read ( const char* letters, int32_t size, const stock::text& base, listing& out, stock::text& why ) {

	int32_t at = 0;
	bool streams = false;
	bool waits = false;
	stock::text line;
	listing_side one;

	while ( m3u8_line ( letters, size, at, line ) && out.sides.count ( ) < LISTING_SIDES_MOST ) {

		if ( line.starts ( "#EXT-X-STREAM-INF:" ) ) {

			one = listing_side ( );
			waits = m3u8_stream ( line, one );
			streams = true;

		} else if ( line.starts ( "#EXT-X-MEDIA:" ) )
			m3u8_sound ( line, base, out );
		else if ( !line.starts ( "#" ) && waits ) {

			waits = false;

			if ( listing_join ( base, line, one.list ) )
				out.sides.push ( one );

		}

	}

	if ( streams )
		return true;

	one = listing_side ( );
	one.picture = true;
	one.heard = true;
	out.sides.clear ( );

	if ( !m3u8_pieces ( letters, size, base, one, why ) )
		return false;

	out.sides.push ( one );

	return true;

}

bool films::m3u8_pieces ( const char* letters, int32_t size, const stock::text& base, listing_side& to, stock::text& why ) {

	int32_t at = 0;
	int32_t head = -1;
	int32_t group = 0;
	int64_t next = 0;
	double start = 0.0;
	bool ends = false;
	stock::text line;
	stock::text value;
	listing_piece one;

	while ( m3u8_line ( letters, size, at, line ) ) {

		if ( line.starts ( "#EXTINF:" ) ) {

			int32_t comma = line.find ( "," );

			if ( !stock::scan_real ( line.get ( ) + 8, ( comma < 0 ? line.size ( ) : comma ) - 8, one.length ).fine || !( one.length >= 0.0 ) || !( one.length < LISTING_TIME_MOST ) ) {

				why = stock::text ( "its list says a length that makes no sense" );
				return false;

			}

		} else if ( line.starts ( "#EXT-X-BYTERANGE:" ) ) {

			one.from = -1;

			if ( !m3u8_part ( line.part ( 17, line.size ( ) - 17 ), one.from, one.size ) ) {

				why = stock::text ( "its list says a part that makes no sense" );
				return false;

			}

		} else if ( line.starts ( "#EXT-X-MAP:" ) ) {

			listing_piece first;

			if ( !m3u8_value ( line, "URI", value ) || !listing_join ( base, value, first.address ) || ( m3u8_value ( line, "BYTERANGE", value ) && !m3u8_part ( value, first.from, first.size ) ) ) {

				why = stock::text ( "its list names no beginning that can be read" );
				return false;

			}

			head = to.heads.count ( );
			to.heads.push ( first );

		} else if ( line.starts ( "#EXT-X-KEY:" ) ) {

			if ( m3u8_value ( line, "METHOD", value ) && value != "NONE" ) {

				to.locked = true;
				why = stock::text ( "its parts are locked, which Lathe does not open" );

				return false;

			}

		} else if ( line == "#EXT-X-DISCONTINUITY" )
			group += to.pieces.empty ( ) ? 0 : 1;
		else if ( line == "#EXT-X-ENDLIST" || ( line.starts ( "#EXT-X-PLAYLIST-TYPE:" ) && line.ends ( "VOD" ) ) )
			ends = true;
		else if ( !line.starts ( "#" ) ) {

			if ( to.pieces.count ( ) >= LISTING_PIECES_MOST || start > LISTING_TIME_MOST || !listing_join ( base, line, one.address ) ) {

				why = stock::text ( "its list names a part that cannot be read" );
				return false;

			}

			bool follows = !to.pieces.empty ( ) && to.pieces.back ( ).address == one.address;

			one.from = one.from >= 0 ? one.from : follows ? next : 0;
			one.head = head;
			one.group = group;
			one.start = start;
			start += one.length;
			next = one.from + stock::max < int64_t > ( one.size, 0 );
			to.pieces.push ( one );
			one = listing_piece ( );

		}

	}

	to.groups = group + 1;
	to.length = start;

	if ( to.pieces.empty ( ) || !( start > 0.0 ) )
		why = stock::text ( "its list names no parts" );
	else if ( !ends )
		why = stock::text ( "it is a live stream, and Lathe plays only films that have an end" );

	return ends && !to.pieces.empty ( ) && start > 0.0;

}