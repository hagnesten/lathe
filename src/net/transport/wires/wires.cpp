#include "net/transport/wires/wires.h"
#include "stock/memory/bytes/bytes.h"

bool net::wire_open_socket ( net_wire& out, const os::net_address& at, os::socket_error& why ) {

	wire_close ( out );
	why = os::udp_open ( out.socket, at );

	if ( why != os::socket_error::NONE )
		return false;

	if ( os::udp_local ( out.socket, out.address ) != os::socket_error::NONE )
		out.address = at;

	out.kind = wire_kind::SOCKET;

	return true;

}

bool net::wire_open_hub ( net_wire& out, wire_hub& hub ) {

	wire_close ( out );

	if ( hub.boxes.count ( ) >= WIRES_HUB_BOXES_MOST )
		return false;

	hub_box made;

	made.address = os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( WIRES_HUB_FIRST_PORT + hub.boxes.count ( ) ) );
	made.open = true;
	hub.boxes.push ( stock::move ( made ) );
	out.kind = wire_kind::HUB;
	out.hub = &hub;
	out.box = hub.boxes.count ( ) - 1;
	out.address = hub.boxes.back ( ).address;

	return true;

}

bool net::hub_admits ( const hub_box& box, const os::net_address& from ) {

	for ( const os::net_address& one : box.spoken )
		if ( os::address_same ( one, from ) )
			return true;

	return !box.guarded;

}

int32_t net::hub_box_of ( const wire_hub& hub, const os::net_address& at ) {

	if ( at.family != os::address_family::V4 || !os::address_is_loopback ( at ) || at.port < WIRES_HUB_FIRST_PORT )
		return -1;

	int32_t index = at.port - WIRES_HUB_FIRST_PORT;

	if ( index >= hub.boxes.count ( ) || !os::address_same ( hub.boxes [ index ].address, at ) )
		return -1;

	return index;

}

void net::wire_update ( net_wire& on, int64_t now ) {

	stock::list < relay_sent > out;

	routes_update ( on.through, now, out );

	for ( const relay_sent& one : out )
		wire_put ( on, one.to, one.bytes.data ( ), one.bytes.count ( ) );

}

bool net::wire_send ( net_wire& on, const os::net_address& to, const uint8_t* bytes, int32_t size ) {

	relay_sent wrapped;

	if ( on.through.state == route_state::OFF || routes_number ( to ) < 0 )
		return wire_put ( on, to, bytes, size );

	return !routes_send ( on.through, to, bytes, size, wrapped ) || wire_put ( on, wrapped.to, wrapped.bytes.data ( ), wrapped.bytes.count ( ) );

}

bool net::wire_receive ( net_wire& on, uint8_t* into, int32_t room, int32_t& got, os::net_address& from ) {

	stock::list < relay_sent > answers;
	bool taken = false;

	while ( !taken && wire_take ( on, into, room, got, from ) )
		taken = routes_take ( on.through, into, got, from, answers );

	for ( const relay_sent& one : answers )
		wire_put ( on, one.to, one.bytes.data ( ), one.bytes.count ( ) );

	return taken;

}

bool net::wire_put ( net_wire& on, const os::net_address& to, const uint8_t* bytes, int32_t size ) {

	if ( size < 0 || size > SOCKETS_DATAGRAM_MOST )
		return false;

	if ( on.kind == wire_kind::SOCKET )
		return os::udp_send ( on.socket, to, bytes, size ) == os::socket_error::NONE;

	if ( on.kind != wire_kind::HUB || !on.hub )
		return false;

	int32_t index = hub_box_of ( *on.hub, to );
	hub_box& mine = on.hub->boxes [ on.box ];

	if ( mine.guarded && !hub_admits ( mine, to ) )
		mine.spoken.push ( to );

	if ( index < 0 || !on.hub->boxes [ index ].open || !hub_admits ( on.hub->boxes [ index ], on.address ) || on.hub->boxes [ index ].waiting.count ( ) - on.hub->boxes [ index ].read >= WIRES_HUB_WAITING_MOST ) {

		on.hub->undelivered++;

		return true;

	}

	hub_datagram made;

	made.from = on.address;
	made.bytes.add ( bytes, size );
	on.hub->boxes [ index ].waiting.push ( stock::move ( made ) );
	on.hub->carried++;

	return true;

}

bool net::wire_take ( net_wire& on, uint8_t* into, int32_t room, int32_t& got, os::net_address& from ) {

	got = 0;

	if ( on.kind == wire_kind::SOCKET ) {

		for ( ;; ) {

			os::socket_error read = os::udp_receive ( on.socket, into, room, got, from );

			if ( read == os::socket_error::NONE )
				return true;

			if ( read != os::socket_error::TOO_BIG )
				return false;

		}

	}

	if ( on.kind != wire_kind::HUB || !on.hub || on.box < 0 )
		return false;

	hub_box& box = on.hub->boxes [ on.box ];

	while ( box.read < box.waiting.count ( ) ) {

		hub_datagram& next = box.waiting [ box.read++ ];

		if ( next.bytes.count ( ) > room )
			continue;

		stock::bytes_copy ( into, next.bytes.data ( ), next.bytes.count ( ) );
		got = next.bytes.count ( );
		from = next.from;
		next.bytes = stock::list < uint8_t > ( );

		if ( box.read == box.waiting.count ( ) ) {

			box.waiting.clear ( );
			box.read = 0;

		}

		return true;

	}

	box.waiting.clear ( );
	box.read = 0;

	return false;

}

bool net::wire_is_open ( const net_wire& of ) {

	return of.kind != wire_kind::NONE;

}

void net::wire_close ( net_wire& of ) {

	stock::list < relay_sent > goodbyes;

	routes_leave ( of.through, goodbyes );

	for ( const relay_sent& one : goodbyes )
		wire_put ( of, one.to, one.bytes.data ( ), one.bytes.count ( ) );

	if ( of.kind == wire_kind::SOCKET )
		os::udp_close ( of.socket );

	if ( of.kind == wire_kind::HUB && of.hub && of.box >= 0 && of.box < of.hub->boxes.count ( ) ) {

		hub_box& box = of.hub->boxes [ of.box ];

		box.open = false;
		box.waiting.clear ( );
		box.read = 0;

	}

	of = net_wire ( );

}