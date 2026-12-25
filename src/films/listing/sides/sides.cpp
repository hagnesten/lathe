#include "films/listing/sides/sides.h"
#include "films/files/packets/packets.h"
#include "net/web/places/places.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

stock::text films::listing_plain ( const stock::text& path ) {

	stock::list < stock::text > parts;
	stock::writer made;
	int32_t question = path.find ( "?" );
	int32_t end = question < 0 ? path.size ( ) : question;
	int32_t at = 1;

	while ( at <= end ) {

		int32_t next = path.find ( "/", at );

		next = next < 0 || next > end ? end : next;

		stock::text part = path.part ( at, next - at );
		bool last = next == end;

		if ( part == ".." && !parts.empty ( ) )
			parts.pop ( );

		if ( part != "." && part != ".." )
			parts.push ( part );
		else if ( last )
			parts.push ( stock::text ( ) );

		at = next + 1;

	}

	for ( const stock::text& part : parts )
		made.add ( "/" ).add ( part );

	if ( parts.empty ( ) )
		made.add ( "/" );

	return made.add ( path.part ( end, path.size ( ) - end ) ).take ( );

}

bool films::listing_join ( const stock::text& base, const stock::text& to, stock::text& out ) {

	net::place from;
	net::place made;

	if ( !net::place_read ( base, from ) || !net::place_onward ( from, to, made ) || made.socket )
		return false;

	out = stock::writer ( ).add ( made.secure ? "https://" : "http://" ).add ( net::place_called ( made ) ).add ( listing_plain ( made.path ) ).take ( );

	return true;

}

bool films::listing_range ( const stock::text& from, int64_t& at, int64_t& size ) {

	int32_t line = from.find ( "-" );
	int64_t end = 0;

	if ( line < 1 || !stock::scan_number ( from.get ( ), line, at ).fine || !stock::scan_number ( from.get ( ) + line + 1, from.size ( ) - line - 1, end ).fine || at < 0 || end < at || end - at >= LISTING_PIECE_MOST )
		return false;

	size = end - at + 1;

	return true;

}

bool films::listing_known ( const stock::text& codecs, bool picture ) {

	const char* const seen [ 10 ] = { "vp08", "vp8", "vp09", "vp9", "av01", "av1", "avc1", "avc3", "hvc1", "hev1" };
	const char* const heard [ 1 ] = { "vorbis" };

	if ( codecs.empty ( ) )
		return true;

	for ( int32_t i = 0; i < ( picture ? 10 : 1 ); i++ )
		if ( stock::contains_folded ( codecs.get ( ), picture ? seen [ i ] : heard [ i ] ) )
			return true;

	return false;

}

stock::text films::listing_unread ( const listing& of ) {

	const char* const names [ 4 ] = { "avc", "hvc", "hev", "mp4v" };
	bool locked = false;

	for ( const listing_side& each : of.sides )
		locked = locked || ( each.picture && each.locked );

	if ( locked )
		return stock::text ( "its pictures are locked or packed, which Lathe does not open" );

	for ( const listing_side& each : of.sides ) {

		const char* name = each.codecs.get ( );

		for ( const char* one : names )
			name = each.codecs.find ( one ) >= 0 ? one : name;

		if ( each.picture )
			return stock::writer ( ).add ( "its pictures are kept as " ).add ( packets_known ( name ) ).add ( "; " FILM_PACKETS_READ ).take ( );

	}

	return stock::text ( "it has no pictures" );

}

int32_t films::listing_largest ( const listing& of, int32_t like ) {

	int32_t best = like;

	for ( int32_t i = 0; i < of.sides.count ( ); i++ ) {

		const listing_side& each = of.sides [ i ];
		bool fits = each.picture && !each.locked && listing_known ( each.codecs, true ) && ( like < 0 || each.family == of.sides [ like ].family );

		if ( fits && ( best < 0 || each.height > of.sides [ best ].height || ( each.height == of.sides [ best ].height && each.rate > of.sides [ best ].rate ) ) )
			best = i;

	}

	return best;

}

int32_t films::listing_picture ( const listing& of, double speed, int32_t now ) {

	int32_t best = -1;
	int32_t least = -1;
	int32_t like = now < 0 ? listing_largest ( of, -1 ) : now;

	for ( int32_t i = 0; i < of.sides.count ( ) && like >= 0; i++ ) {

		const listing_side& each = of.sides [ i ];

		if ( !each.picture || each.locked || !listing_known ( each.codecs, true ) || each.family != of.sides [ like ].family )
			continue;

		bool climbs = now >= 0 && each.rate > of.sides [ now ].rate;
		bool fits = static_cast < double > ( each.rate ) <= speed * ( climbs ? 0.6 : 0.8 );

		if ( least < 0 || each.rate < of.sides [ least ].rate )
			least = i;

		if ( fits && ( best < 0 || each.rate > of.sides [ best ].rate ) )
			best = i;

	}

	return best < 0 ? least : best;

}

int32_t films::listing_heard ( const listing& of, int32_t picture ) {

	const stock::text& wanted = of.sides [ picture ].sound;
	int32_t best = -1;

	for ( int32_t i = 0; i < of.sides.count ( ); i++ ) {

		const listing_side& each = of.sides [ i ];
		int32_t worth = ( listing_known ( each.codecs, false ) ? 4 : 0 ) + ( each.usual ? 2 : 0 );

		if ( !each.heard || each.picture || each.locked || ( !wanted.empty ( ) && each.sound != wanted ) )
			continue;

		if ( best < 0 || worth > ( listing_known ( of.sides [ best ].codecs, false ) ? 4 : 0 ) + ( of.sides [ best ].usual ? 2 : 0 ) )
			best = i;

	}

	return best >= 0 ? best : of.sides [ picture ].heard ? picture : -1;

}

int32_t films::listing_at ( const listing_side& of, double time ) {

	int32_t low = 0;
	int32_t high = of.pieces.count ( );

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( of.pieces [ half ].start <= time )
			low = half;
		else
			high = half;

	}

	return low;

}