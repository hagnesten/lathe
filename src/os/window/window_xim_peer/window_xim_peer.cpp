#include "os/window/window_xim_peer/window_xim_peer.h"
#include "os/linux/window/window.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/linux/x11_xim/x11_xim.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"

#if defined ( _WIN32 )

bool os::window_xim_peer_start ( window_xim_peer& peer, const char* name, bool utf8, bool through_property ) {

	return false;

}

void os::window_xim_peer_stop ( window_xim_peer& peer ) {

}

bool os::window_xim_peer_wait ( window_xim_peer& peer, stock::atomic < int32_t >& value, int32_t wanted ) {

	return false;

}

void os::window_xim_peer_serving ( void* given ) {

}

void os::window_xim_peer_request ( window_xim_peer& peer, const uint8_t* body, int32_t size ) {

}

void os::window_xim_peer_key ( window_xim_peer& peer, const uint8_t* data, int32_t size ) {

}

void os::window_xim_peer_send ( window_xim_peer& peer, stock::list < uint8_t >& message, bool through_property ) {

}

void os::window_xim_peer_begin ( stock::list < uint8_t >& out, uint8_t opcode ) {

}

void os::window_xim_peer_pair ( window_xim_peer& peer, uint8_t opcode ) {

}

void os::window_xim_peer_draw ( window_xim_peer& peer, int32_t caret, int32_t first, int32_t length, const char* utf8, const char* compound ) {

}

void os::window_xim_peer_attribute ( stock::list < uint8_t >& out, uint16_t id, uint16_t type, const char* name ) {

}

#elif defined ( __linux__ )

bool os::window_xim_peer_start ( window_xim_peer& peer, const char* name, bool utf8, bool through_property ) {

	stock::text why;

	if ( peer.link || !x11_available ( ) )
		return false;

	x11_link* link = stock::construct < x11_link > ( stock::allocate ( sizeof ( x11_link ), stock::memory_tag::WINDOW ) );

	if ( !x11_connect ( *link, why ) ) {

		stock::destruct ( link );
		stock::release ( link );

		return false;

	}

	uint32_t selection = x11_atom ( *link, stock::text ( stock::writer ( ).add ( "@server=" ).add ( name ).get ( ) ).get ( ) );

	peer.link = link;
	peer.utf8 = utf8;
	peer.through_property = through_property;
	peer.protocol = x11_atom ( *link, "_XIM_PROTOCOL" );
	peer.more = x11_atom ( *link, "_XIM_MOREDATA" );
	peer.connect = x11_atom ( *link, "_XIM_XCONNECT" );
	peer.property = x11_atom ( *link, "LATHE_XIM_DATA" );
	peer.window = x11_new_id ( *link );
	x11_begin ( *link, X11_CREATE_WINDOW, 0, 8 );
	x11_put32 ( link->out, peer.window );
	x11_put32 ( link->out, link->screen.root );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 1 );
	x11_put16 ( link->out, 1 );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 2 );
	x11_put32 ( link->out, 0 );
	x11_put32 ( link->out, 0 );
	x11_selection_own ( *link, peer.window, selection );

	thread_settings how;

	how.name = "lathe input method";

	if ( selection == 0 || x11_selection_owner ( *link, selection ) != peer.window || !peer.worker.start ( window_xim_peer_serving, &peer, how ) ) {

		window_xim_peer_stop ( peer );

		return false;

	}

	return true;

}

void os::window_xim_peer_stop ( window_xim_peer& peer ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );

	if ( peer.worker.started ( ) ) {

		peer.leaving.store ( 1 );
		peer.worker.join ( );

	}

	if ( !link )
		return;

	x11_begin ( *link, X11_DESTROY_WINDOW, 0, 2 );
	x11_put32 ( link->out, peer.window );
	x11_flush ( *link );
	x11_disconnect ( *link );
	stock::destruct ( link );
	stock::release ( link );
	peer.link = nullptr;

}

bool os::window_xim_peer_wait ( window_xim_peer& peer, stock::atomic < int32_t >& value, int32_t wanted ) {

	int64_t until = clock_now ( ) + WINDOW_XIM_PEER_WAIT;

	while ( value.load ( ) != wanted && clock_now ( ) < until ) {

		window_pump ( );
		clock_rest ( 1000000 );

	}

	return value.load ( ) == wanted;

}

void os::window_xim_peer_serving ( void* given ) {

	window_xim_peer& peer = *static_cast < window_xim_peer* > ( given );
	x11_link& link = *static_cast < x11_link* > ( peer.link );
	uint8_t event [ X11_EVENT_SIZE ];

	while ( peer.leaving.load ( ) == 0 && !link.broken ) {

		x11_read ( link, WINDOW_XIM_PEER_TICK );

		while ( x11_next_event ( link, event ) ) {

			if ( ( event [ 0 ] & 0x7Fu ) != X11_CLIENT_MESSAGE || x11_read32 ( event + 4 ) != peer.window )
				continue;

			uint32_t type = x11_read32 ( event + 8 );

			if ( type == peer.connect ) {

				uint8_t reply [ X11_EVENT_SIZE ] = { };
				uint32_t words [ 5 ] = { peer.window, 0, 0, X11_XIM_CHUNK, 0 };

				peer.client = x11_read32 ( event + 12 );
				reply [ 0 ] = X11_CLIENT_MESSAGE;
				reply [ 1 ] = 32;
				stock::bytes_copy ( reply + 4, &peer.client, 4 );
				stock::bytes_copy ( reply + 8, &peer.connect, 4 );
				stock::bytes_copy ( reply + 12, words, 20 );
				x11_send_event ( link, peer.client, reply );
				x11_flush ( link );
				peer.stage.store ( WINDOW_XIM_PEER_CONNECTED );

				continue;

			}

			if ( type != peer.protocol && type != peer.more )
				continue;

			peer.incoming.add ( event + 12, X11_XIM_CHUNK );

			if ( type == peer.more )
				continue;

			stock::list < uint8_t > whole = stock::move ( peer.incoming );

			peer.incoming.clear ( );

			if ( whole.count ( ) >= 4 && 4 + x11_read16 ( whole.data ( ) + 2 ) * 4 <= whole.count ( ) )
				window_xim_peer_request ( peer, whole.data ( ), 4 + x11_read16 ( whole.data ( ) + 2 ) * 4 );

		}

	}

}

void os::window_xim_peer_request ( window_xim_peer& peer, const uint8_t* body, int32_t size ) {

	const uint8_t* data = body + 4;
	int32_t left = size - 4;
	stock::list < uint8_t > message;
	stock::list < uint8_t > given;

	if ( body [ 0 ] == X11_XIM_CONNECT ) {

		window_xim_peer_begin ( message, X11_XIM_CONNECT_REPLY );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 0 );
		window_xim_peer_send ( peer, message, false );

	} else if ( body [ 0 ] == X11_XIM_OPEN && left >= 1 ) {

		peer.locale = stock::text ( reinterpret_cast < const char* > ( data + 1 ), stock::min ( static_cast < int32_t > ( data [ 0 ] ), left - 1 ) );
		window_xim_peer_attribute ( given, 0, 10, "queryInputStyle" );
		window_xim_peer_begin ( message, X11_XIM_OPEN_REPLY );
		x11_put16 ( message, 1 );
		x11_put16 ( message, static_cast < uint32_t > ( given.count ( ) ) );
		message.add ( given.data ( ), given.count ( ) );
		given.clear ( );
		window_xim_peer_attribute ( given, 0, 3, "inputStyle" );
		window_xim_peer_attribute ( given, 1, 5, "clientWindow" );
		window_xim_peer_attribute ( given, 2, 5, "focusWindow" );
		window_xim_peer_attribute ( given, 3, 0x7FFF, "preeditAttributes" );
		window_xim_peer_attribute ( given, 4, 18, "spotLocation" );
		x11_put16 ( message, static_cast < uint32_t > ( given.count ( ) ) );
		x11_put16 ( message, 0 );
		message.add ( given.data ( ), given.count ( ) );
		window_xim_peer_send ( peer, message, false );
		window_xim_peer_begin ( message, X11_XIM_SET_EVENT_MASK );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 0 );
		x11_put32 ( message, X11_XIM_KEY_MASK | X11_XIM_RELEASE_MASK );
		x11_put32 ( message, X11_XIM_KEY_MASK | X11_XIM_RELEASE_MASK );
		window_xim_peer_send ( peer, message, false );
		peer.stage.store ( WINDOW_XIM_PEER_OPENED );

	} else if ( body [ 0 ] == X11_XIM_ENCODING_NEGOTIATION ) {

		window_xim_peer_begin ( message, X11_XIM_ENCODING_NEGOTIATION_REPLY );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 0 );
		x11_put16 ( message, peer.utf8 ? 0u : 1u );
		x11_put16 ( message, 0 );
		window_xim_peer_send ( peer, message, false );
		peer.stage.store ( WINDOW_XIM_PEER_NEGOTIATED );

	} else if ( body [ 0 ] == X11_XIM_CREATE_IC && left >= 4 ) {

		int32_t end = stock::min ( left, 4 + x11_read16 ( data + 2 ) );

		for ( int32_t at = 4; at + 4 <= end; ) {

			int32_t length = x11_read16 ( data + at + 2 );

			if ( x11_read16 ( data + at ) == 1 && length == 4 && at + 8 <= end )
				peer.context_window = x11_read32 ( data + at + 4 );

			at += 4 + length + ( ( 4 - length % 4 ) % 4 );

		}

		window_xim_peer_pair ( peer, X11_XIM_CREATE_IC_REPLY );
		peer.stage.store ( WINDOW_XIM_PEER_CONTEXT );

	} else if ( body [ 0 ] == X11_XIM_SET_IC_FOCUS || body [ 0 ] == X11_XIM_UNSET_IC_FOCUS ) {

		peer.focused.store ( body [ 0 ] == X11_XIM_SET_IC_FOCUS ? 1 : 0 );

	} else if ( body [ 0 ] == X11_XIM_SET_IC_VALUES && left >= 8 ) {

		if ( left >= 20 && x11_read16 ( data + 8 ) == 3 && x11_read16 ( data + 12 ) == 4 ) {

			peer.spot_x.store ( static_cast < int16_t > ( x11_read16 ( data + 16 ) ) );
			peer.spot_y.store ( static_cast < int16_t > ( x11_read16 ( data + 18 ) ) );

		}

		window_xim_peer_pair ( peer, X11_XIM_SET_IC_VALUES + 1 );

	} else if ( body [ 0 ] == X11_XIM_DESTROY_IC ) {

		window_xim_peer_pair ( peer, X11_XIM_DESTROY_IC + 1 );
		peer.destroyed.add ( 1 );

	} else if ( body [ 0 ] == X11_XIM_SYNC_REPLY ) {

		peer.syncs.add ( 1 );

	} else if ( body [ 0 ] == X11_XIM_FORWARD_EVENT && left >= 8 + X11_EVENT_SIZE ) {

		window_xim_peer_key ( peer, data, left );

	}

}

void os::window_xim_peer_key ( window_xim_peer& peer, const uint8_t* data, int32_t size ) {

	const uint8_t* event = data + 8;
	bool pressed = ( event [ 0 ] & 0x7Fu ) == X11_KEY_PRESS;
	stock::list < uint8_t > message;

	if ( pressed )
		peer.forwarded.add ( 1 );

	if ( pressed && event [ 1 ] == WINDOW_XIM_PEER_PREEDIT ) {

		window_xim_peer_pair ( peer, X11_XIM_PREEDIT_START );
		window_xim_peer_draw ( peer, 1, 0, 0, "\xE3\x81\x8B", "\x1B$(B\x24\x2B" );

	} else if ( pressed && event [ 1 ] == WINDOW_XIM_PEER_GROW ) {

		window_xim_peer_draw ( peer, 2, 1, 0, "\xE3\x82\x93", "\x1B$(B\x24\x73" );

	} else if ( pressed && event [ 1 ] == WINDOW_XIM_PEER_COMMIT ) {

		const char* words = peer.utf8 ? "\xE6\xBC\xA2\xC3\xA9 \xD0\xB4 \xF0\x9F\x99\x82" : "\x1B$)B\xB4\xC1\x1B-A\xE9 \x1B-L\xD4 \x1B%G\xF0\x9F\x99\x82\x1B%@";
		int32_t size_of = stock::length ( words );

		window_xim_peer_begin ( message, X11_XIM_COMMIT );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 1 );
		x11_put16 ( message, X11_XIM_SYNCHRONOUS | X11_XIM_CHARS );
		x11_put16 ( message, static_cast < uint32_t > ( size_of ) );
		message.add ( reinterpret_cast < const uint8_t* > ( words ), size_of );
		window_xim_peer_send ( peer, message, peer.through_property );
		window_xim_peer_draw ( peer, 0, 0, 2, nullptr, nullptr );
		window_xim_peer_pair ( peer, X11_XIM_PREEDIT_DONE );

	} else if ( event [ 1 ] != WINDOW_XIM_PEER_PREEDIT && event [ 1 ] != WINDOW_XIM_PEER_GROW && event [ 1 ] != WINDOW_XIM_PEER_COMMIT ) {

		window_xim_peer_begin ( message, X11_XIM_FORWARD_EVENT );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 1 );
		x11_put16 ( message, 0 );
		x11_put16 ( message, 0 );
		message.add ( event, X11_EVENT_SIZE );
		window_xim_peer_send ( peer, message, false );

	}

	window_xim_peer_pair ( peer, X11_XIM_SYNC_REPLY );

}

void os::window_xim_peer_send ( window_xim_peer& peer, stock::list < uint8_t >& message, bool through_property ) {

	x11_link& link = *static_cast < x11_link* > ( peer.link );

	while ( message.count ( ) % 4 != 0 )
		message.push ( 0 );

	uint32_t words = static_cast < uint32_t > ( ( message.count ( ) - 4 ) / 4 );

	message [ 2 ] = static_cast < uint8_t > ( words );
	message [ 3 ] = static_cast < uint8_t > ( words >> 8 );

	if ( through_property ) {

		uint8_t event [ X11_EVENT_SIZE ] = { };
		uint32_t length = static_cast < uint32_t > ( message.count ( ) );

		x11_change_property ( link, peer.client, peer.property, X11_ATOM_STRING, 8, message.data ( ), message.count ( ) );
		event [ 0 ] = X11_CLIENT_MESSAGE;
		event [ 1 ] = 32;
		stock::bytes_copy ( event + 4, &peer.client, 4 );
		stock::bytes_copy ( event + 8, &peer.protocol, 4 );
		stock::bytes_copy ( event + 12, &length, 4 );
		stock::bytes_copy ( event + 16, &peer.property, 4 );
		x11_send_event ( link, peer.client, event );
		x11_flush ( link );

		return;

	}

	for ( int32_t at = 0; at < message.count ( ); at += X11_XIM_CHUNK ) {

		uint8_t event [ X11_EVENT_SIZE ] = { };
		uint32_t type = at + X11_XIM_CHUNK >= message.count ( ) ? peer.protocol : peer.more;

		event [ 0 ] = X11_CLIENT_MESSAGE;
		event [ 1 ] = 8;
		stock::bytes_copy ( event + 4, &peer.client, 4 );
		stock::bytes_copy ( event + 8, &type, 4 );
		stock::bytes_copy ( event + 12, message.data ( ) + at, stock::min ( X11_XIM_CHUNK, message.count ( ) - at ) );
		x11_send_event ( link, peer.client, event );

	}

	x11_flush ( link );

}

void os::window_xim_peer_begin ( stock::list < uint8_t >& out, uint8_t opcode ) {

	out.clear ( );
	x11_put8 ( out, opcode );
	x11_put8 ( out, 0 );
	x11_put16 ( out, 0 );

}

void os::window_xim_peer_pair ( window_xim_peer& peer, uint8_t opcode ) {

	stock::list < uint8_t > message;

	window_xim_peer_begin ( message, opcode );
	x11_put16 ( message, 1 );
	x11_put16 ( message, 1 );
	window_xim_peer_send ( peer, message, false );

}

void os::window_xim_peer_draw ( window_xim_peer& peer, int32_t caret, int32_t first, int32_t length, const char* utf8, const char* compound ) {

	stock::list < uint8_t > message;
	const char* words = peer.utf8 ? utf8 : compound;
	int32_t size = words ? stock::length ( words ) : 0;

	window_xim_peer_begin ( message, X11_XIM_PREEDIT_DRAW );
	x11_put16 ( message, 1 );
	x11_put16 ( message, 1 );
	x11_put32 ( message, static_cast < uint32_t > ( caret ) );
	x11_put32 ( message, static_cast < uint32_t > ( first ) );
	x11_put32 ( message, static_cast < uint32_t > ( length ) );
	x11_put32 ( message, words ? 0u : X11_XIM_NO_STRING );
	x11_put16 ( message, static_cast < uint32_t > ( size ) );
	message.add ( reinterpret_cast < const uint8_t* > ( words ? words : "" ), size );

	while ( message.count ( ) % 4 != 0 )
		message.push ( 0 );

	x11_put16 ( message, 0 );
	x11_put16 ( message, 0 );
	window_xim_peer_send ( peer, message, false );

}

void os::window_xim_peer_attribute ( stock::list < uint8_t >& out, uint16_t id, uint16_t type, const char* name ) {

	int32_t size = stock::length ( name );

	x11_put16 ( out, id );
	x11_put16 ( out, type );
	x11_put16 ( out, static_cast < uint32_t > ( size ) );
	out.add ( reinterpret_cast < const uint8_t* > ( name ), size );

	while ( out.count ( ) % 4 != 0 )
		out.push ( 0 );

}

#endif