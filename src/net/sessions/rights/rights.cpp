#include "net/sessions/rights/rights.h"
#include "net/replication/messages/messages.h"
#include "stock/memory/bytes/bytes.h"

int32_t net::rights_find ( const rights_held& of, const char* name ) {

	for ( int32_t i = 0; i < of.names.count ( ); i++ )
		if ( of.names [ i ] == name )
			return i;

	return -1;

}

bool net::rights_has ( const rights_held& of, const char* name ) {

	return of.every || rights_find ( of, name ) >= 0;

}

bool net::rights_set ( rights_held& of, const char* name, bool on ) {

	int32_t at = rights_find ( of, name );
	int32_t size = stock::length ( name );

	if ( ( at >= 0 ) == on || size == 0 || size > RIGHTS_NAME_MOST || ( on && of.names.count ( ) == RIGHTS_MOST ) )
		return false;

	if ( on )
		of.names.push ( stock::text ( name ) );
	else
		of.names.remove ( at );

	return true;

}

void net::rights_write ( const rights_held& of, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_RIGHTS );
	out.flag ( of.every );
	out.varint ( static_cast < uint64_t > ( of.names.count ( ) ) );

	for ( const stock::text& one : of.names ) {

		out.varint ( static_cast < uint64_t > ( one.size ( ) ) );
		out.raw ( reinterpret_cast < const uint8_t* > ( one.get ( ) ), one.size ( ) );

	}

	out.finish ( );

}

bool net::rights_read ( stock::pack_reader& in, rights_held& out ) {

	if ( in.u8 ( ) != MESSAGES_RIGHTS )
		return false;

	rights_held made;

	made.every = in.flag ( );

	uint64_t count = in.varint ( );

	if ( in.failed || count > RIGHTS_MOST )
		return false;

	for ( uint64_t i = 0; i < count; i++ ) {

		uint8_t letters [ RIGHTS_NAME_MOST ] = { };
		uint64_t size = in.varint ( );

		if ( in.failed || size == 0 || size > RIGHTS_NAME_MOST || !in.raw ( letters, static_cast < int32_t > ( size ) ) )
			return false;

		made.names.push ( stock::text ( reinterpret_cast < const char* > ( letters ), static_cast < int32_t > ( size ) ) );

	}

	out = stock::move ( made );

	return true;

}