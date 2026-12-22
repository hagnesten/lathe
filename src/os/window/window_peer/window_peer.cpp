#include "os/window/window_peer/window_peer.h"
#include "os/window/window/window.h"
#include "os/linux/window/window.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/linux/x11_randr/x11_randr.h"
#include "os/linux/x11_drop/x11_drop.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

#if defined ( _WIN32 )

bool os::window_hold_begin ( window_hold& hold ) {

	return false;

}

void os::window_hold_end ( window_hold& hold ) {

}

bool os::window_peer_start ( window_peer& peer ) {

	return false;

}

void os::window_peer_stop ( window_peer& peer ) {

}

bool os::window_peer_copy ( window_peer& peer, const stock::text& words, uint32_t offered ) {

	return false;

}

int64_t os::window_peer_patience ( int64_t nanoseconds ) {

	return 0;

}

bool os::window_peer_paste ( window_peer& peer, uint32_t offered, stock::text& out ) {

	out = stock::text ( );

	return false;

}

bool os::window_peer_offers_text ( window_peer& peer ) {

	return false;

}

bool os::window_peer_icon ( window_peer& peer, const window* on, stock::list < uint32_t >& out ) {

	out.clear ( );

	return false;

}

bool os::window_peer_key ( window_peer& peer, const window* to, uint8_t keycode, uint32_t state, bool down ) {

	return false;

}

bool os::window_peer_remap ( uint8_t keycode, const uint32_t* keysyms, int32_t count ) {

	return false;

}

bool os::window_peer_remap_undo ( ) {

	return false;

}

bool os::window_peer_private ( window_peer& peer ) {

	return false;

}

bool os::window_peer_monitor ( window_peer& peer, const char* name, int32_t x, int32_t y, int32_t width, int32_t height, bool primary ) {

	return false;

}

bool os::window_peer_monitor_drop ( window_peer& peer, const char* name ) {

	return false;

}

bool os::window_peer_work_area ( window_peer& peer, const int32_t* area ) {

	return false;

}

bool os::window_peer_drag ( window_peer& peer, const window* to, int32_t x, int32_t y, const stock::text& uris, int32_t types, bool drop ) {

	return false;

}

bool os::window_peer_drag_wait ( window_peer& peer ) {

	return false;

}

bool os::window_peer_focus ( window_peer& peer, const window* to, bool focused ) {

	return false;

}

void os::window_peer_dragging ( void* given ) {

}

bool os::window_peer_hear ( window_peer& peer, uint32_t type, uint32_t uris, uint8_t* event ) {

	return false;

}

void os::window_peer_join ( window_peer& peer ) {

}

void os::window_peer_answering ( void* given ) {

}

void os::window_peer_fetching ( void* given ) {

}

#elif defined ( __linux__ )

bool os::window_hold_begin ( window_hold& hold ) {

	stock::text why;

	if ( hold.link || !x11_available ( ) )
		return false;

	x11_link* link = stock::construct < x11_link > ( stock::allocate ( sizeof ( x11_link ), stock::memory_tag::WINDOW ) );

	if ( !x11_connect ( *link, why ) ) {

		stock::destruct ( link );
		stock::release ( link );

		return false;

	}

	hold.link = link;

	return true;

}

void os::window_hold_end ( window_hold& hold ) {

	x11_link* link = static_cast < x11_link* > ( hold.link );

	if ( !link )
		return;

	x11_disconnect ( *link );
	stock::destruct ( link );
	stock::release ( link );
	hold.link = nullptr;

}

bool os::window_peer_start ( window_peer& peer ) {

	stock::text why;

	if ( peer.link || !linux_windows_now.link || !x11_available ( ) )
		return false;

	x11_link* link = stock::construct < x11_link > ( stock::allocate ( sizeof ( x11_link ), stock::memory_tag::WINDOW ) );

	if ( !x11_connect ( *link, why ) ) {

		stock::destruct ( link );
		stock::release ( link );

		return false;

	}

	peer.link = link;
	peer.window = x11_new_id ( *link );
	x11_begin ( *link, X11_CREATE_WINDOW, 0, 9 );
	x11_put32 ( link->out, peer.window );
	x11_put32 ( link->out, link->screen.root );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 1 );
	x11_put16 ( link->out, 1 );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, 2 );
	x11_put32 ( link->out, 0 );
	x11_put32 ( link->out, X11_WINDOW_EVENT_MASK );
	x11_put32 ( link->out, X11_EVENT_PROPERTY );

	return x11_flush ( *link );

}

void os::window_peer_stop ( window_peer& peer ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );

	window_peer_join ( peer );

	if ( !link )
		return;

	x11_begin ( *link, X11_DESTROY_WINDOW, 0, 2 );
	x11_put32 ( link->out, peer.window );
	x11_flush ( *link );
	x11_disconnect ( *link );
	stock::destruct ( link );
	stock::release ( link );
	peer.link = nullptr;
	peer.window = 0;

}

bool os::window_peer_copy ( window_peer& peer, const stock::text& words, uint32_t offered ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	thread_settings how;

	if ( !link )
		return false;

	window_peer_join ( peer );
	peer.words = words;
	peer.offered = offered;
	peer.answered.store ( 0 );

	uint32_t selection = peer.primary ? X11_ATOM_PRIMARY : link->clipboard;

	x11_selection_own ( *link, peer.window, selection );

	if ( x11_selection_owner ( *link, selection ) != peer.window )
		return false;

	how.name = "lathe peer answers";

	return peer.worker.start ( window_peer_answering, &peer, how );

}

bool os::window_peer_paste ( window_peer& peer, uint32_t offered, stock::text& out ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	thread_settings how;

	out = stock::text ( );

	if ( !link )
		return false;

	window_peer_join ( peer );
	peer.target = offered == WINDOW_PEER_STRING ? X11_ATOM_STRING : offered == WINDOW_PEER_UTF8 ? link->utf8 : link->targets;
	peer.fetched = false;
	peer.pasted = stock::text ( );
	peer.finished.store ( 0 );
	how.name = "lathe peer pastes";

	if ( !peer.worker.start ( window_peer_fetching, &peer, how ) )
		return false;

	int64_t until = clock_now ( ) + WINDOW_PEER_WAIT;

	while ( peer.finished.load ( ) == 0 && clock_now ( ) < until ) {

		window_pump ( );
		clock_rest ( 1000000 );

	}

	peer.worker.join ( );
	out = peer.pasted;

	return peer.fetched;

}

bool os::window_peer_offers_text ( window_peer& peer ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	stock::text atoms;
	bool wide = false;
	bool narrow = false;

	if ( !link || !window_peer_paste ( peer, 0, atoms ) )
		return false;

	for ( int32_t i = 0; i + 4 <= atoms.size ( ); i += 4 ) {

		uint32_t atom = x11_read32 ( reinterpret_cast < const uint8_t* > ( atoms.get ( ) ) + i );

		wide = wide || atom == link->utf8;
		narrow = narrow || atom == X11_ATOM_STRING;

	}

	return wide && narrow;

}

bool os::window_peer_icon ( window_peer& peer, const window* on, stock::list < uint32_t >& out ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	stock::list < uint8_t > value;

	out.clear ( );

	if ( !link || !on )
		return false;

	window_peer_join ( peer );

	uint32_t name = x11_atom ( *link, "_NET_WM_ICON" );

	if ( name == 0 || !x11_get_property ( *link, linux_window_id ( on ), name, X11_ATOM_CARDINAL, value ) )
		return false;

	for ( int32_t i = 0; i + 4 <= value.count ( ); i += 4 )
		out.push ( x11_read32 ( value.data ( ) + i ) );

	return !out.empty ( );

}

bool os::window_peer_key ( window_peer& peer, const window* to, uint8_t keycode, uint32_t state, bool down ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	uint8_t event [ X11_EVENT_SIZE ] = { };
	uint32_t target = to ? linux_window_id ( to ) : 0u;

	if ( !link || target == 0 )
		return false;

	window_peer_join ( peer );
	event [ 0 ] = down ? X11_KEY_PRESS : X11_KEY_RELEASE;
	event [ 1 ] = keycode;
	stock::bytes_copy ( event + 8, &link->screen.root, 4 );
	stock::bytes_copy ( event + 12, &target, 4 );
	event [ 28 ] = static_cast < uint8_t > ( state );
	event [ 29 ] = static_cast < uint8_t > ( state >> 8 );
	event [ 30 ] = 1;
	x11_begin ( *link, X11_SEND_EVENT, 0, 11 );
	x11_put32 ( link->out, target );
	x11_put32 ( link->out, down ? X11_EVENT_KEY_PRESS : X11_EVENT_KEY_RELEASE );
	x11_put_bytes ( link->out, event, X11_EVENT_SIZE );

	return x11_flush ( *link );

}

bool os::window_peer_remap ( uint8_t keycode, const uint32_t* keysyms, int32_t count ) {

	x11_link* link = linux_windows_now.link;

	if ( !link || link->keysyms_per <= 0 || keycode < link->min_keycode )
		return false;

	int32_t per = link->keysyms_per;
	int32_t at = ( static_cast < int32_t > ( keycode ) - link->min_keycode ) * per;

	if ( at + per > link->keysyms.count ( ) )
		return false;

	for ( int32_t i = 0; i < per; i++ )
		link->keysyms [ at + i ] = i < count ? keysyms [ i ] : 0u;

	return true;

}

bool os::window_peer_remap_undo ( ) {

	return linux_windows_now.link && x11_keymap ( *linux_windows_now.link );

}

bool os::window_peer_private ( window_peer& peer ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	x11_link* own = linux_windows_now.link;
	stock::list < uint8_t > reply;

	if ( !link || !own )
		return false;

	window_peer_join ( peer );

	uint32_t sequence = x11_begin ( *link, X11_QUERY_TREE, 0, 2 );

	x11_put32 ( link->out, link->screen.root );

	if ( !x11_reply ( *link, sequence, reply ) || reply.count ( ) < 32 )
		return false;

	int32_t count = x11_read16 ( reply.data ( ) + 16 );

	for ( int32_t i = 0; i < count && 32 + i * 4 + 4 <= reply.count ( ); i++ ) {

		uint32_t child = x11_read32 ( reply.data ( ) + 32 + i * 4 );
		bool ours = ( child & ~own->id_mask ) == own->id_base || ( child & ~link->id_mask ) == link->id_base;

		if ( !ours )
			return false;

	}

	return true;

}

bool os::window_peer_monitor ( window_peer& peer, const char* name, int32_t x, int32_t y, int32_t width, int32_t height, bool primary ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );

	if ( !link || !name )
		return false;

	window_peer_join ( peer );

	uint32_t atom = x11_atom ( *link, name );

	if ( atom == 0 || !x11_randr_start ( *link ) || link->randr_minor < 5 )
		return false;

	x11_begin ( *link, link->randr_major, X11_RANDR_SET_MONITOR, 8 );
	x11_put32 ( link->out, link->screen.root );
	x11_put32 ( link->out, atom );
	x11_put8 ( link->out, primary ? 1u : 0u );
	x11_put8 ( link->out, 0 );
	x11_put16 ( link->out, 0 );
	x11_put16 ( link->out, static_cast < uint32_t > ( x ) );
	x11_put16 ( link->out, static_cast < uint32_t > ( y ) );
	x11_put16 ( link->out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link->out, static_cast < uint32_t > ( height ) );
	x11_put32 ( link->out, static_cast < uint32_t > ( width / 4 ) );
	x11_put32 ( link->out, static_cast < uint32_t > ( height / 4 ) );
	link->error_seen = false;

	stock::list < uint8_t > reply;
	uint32_t check = x11_begin ( *link, X11_GET_INPUT_FOCUS, 0, 1 );

	return x11_reply ( *link, check, reply ) && !link->error_seen;

}

bool os::window_peer_monitor_drop ( window_peer& peer, const char* name ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );

	if ( !link || !name )
		return false;

	window_peer_join ( peer );

	uint32_t atom = x11_atom ( *link, name );

	if ( atom == 0 || !x11_randr_start ( *link ) || link->randr_minor < 5 )
		return false;

	x11_begin ( *link, link->randr_major, X11_RANDR_DELETE_MONITOR, 3 );
	x11_put32 ( link->out, link->screen.root );
	x11_put32 ( link->out, atom );

	return x11_flush ( *link );

}

bool os::window_peer_work_area ( window_peer& peer, const int32_t* area ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );

	if ( !link )
		return false;

	window_peer_join ( peer );

	uint32_t name = x11_atom ( *link, "_NET_WORKAREA" );

	if ( name == 0 )
		return false;

	if ( area ) {

		x11_change_property ( *link, link->screen.root, name, X11_ATOM_CARDINAL, 32, area, 4 );

	} else {

		x11_begin ( *link, X11_DELETE_PROPERTY, 0, 3 );
		x11_put32 ( link->out, link->screen.root );
		x11_put32 ( link->out, name );

	}

	return x11_flush ( *link );

}

bool os::window_peer_drag ( window_peer& peer, const window* to, int32_t x, int32_t y, const stock::text& uris, int32_t types, bool drop ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	thread_settings how;

	if ( !link || !to )
		return false;

	window_peer_join ( peer );
	peer.words = uris;
	peer.drag_to = linux_window_id ( to );
	peer.drag_x = x;
	peer.drag_y = y;
	peer.drag_types = types;
	peer.drag_drop = drop;
	peer.drag_status = false;
	peer.drag_accepted = false;
	peer.drag_action = 0;
	peer.drag_finished = false;
	peer.drag_success = false;
	peer.drag_done_action = 0;
	peer.drag_asked = 0;
	peer.drag_copy = x11_atom ( *link, "XdndActionCopy" );
	peer.finished.store ( 0 );
	how.name = "lathe peer drags";

	return peer.worker.start ( window_peer_dragging, &peer, how );

}

bool os::window_peer_drag_wait ( window_peer& peer ) {

	int64_t until = clock_now ( ) + WINDOW_PEER_WAIT;

	while ( peer.finished.load ( ) == 0 && clock_now ( ) < until ) {

		window_pump ( );
		clock_rest ( 1000000 );

	}

	window_pump ( );
	peer.worker.join ( );

	return peer.finished.load ( ) != 0;

}

bool os::window_peer_focus ( window_peer& peer, const window* to, bool focused ) {

	x11_link* link = static_cast < x11_link* > ( peer.link );
	uint8_t event [ X11_EVENT_SIZE ] = { };
	uint32_t target = to ? linux_window_id ( to ) : 0u;

	if ( !link || target == 0 )
		return false;

	window_peer_join ( peer );
	event [ 0 ] = focused ? X11_FOCUS_IN : X11_FOCUS_OUT;
	event [ 1 ] = 3;
	stock::bytes_copy ( event + 4, &target, 4 );
	x11_begin ( *link, X11_SEND_EVENT, 0, 11 );
	x11_put32 ( link->out, target );
	x11_put32 ( link->out, X11_EVENT_FOCUS );
	x11_put_bytes ( link->out, event, X11_EVENT_SIZE );

	return x11_flush ( *link );

}

void os::window_peer_dragging ( void* given ) {

	window_peer& peer = *static_cast < window_peer* > ( given );
	x11_link& link = *static_cast < x11_link* > ( peer.link );
	uint32_t uris = x11_atom ( link, "text/uri-list" );
	uint32_t enter = x11_atom ( link, "XdndEnter" );
	uint32_t types [ 4 ] = { };
	uint8_t heard [ X11_EVENT_SIZE ] = { };
	int32_t count = 0;

	if ( peer.drag_types <= 0 ) {

		types [ count++ ] = link.plain_utf8;

	} else if ( peer.drag_types == 1 ) {

		types [ count++ ] = uris;

	} else {

		types [ count++ ] = link.utf8;
		types [ count++ ] = link.plain;
		types [ count++ ] = link.text;
		types [ count++ ] = uris;
		x11_change_property ( link, peer.window, x11_atom ( link, "XdndTypeList" ), X11_ATOM_ATOM, 32, types, count );

	}

	x11_selection_own ( link, peer.window, x11_atom ( link, "XdndSelection" ) );

	uint32_t opened [ 5 ] = { peer.window, ( X11_DROP_VERSION << 24 ) | ( count > 3 ? X11_DROP_MORE_TYPES : 0u ), types [ 0 ], count > 1 ? types [ 1 ] : 0u, count > 2 ? types [ 2 ] : 0u };
	uint32_t moved [ 5 ] = { peer.window, 0, ( static_cast < uint32_t > ( peer.drag_x ) << 16 ) | ( static_cast < uint32_t > ( peer.drag_y ) & 0xFFFFu ), 0, peer.drag_copy };
	uint32_t ended [ 5 ] = { peer.window, 0, 0, 0, 0 };

	x11_drop_message ( link, peer.drag_to, enter, opened );
	x11_drop_message ( link, peer.drag_to, x11_atom ( link, "XdndPosition" ), moved );

	if ( window_peer_hear ( peer, x11_atom ( link, "XdndStatus" ), uris, heard ) ) {

		peer.drag_status = true;
		peer.drag_accepted = ( x11_read32 ( heard + 16 ) & X11_DROP_ACCEPT ) != 0;
		peer.drag_action = x11_read32 ( heard + 28 );

	}

	if ( peer.drag_drop ) {

		x11_drop_message ( link, peer.drag_to, x11_atom ( link, "XdndDrop" ), ended );

		if ( window_peer_hear ( peer, x11_atom ( link, "XdndFinished" ), uris, heard ) ) {

			peer.drag_finished = true;
			peer.drag_success = ( x11_read32 ( heard + 16 ) & X11_DROP_ACCEPT ) != 0;
			peer.drag_done_action = x11_read32 ( heard + 20 );

		}

	} else {

		x11_drop_message ( link, peer.drag_to, x11_atom ( link, "XdndLeave" ), ended );

	}

	peer.finished.store ( 1 );

}

bool os::window_peer_hear ( window_peer& peer, uint32_t type, uint32_t uris, uint8_t* event ) {

	x11_link& link = *static_cast < x11_link* > ( peer.link );
	int64_t until = clock_now ( ) + WINDOW_PEER_WAIT;

	while ( clock_now ( ) < until && !link.broken ) {

		x11_read ( link, WINDOW_PEER_TICK );

		while ( x11_next_event ( link, event ) ) {

			uint8_t code = event [ 0 ] & 0x7Fu;

			if ( code == X11_CLIENT_MESSAGE && x11_read32 ( event + 8 ) == type )
				return true;

			if ( code != X11_SELECTION_REQUEST )
				continue;

			uint8_t notice [ X11_EVENT_SIZE ] = { };
			uint32_t requestor = x11_read32 ( event + 12 );
			uint32_t target = x11_read32 ( event + 20 );
			uint32_t property = x11_read32 ( event + 24 ) != 0 ? x11_read32 ( event + 24 ) : target;

			if ( target == uris )
				x11_change_property ( link, requestor, property, uris, 8, peer.words.get ( ), peer.words.size ( ) );
			else
				property = 0;

			notice [ 0 ] = X11_SELECTION_NOTIFY;
			stock::bytes_copy ( notice + 4, event + 4, 4 );
			stock::bytes_copy ( notice + 8, event + 12, 4 );
			stock::bytes_copy ( notice + 12, event + 16, 4 );
			stock::bytes_copy ( notice + 16, event + 20, 4 );
			stock::bytes_copy ( notice + 20, &property, 4 );
			x11_send_event ( link, requestor, notice );
			x11_flush ( link );
			peer.drag_asked++;

		}

	}

	return false;

}

void os::window_peer_join ( window_peer& peer ) {

	if ( !peer.worker.started ( ) )
		return;

	peer.leaving.store ( 1 );
	peer.worker.join ( );
	peer.leaving.store ( 0 );

}

void os::window_peer_answering ( void* given ) {

	window_peer& peer = *static_cast < window_peer* > ( given );
	x11_link& link = *static_cast < x11_link* > ( peer.link );
	uint8_t event [ X11_EVENT_SIZE ];

	while ( peer.leaving.load ( ) == 0 && !link.broken ) {

		x11_read ( link, WINDOW_PEER_TICK );

		while ( x11_next_event ( link, event ) ) {

			if ( ( event [ 0 ] & 0x7Fu ) == X11_PROPERTY_NOTIFY ) {

				x11_selection_step ( link, event );

				continue;

			}

			if ( ( event [ 0 ] & 0x7Fu ) != X11_SELECTION_REQUEST )
				continue;

			uint32_t target = x11_read32 ( event + 20 );
			bool given_out = target == link.targets || ( target == link.utf8 && ( peer.offered & WINDOW_PEER_UTF8 ) != 0 ) || ( target == X11_ATOM_STRING && ( peer.offered & WINDOW_PEER_STRING ) != 0 );

			if ( peer.slow > 0 )
				clock_rest ( peer.slow );

			x11_selection_answer ( link, event, given_out ? peer.words.get ( ) : nullptr, given_out ? peer.words.size ( ) : 0 );
			peer.answered.add ( 1 );

		}

	}

}

int64_t os::window_peer_patience ( int64_t nanoseconds ) {

	int64_t before = linux_windows_now.link ? linux_windows_now.link->patience : 0;

	if ( linux_windows_now.link )
		linux_windows_now.link->patience = nanoseconds;

	return before;

}

void os::window_peer_fetching ( void* given ) {

	window_peer& peer = *static_cast < window_peer* > ( given );
	x11_link& link = *static_cast < x11_link* > ( peer.link );
	stock::list < uint8_t > got;
	uint32_t kind = 0;

	peer.fetched = x11_selection_convert ( link, peer.window, peer.primary ? X11_ATOM_PRIMARY : link.clipboard, peer.target, got, kind );

	if ( kind == X11_ATOM_STRING )
		x11_latin_to_utf8 ( got.data ( ), got.count ( ), peer.pasted );
	else
		peer.pasted = stock::text ( reinterpret_cast < const char* > ( got.data ( ) ), got.count ( ) );

	peer.finished.store ( 1 );

}

#endif