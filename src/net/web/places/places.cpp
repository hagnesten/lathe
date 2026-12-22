#include "net/web/places/places.h"
#include "stock/strings/writer/writer.h"
#include "os/network/addresses/addresses.h"
#include "os/network/naming/naming.h"

bool net::place_read ( const stock::text& address, place& out ) {

	const char* schemes [ 4 ] = { "http://", "https://", "ws://", "wss://" };
	int32_t scheme = 0;

	if ( address.size ( ) > PLACES_ADDRESS_MOST )
		return false;

	for ( int32_t i = 0; i < address.size ( ); i++ )
		if ( address [ i ] <= ' ' || address [ i ] > '~' )
			return false;

	while ( scheme < 4 && !stock::equal_folded ( address.part ( 0, stock::length ( schemes [ scheme ] ) ).get ( ), schemes [ scheme ] ) )
		scheme++;

	if ( scheme == 4 )
		return false;

	int32_t from = stock::length ( schemes [ scheme ] );
	int32_t until = from;

	while ( until < address.size ( ) && address [ until ] != '/' && address [ until ] != '?' && address [ until ] != '#' )
		until++;

	int32_t mark = address.find ( "#", until );
	stock::text path = address.part ( until, ( mark < 0 ? address.size ( ) : mark ) - until );
	place made;

	made.secure = scheme == 1 || scheme == 3;
	made.socket = scheme >= 2;
	made.port = made.secure ? 443 : 80;
	made.path = path.starts ( "/" ) ? path : stock::writer ( ).add ( "/" ).add ( path ).take ( );

	if ( !place_door ( address.part ( from, until - from ), made ) )
		return false;

	out = made;

	return true;

}

bool net::place_door ( const stock::text& from, place& out ) {

	int32_t close = from.starts ( "[" ) ? from.find ( "]" ) : -1;
	int32_t colon = from.find ( ":", close < 0 ? 0 : close );
	os::net_address plain;

	if ( from.starts ( "[" ) && ( close < 0 || ( colon != close + 1 && close + 1 != from.size ( ) ) ) )
		return false;

	out.host = close < 0 ? from.part ( 0, colon < 0 ? from.size ( ) : colon ) : from.part ( 1, close - 1 );

	if ( colon >= 0 && ( !os::address_parse_port ( from.get ( ) + colon + 1, from.size ( ) - colon - 1, out.port ) || out.port == 0 ) )
		return false;

	if ( close >= 0 )
		return os::address_parse ( out.host.get ( ), plain ) && plain.family == os::address_family::V6;

	return os::naming_allows ( out.host );

}

bool net::place_onward ( const place& from, const stock::text& to, place& out ) {

	stock::writer whole;

	if ( to.find ( "://" ) >= 0 )
		return place_read ( to, out );

	whole.add ( from.secure ? "https:" : "http:" );

	if ( to.starts ( "//" ) )
		return place_read ( whole.add ( to ).take ( ), out );

	int32_t question = from.path.find ( "?" );
	stock::text folder = from.path.part ( 0, question < 0 ? from.path.size ( ) : question );

	whole.add ( "//" ).add ( place_called ( from ) );

	if ( to.starts ( "?" ) )
		whole.add ( folder );
	else if ( !to.starts ( "/" ) )
		whole.add ( folder.part ( 0, folder.find_last ( '/' ) + 1 ) );

	return place_read ( whole.add ( to ).take ( ), out );

}

stock::text net::place_called ( const place& of ) {

	stock::writer name;
	bool bare = of.host.find ( ":" ) < 0;

	name.add ( bare ? "" : "[" ).add ( of.host ).add ( bare ? "" : "]" );

	if ( of.port != ( of.secure ? 443 : 80 ) )
		name.add ( ":" ).number ( of.port );

	return name.take ( );

}

bool net::place_same_door ( const place& a, const place& b ) {

	return a.secure == b.secure && a.port == b.port && stock::equal_folded ( a.host.get ( ), b.host.get ( ) );

}