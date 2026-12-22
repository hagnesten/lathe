#include "net/sessions/heirs/heirs.h"
#include "net/replication/messages/messages.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"

net::heir_keeping::~heir_keeping ( ) {

	os::udp_close ( place );

}

bool net::heirs_copy_write ( const heir_copy& before, const heir_copy& now, stock::pack_writer& out ) {

	stock::pack_writer body;
	stock::list < uint8_t > packed;
	bool whole = before.tick < 0;

	if ( whole ) {

		body.varint ( static_cast < uint64_t > ( now.types.count ( ) ) );
		body.raw ( now.types.data ( ), now.types.count ( ) );

	}

	world::reel_step_write ( before.state, now.state, body );
	body.finish ( );

	if ( !stock::deflate ( body.bytes.data ( ), body.bytes.count ( ), packed, stock::deflate_level::FAST ) )
		return false;

	out.u8 ( MESSAGES_HEIR );
	out.u8 ( whole ? 1 : 0 );
	out.varint ( static_cast < uint64_t > ( now.tick ) );
	out.varint ( static_cast < uint64_t > ( now.host ) );
	out.varint ( static_cast < uint64_t > ( now.seats.count ( ) ) );

	for ( const heir_seat& one : now.seats )
		heirs_seat_write ( one, out );

	out.varint ( static_cast < uint64_t > ( body.bytes.count ( ) ) );
	out.varint ( static_cast < uint64_t > ( packed.count ( ) ) );
	out.raw ( packed.data ( ), packed.count ( ) );
	out.finish ( );

	return true;

}

bool net::heirs_copy_read ( stock::pack_reader& in, heir_copy& into ) {

	heir_copy made;
	stock::list < uint8_t > body;

	if ( in.u8 ( ) != MESSAGES_HEIR )
		return false;

	bool whole = in.u8 ( ) == 1;

	made.tick = static_cast < int64_t > ( in.varint ( ) );
	made.host = static_cast < int32_t > ( in.varint ( ) );

	uint64_t seats = in.varint ( );

	if ( in.failed || made.tick < 0 || seats > HEIRS_SEATS_MOST || made.host < 0 || static_cast < uint64_t > ( made.host ) >= seats || ( !whole && into.tick < 0 ) )
		return false;

	for ( uint64_t i = 0; i < seats; i++ ) {

		made.seats.push ( heir_seat ( ) );

		if ( !heirs_seat_read ( in, made.seats.back ( ) ) )
			return false;

	}

	uint64_t size = in.varint ( );
	uint64_t packed = in.varint ( );

	if ( in.failed || size == 0 || size > REELS_STATE_MOST || packed > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	stock::list < uint8_t > squeezed;

	squeezed.resize ( static_cast < int32_t > ( packed ) );
	in.raw ( squeezed.data ( ), squeezed.count ( ) );

	if ( stock::inflate ( squeezed.data ( ), squeezed.count ( ), body, static_cast < int64_t > ( size ) ) != stock::inflate_error::NONE || body.count ( ) != static_cast < int32_t > ( size ) )
		return false;

	stock::pack_reader reader ( body.data ( ), body.count ( ) );

	if ( whole ) {

		uint64_t types = reader.varint ( );

		if ( reader.failed || types > static_cast < uint64_t > ( reader.left_bytes ( ) ) )
			return false;

		made.types.resize ( static_cast < int32_t > ( types ) );
		reader.raw ( made.types.data ( ), made.types.count ( ) );

	}

	if ( !world::reel_step_read ( reader, whole ? world::reel_state ( ) : into.state, made.state ) )
		return false;

	if ( !whole )
		made.types = stock::move ( into.types );

	into = stock::move ( made );

	return true;

}

void net::heirs_world ( const heir_copy& of, stock::list < uint8_t >& out ) {

	out = of.types;
	out.add ( of.state.bytes.data ( ), of.state.bytes.count ( ) );

}

void net::heirs_seat_write ( const heir_seat& one, stock::pack_writer& out ) {

	out.u8 ( static_cast < uint8_t > ( ( one.taken ? 1 : 0 ) | ( one.away ? 2 : 0 ) | ( one.ticketed ? 4 : 0 ) ) );

	if ( !one.taken )
		return;

	if ( one.ticketed )
		out.raw ( one.ticket, SEATING_TICKET_BYTES );

	stock::pack_writer rights;

	rights_write ( one.rights, rights );
	out.varint ( static_cast < uint64_t > ( rights.bytes.count ( ) ) );
	out.raw ( rights.bytes.data ( ), rights.bytes.count ( ) );

}

bool net::heirs_seat_read ( stock::pack_reader& in, heir_seat& out ) {

	uint8_t kind = in.u8 ( );

	out.taken = ( kind & 1 ) != 0;
	out.away = ( kind & 2 ) != 0;
	out.ticketed = ( kind & 4 ) != 0;

	if ( in.failed || kind > 7 || !out.taken )
		return !in.failed && kind == 0;

	if ( out.ticketed )
		in.raw ( out.ticket, SEATING_TICKET_BYTES );

	uint64_t size = in.varint ( );
	stock::list < uint8_t > rights;

	if ( in.failed || size > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	rights.resize ( static_cast < int32_t > ( size ) );
	in.raw ( rights.data ( ), rights.count ( ) );

	stock::pack_reader reader ( rights.data ( ), rights.count ( ) );

	return rights_read ( reader, out.rights );

}

void net::heirs_door_write ( const heir_door& given, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_HEIR_DOOR );
	out.u16 ( given.port );
	out.raw ( given.key, PACKETS_KEY_BYTES );

}

bool net::heirs_door_read ( stock::pack_reader& in, heir_door& out ) {

	if ( in.u8 ( ) != MESSAGES_HEIR_DOOR )
		return false;

	out.port = in.u16 ( );

	return in.raw ( out.key, PACKETS_KEY_BYTES ) && out.port != 0;

}

void net::heirs_next_write ( const next_host& given, stock::pack_writer& out ) {

	out.u8 ( MESSAGES_NEXT_HOST );
	out.u8 ( !given.known ? 0 : given.beside ? 1 : given.address.family == os::address_family::V4 ? 4 : 6 );

	if ( !given.known )
		return;

	out.u16 ( given.address.port );
	out.raw ( given.key, PACKETS_KEY_BYTES );

	if ( !given.beside )
		out.raw ( given.address.bytes, given.address.family == os::address_family::V4 ? 4 : 16 );

}

bool net::heirs_next_read ( stock::pack_reader& in, next_host& out ) {

	next_host made;

	if ( in.u8 ( ) != MESSAGES_NEXT_HOST )
		return false;

	uint8_t kind = in.u8 ( );

	if ( in.failed || ( kind != 0 && kind != 1 && kind != 4 && kind != 6 ) )
		return false;

	if ( kind != 0 ) {

		made.known = true;
		made.beside = kind == 1;
		made.address.port = in.u16 ( );
		in.raw ( made.key, PACKETS_KEY_BYTES );

	}

	if ( kind > 1 ) {

		made.address.family = kind == 4 ? os::address_family::V4 : os::address_family::V6;
		in.raw ( made.address.bytes, kind == 4 ? 4 : 16 );

	}

	if ( in.failed || ( made.known && made.address.port == 0 ) )
		return false;

	out = made;

	return true;

}