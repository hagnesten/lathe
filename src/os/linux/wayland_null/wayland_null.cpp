#include "os/linux/wayland_null/wayland_null.h"
#include "os/linux/wayland_null_outputs/wayland_null_outputs.h"
#include "os/linux/wayland_null_primary/wayland_null_primary.h"
#include "os/linux/wayland_null_drag/wayland_null_drag.h"
#include "os/linux/wayland_null_contacts/wayland_null_contacts.h"
#include "os/linux/wayland_null_relative/wayland_null_relative.h"
#include "os/linux/wayland_contacts/wayland_contacts.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/process/environment/environment.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

#if defined ( __linux__ )

constinit os::wayland_null_place os::wayland_null_now;

constinit const char* const os::wayland_null_keymap =
	"xkb_keymap {\n"
	"xkb_keycodes \"lathe\" {\n"
	"\tminimum = 8;\n"
	"\tmaximum = 255;\n"
	"\t<ESC> = 9;\n"
	"\t<AE01> = 10;\n"
	"\t<RTRN> = 36;\n"
	"\t<AD01> = 24;\n"
	"\t<AC01> = 38;\n"
	"\t<LFSH> = 50;\n"
	"\t<SPCE> = 65;\n"
	"\t<AE12> = 21;\n"
	"\t<AD03> = 26;\n"
	"\t<AD09> = 32;\n"
	"\t<AC11> = 48;\n"
	"\t<COMP> = 135;\n"
	"};\n"
	"xkb_symbols \"lathe\" {\n"
	"\tkey <ESC> { [ Escape ] };\n"
	"\tkey <AE01> { [ 1, exclam ] };\n"
	"\tkey <RTRN> { [ Return ] };\n"
	"\tkey <AD01> { [ q, Q ] };\n"
	"\tkey <AC01> { [ a, A ] };\n"
	"\tkey <LFSH> { [ Shift_L ] };\n"
	"\tkey <SPCE> { [ space ] };\n"
	"\tkey <AE12> { [ dead_acute, dead_diaeresis ] };\n"
	"\tkey <AD03> { [ e, E ] };\n"
	"\tkey <AD09> { [ o, O ] };\n"
	"\tkey <AC11> { [ apostrophe, quotedbl ] };\n"
	"\tkey <COMP> { [ Multi_key ] };\n"
	"\tmodifier_map Shift { <LFSH> };\n"
	"};\n"
	"};\n";

bool os::wayland_null_start ( const stock::text& folder ) {

	wayland_null_stop ( );

	stock::text path = stock::path_join ( folder, stock::text ( WAYLAND_NULL_SOCKET ) );

	if ( path.size ( ) >= LINUX_LOCAL_PATH_ROOM - 1 || path.empty ( ) || path [ 0 ] != '/' )
		return false;

	wayland_null_server* server = stock::create < wayland_null_server > ( stock::memory_tag::WINDOW );

	if ( !server )
		return false;

	wayland_null_outputs_start ( *server );

	linux_local_address address;
	int64_t listener = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC | LINUX_SOCK_NONBLOCK, 0 );
	int64_t wake = linux_call ( LINUX_CALL_EVENTFD2, 0, LINUX_EVENT_CLOEXEC | LINUX_EVENT_NONBLOCK );

	stock::bytes_copy ( address.path, path.get ( ), path.size ( ) );
	server->path = path;
	server->listener = linux_failed ( listener ) ? -1 : static_cast < int32_t > ( listener );
	server->wake = linux_failed ( wake ) ? -1 : static_cast < int32_t > ( wake );

	bool fine = server->listener >= 0 && server->wake >= 0;

	server->bound = fine && !linux_failed ( linux_call ( LINUX_CALL_BIND, server->listener, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + path.size ( ) + 1 ) );
	fine = server->bound && !linux_failed ( linux_call ( LINUX_CALL_LISTEN, server->listener, WAYLAND_NULL_CLIENTS ) );

	if ( fine ) {

		thread_settings how;

		how.name = "lathe null compositor";
		fine = server->worker.start ( wayland_null_thread, server, how );

	}

	if ( !fine ) {

		wayland_null_release ( server );

		return false;

	}

	server->had_display = environment_get ( "WAYLAND_DISPLAY", server->kept_display );
	environment_set ( "WAYLAND_DISPLAY", path.get ( ) );
	wayland_null_now.server = server;

	return true;

}

void os::wayland_null_stop ( ) {

	wayland_null_server* server = wayland_null_now.server;

	if ( !server )
		return;

	wayland_null_now.server = nullptr;
	environment_set ( "WAYLAND_DISPLAY", server->had_display ? server->kept_display.get ( ) : nullptr );
	wayland_null_release ( server );

}

void os::wayland_null_release ( wayland_null_server* server ) {

	if ( server->worker.started ( ) ) {

		uint64_t one = 1;

		server->leaving.store ( 1 );
		linux_call ( LINUX_CALL_WRITE, server->wake, &one, sizeof ( one ) );
		server->worker.join ( );

	}

	for ( wayland_null_client& client : server->clients )
		wayland_null_drop ( client );

	if ( server->listener >= 0 )
		linux_call ( LINUX_CALL_CLOSE, server->listener );

	if ( server->bound )
		linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, server->path.get ( ), 0 );

	if ( server->wake >= 0 )
		linux_call ( LINUX_CALL_CLOSE, server->wake );

	stock::destroy ( server );

}

void os::wayland_null_thread ( void* given ) {

	wayland_null_server& server = *static_cast < wayland_null_server* > ( given );

	while ( server.leaving.load ( ) == 0 ) {

		linux_poll waits [ WAYLAND_NULL_CLIENTS + 2 ];
		int32_t watched = stock::min ( server.clients.count ( ), WAYLAND_NULL_CLIENTS );
		linux_time span = linux_span ( WAYLAND_NULL_TICK );
		uint64_t drained = 0;

		waits [ 0 ].file = server.listener;
		waits [ 0 ].wanted = LINUX_POLL_IN;
		waits [ 1 ].file = server.wake;
		waits [ 1 ].wanted = LINUX_POLL_IN;

		for ( int32_t i = 0; i < watched; i++ ) {

			waits [ i + 2 ].file = server.clients [ i ].socket;
			waits [ i + 2 ].wanted = LINUX_POLL_IN;

		}

		linux_call ( LINUX_CALL_PPOLL, waits, watched + 2, &span, nullptr, 8 );

		if ( waits [ 1 ].happened != 0 )
			linux_call ( LINUX_CALL_READ, server.wake, &drained, sizeof ( drained ) );

		stock::spin_hold hold ( server.lock );

		for ( int32_t i = watched - 1; i >= 0; i-- ) {

			if ( waits [ i + 2 ].happened == 0 || wayland_null_read ( server, server.clients [ i ] ) )
				continue;

			int32_t socket = server.clients [ i ].socket;

			wayland_null_drop ( server.clients [ i ] );
			server.clients.remove ( i );

			if ( !server.selection.ours && server.selection.socket == socket )
				wayland_null_select ( server, -1, 0, stock::list < stock::text > ( ), stock::text ( ), false );

			wayland_null_primary_gone ( server, socket );

		}

		if ( waits [ 0 ].happened != 0 )
			wayland_null_accept ( server );

		int64_t ran = server.orders.count ( );

		for ( const wayland_null_order& order : server.orders )
			wayland_null_order_run ( server, order );

		server.orders.clear ( );

		for ( wayland_null_client& client : server.clients )
			wayland_null_flush ( client );

		server.done.add ( ran );

	}

}

void os::wayland_null_accept ( wayland_null_server& server ) {

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_ACCEPT4, server.listener, nullptr, nullptr, LINUX_SOCK_CLOEXEC | LINUX_SOCK_NONBLOCK );

		if ( linux_failed ( got ) )
			return;

		if ( server.clients.count ( ) >= WAYLAND_NULL_CLIENTS ) {

			linux_call ( LINUX_CALL_CLOSE, got );

			continue;

		}

		wayland_null_client made;

		made.socket = static_cast < int32_t > ( got );
		wayland_null_object ( made, WAYLAND_DISPLAY_OBJECT, wayland_kind::DISPLAY );
		server.clients.push ( stock::move ( made ) );

	}

}

bool os::wayland_null_read ( wayland_null_server& server, wayland_null_client& client ) {

	uint8_t room [ WAYLAND_NULL_ROOM ];

	for ( ;; ) {

		int64_t got = wayland_receive ( client.socket, room, WAYLAND_NULL_ROOM, client.files );

		if ( got == -LINUX_EAGAIN )
			break;

		if ( got <= 0 )
			return false;

		client.in.add ( room, static_cast < int32_t > ( got ) );

	}

	int32_t at = 0;

	while ( client.in.count ( ) - at >= WAYLAND_HEADER ) {

		uint32_t object = 0;
		uint32_t word = 0;

		stock::bytes_copy ( &object, client.in.data ( ) + at, 4 );
		stock::bytes_copy ( &word, client.in.data ( ) + at + 4, 4 );

		int32_t size = static_cast < int32_t > ( word >> 16 );

		if ( size < WAYLAND_HEADER || ( size & 3 ) != 0 )
			return false;

		if ( client.in.count ( ) - at < size )
			break;

		stock::list < uint8_t > body;

		body.add ( client.in.data ( ) + at + WAYLAND_HEADER, size - WAYLAND_HEADER );
		at += size;
		wayland_null_request ( server, client, object, word & 0xFFFFu, body.data ( ), body.count ( ) );

	}

	int32_t kept = client.in.count ( ) - at;

	stock::bytes_move ( client.in.data ( ), client.in.data ( ) + at, kept );
	client.in.cut ( kept );
	wayland_null_flush ( client );

	return true;

}

void os::wayland_null_object ( wayland_null_client& client, uint32_t id, wayland_kind kind ) {

	if ( id == 0 || id >= WAYLAND_NULL_OBJECTS_MOST )
		return;

	while ( client.kinds.count ( ) <= static_cast < int32_t > ( id ) )
		client.kinds.push ( 0 );

	client.kinds [ static_cast < int32_t > ( id ) ] = static_cast < uint8_t > ( kind );

}

os::wayland_kind os::wayland_null_kind ( const wayland_null_client& client, uint32_t id ) {

	if ( id >= WAYLAND_SERVER_FIRST )
		return client.offers.has ( id ) ? wayland_kind::DATA_OFFER : client.primary_offers.has ( id ) ? wayland_kind::PRIMARY_OFFER : wayland_kind::NONE;

	return id < static_cast < uint32_t > ( client.kinds.count ( ) ) ? static_cast < wayland_kind > ( client.kinds [ static_cast < int32_t > ( id ) ] ) : wayland_kind::NONE;

}

int32_t os::wayland_null_begin ( wayland_null_client& client, uint32_t object, uint32_t opcode ) {

	int32_t at = client.out.count ( );

	wayland_put ( client.out, object );
	wayland_put ( client.out, opcode );

	return at;

}

void os::wayland_null_request ( wayland_null_server& server, wayland_null_client& client, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_kind kind = wayland_null_kind ( client, object );
	int32_t at = 0;

	if ( kind == wayland_kind::DATA_MANAGER || kind == wayland_kind::DATA_DEVICE || kind == wayland_kind::DATA_SOURCE || kind == wayland_kind::DATA_OFFER ) {

		wayland_null_data ( server, client, kind, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::VIEWPORTER || kind == wayland_kind::VIEWPORT || kind == wayland_kind::FRACTIONS || kind == wayland_kind::FRACTION ) {

		wayland_null_scale_request ( server, client, kind, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::ICONS || kind == wayland_kind::ICON ) {

		wayland_null_icon_request ( client, kind, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::TEXT_MANAGER || kind == wayland_kind::TEXT_INPUT ) {

		wayland_null_text_request ( client, kind, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::OUTPUT || kind == wayland_kind::XDG_OUTPUTS || kind == wayland_kind::XDG_OUTPUT ) {

		wayland_null_output_request ( server, client, kind, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::PRIMARY_MANAGER || kind == wayland_kind::PRIMARY_DEVICE || kind == wayland_kind::PRIMARY_SOURCE || kind == wayland_kind::PRIMARY_OFFER ) {

		wayland_null_primary_request ( server, client, kind, object, opcode, body, size );

		return;

	}

	if ( kind >= wayland_kind::RELATIVES ) {

		wayland_null_relative_request ( client, kind, opcode, body, size );

		return;

	}

	if ( ( kind == wayland_kind::SEAT && opcode == 2 ) || kind == wayland_kind::TABLETS ) {

		wayland_null_contacts_request ( client, kind, wayland_get ( body, size, at ) );

		return;

	}

	if ( kind == wayland_kind::DISPLAY && opcode == 0 ) {

		uint32_t callback = wayland_get ( body, size, at );
		int32_t started = wayland_null_begin ( client, callback, 0 );

		wayland_put ( client.out, client.serial++ );
		wayland_end ( client.out, started );
		started = wayland_null_begin ( client, WAYLAND_DISPLAY_OBJECT, 1 );
		wayland_put ( client.out, callback );
		wayland_end ( client.out, started );

		return;

	}

	if ( kind == wayland_kind::DISPLAY && opcode == 1 ) {

		uint32_t registry = wayland_get ( body, size, at );
		const char* names [ WAYLAND_NULL_GLOBALS ] = { "wl_compositor", "wl_shm", "xdg_wm_base", "wl_seat", "wl_output", "wl_data_device_manager", "wp_viewporter", "wp_fractional_scale_manager_v1", "xdg_toplevel_icon_manager_v1", "zwp_text_input_manager_v3", "zxdg_output_manager_v1", "zwp_primary_selection_device_manager_v1", "zwp_tablet_manager_v2", "zwp_relative_pointer_manager_v1", "zwp_pointer_constraints_v1" };
		const uint32_t versions [ WAYLAND_NULL_GLOBALS ] = { 6u, 1u, 2u, 5u, 4u, 3u, 1u, 1u, 1u, 1u, 3u, 1u, 1u, 1u, 1u };

		wayland_null_object ( client, registry, wayland_kind::REGISTRY );
		client.registry = registry;

		for ( uint32_t i = 0; i < WAYLAND_NULL_GLOBALS; i++ ) {

			if ( ( server.hidden & ( 1u << i ) ) != 0 || i + 1 == WAYLAND_NULL_OUTPUT_GLOBAL )
				continue;

			int32_t started = wayland_null_begin ( client, registry, 0 );

			wayland_put ( client.out, i + 1 );
			wayland_put_text ( client.out, names [ i ], stock::length ( names [ i ] ) );
			wayland_put ( client.out, versions [ i ] );
			wayland_end ( client.out, started );

		}

		for ( const wayland_null_output& one : server.outputs )
			wayland_null_announce ( client, one );

		return;

	}

	if ( kind == wayland_kind::REGISTRY && opcode == 0 ) {

		uint32_t name = wayland_get ( body, size, at );

		wayland_get_text ( body, size, at );

		uint32_t version = wayland_get ( body, size, at );

		wayland_null_bind ( server, client, name, version, wayland_get ( body, size, at ) );

		return;

	}

	if ( kind == wayland_kind::COMPOSITOR && opcode == 0 ) {

		wayland_null_surface made;

		made.id = wayland_get ( body, size, at );
		wayland_null_object ( client, made.id, wayland_kind::SURFACE );
		client.surfaces.push ( stock::move ( made ) );

		return;

	}

	if ( kind == wayland_kind::SHM && opcode == 0 ) {

		wayland_null_pool made;

		made.id = wayland_get ( body, size, at );
		made.size = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		if ( client.files.empty ( ) )
			return;

		int32_t file = client.files [ 0 ];

		client.files.remove ( 0 );
		made.bytes = made.size > 0 ? static_cast < uint8_t* > ( linux_map ( nullptr, made.size, LINUX_PROT_READ, LINUX_MAP_SHARED, file, 0 ) ) : nullptr;
		linux_call ( LINUX_CALL_CLOSE, file );
		wayland_null_object ( client, made.id, wayland_kind::POOL );
		client.pools.push ( stock::move ( made ) );

		return;

	}

	if ( kind == wayland_kind::POOL && opcode == 0 ) {

		wayland_null_buffer made;

		made.id = wayland_get ( body, size, at );
		made.pool = object;
		made.offset = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		made.width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		made.height = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		made.stride = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		wayland_null_object ( client, made.id, wayland_kind::BUFFER );
		client.buffers.push ( made );

		return;

	}

	if ( kind == wayland_kind::BUFFER && opcode == 0 ) {

		for ( int32_t i = 0; i < client.buffers.count ( ); i++ )
			if ( client.buffers [ i ].id == object )
				client.buffers.remove_fast ( i-- );

		return;

	}

	if ( kind == wayland_kind::SURFACE ) {

		wayland_null_surface* surface = wayland_null_surface_of ( client, object, kind );

		if ( !surface )
			return;

		if ( opcode == 1 ) {

			surface->pending = wayland_get ( body, size, at );
			surface->attached = true;

		} else if ( opcode == 3 ) {

			uint32_t callback = wayland_get ( body, size, at );
			int32_t started = wayland_null_begin ( client, callback, 0 );

			wayland_put ( client.out, client.serial++ );
			wayland_end ( client.out, started );

		} else if ( opcode == 6 ) {

			wayland_null_commit ( server, client, *surface );

		} else if ( opcode == 8 ) {

			surface->buffer_scale = static_cast < int32_t > ( wayland_get ( body, size, at ) );

		} else if ( opcode == 0 ) {

			for ( int32_t i = 0; i < client.surfaces.count ( ); i++ )
				if ( client.surfaces [ i ].id == object )
					client.surfaces.remove ( i-- );

		}

		return;

	}

	if ( kind == wayland_kind::SEAT && opcode <= 1 ) {

		uint32_t id = wayland_get ( body, size, at );

		wayland_null_object ( client, id, opcode == 0 ? wayland_kind::POINTER : wayland_kind::KEYBOARD );

		if ( opcode == 0 ) {

			client.pointer = id;

		} else {

			client.keyboard = id;
			wayland_null_keyboard ( client );

		}

		return;

	}

	if ( kind == wayland_kind::WM_BASE && opcode == 2 ) {

		uint32_t role = wayland_get ( body, size, at );
		wayland_null_surface* surface = wayland_null_surface_of ( client, wayland_get ( body, size, at ), wayland_kind::SURFACE );

		wayland_null_object ( client, role, wayland_kind::XDG_SURFACE );

		if ( surface ) {

			surface->role = role;
			surface->configured = false;

		}

		return;

	}

	if ( kind == wayland_kind::XDG_SURFACE ) {

		wayland_null_surface* surface = wayland_null_surface_of ( client, object, kind );

		if ( opcode == 1 ) {

			uint32_t toplevel = wayland_get ( body, size, at );

			wayland_null_object ( client, toplevel, wayland_kind::TOPLEVEL );

			if ( surface )
				surface->toplevel = toplevel;

		} else if ( opcode == 4 && surface ) {

			surface->acked = wayland_get ( body, size, at ) == surface->serial;

		} else if ( opcode == 0 && surface ) {

			surface->role = 0;

		}

		return;

	}

	if ( kind == wayland_kind::TOPLEVEL ) {

		wayland_null_surface* surface = wayland_null_surface_of ( client, object, kind );

		if ( !surface )
			return;

		if ( opcode == 0 ) {

			surface->toplevel = 0;
			surface->configured = false;
			surface->icon.clear ( );
			surface->icon_size = 0;
			surface->icon_waiting = false;

		} else if ( opcode == 2 ) {

			surface->title = wayland_get_text ( body, size, at );

		} else if ( opcode == 5 || opcode == 6 ) {

			surface->moves += opcode == 5 ? 1 : 0;
			surface->resizes += opcode == 6 ? 1 : 0;

		} else if ( opcode == 9 || opcode == 11 ) {

			wayland_null_configure ( client, *surface, WAYLAND_NULL_WIDTH, WAYLAND_NULL_HEIGHT, opcode == 9 ? WAYLAND_STATE_MAXIMIZED : WAYLAND_STATE_FULLSCREEN );

		} else if ( opcode == 10 || opcode == 12 ) {

			wayland_null_configure ( client, *surface, 0, 0, 0 );

		}

	}

}

void os::wayland_null_bind ( wayland_null_server& server, wayland_null_client& client, uint32_t name, uint32_t version, uint32_t id ) {

	const wayland_kind kinds [ WAYLAND_NULL_GLOBALS ] = { wayland_kind::COMPOSITOR, wayland_kind::SHM, wayland_kind::WM_BASE, wayland_kind::SEAT, wayland_kind::OUTPUT, wayland_kind::DATA_MANAGER, wayland_kind::VIEWPORTER, wayland_kind::FRACTIONS, wayland_kind::ICONS, wayland_kind::TEXT_MANAGER, wayland_kind::XDG_OUTPUTS, wayland_kind::PRIMARY_MANAGER, wayland_kind::TABLETS, wayland_kind::RELATIVES, wayland_kind::CONSTRAINTS };

	if ( name == WAYLAND_NULL_OUTPUT_GLOBAL || name >= WAYLAND_NULL_OUTPUT_FIRST ) {

		wayland_null_output_bind ( server, client, name, version, id );

		return;

	}

	if ( name < 1 || name > WAYLAND_NULL_GLOBALS )
		return;

	wayland_kind kind = kinds [ name - 1 ];
	int32_t started = 0;

	wayland_null_object ( client, id, kind );

	if ( kind == wayland_kind::COMPOSITOR ) {

		client.compositor_version = version;

	} else if ( kind == wayland_kind::ICONS ) {

		for ( uint32_t size = 32; size >= 16; size /= 2 ) {

			started = wayland_null_begin ( client, id, 0 );
			wayland_put ( client.out, size );
			wayland_end ( client.out, started );

		}

		started = wayland_null_begin ( client, id, 1 );
		wayland_end ( client.out, started );

	} else if ( kind == wayland_kind::SHM ) {

		for ( uint32_t format = 0; format < 2; format++ ) {

			started = wayland_null_begin ( client, id, 0 );
			wayland_put ( client.out, format );
			wayland_end ( client.out, started );

		}

	} else if ( kind == wayland_kind::SEAT ) {

		started = wayland_null_begin ( client, id, 0 );
		wayland_put ( client.out, WAYLAND_SEAT_POINTER | WAYLAND_SEAT_KEYBOARD | WAYLAND_SEAT_TOUCH );
		wayland_end ( client.out, started );

	}

}

void os::wayland_null_commit ( wayland_null_server& server, wayland_null_client& client, wayland_null_surface& surface ) {

	if ( !surface.entered && !client.outputs.empty ( ) ) {

		const wayland_null_bound* home = wayland_null_bound_of ( client, WAYLAND_NULL_OUTPUT_GLOBAL );

		wayland_null_surface_enter ( client, surface, home ? home->id : client.outputs [ 0 ].id );

		if ( client.compositor_version >= 6 ) {

			int32_t told = wayland_null_begin ( client, surface.id, 2 );
			wayland_put ( client.out, static_cast < uint32_t > ( server.output_scale ) );
			wayland_end ( client.out, told );

		}

	}

	if ( surface.toplevel != 0 && !surface.configured ) {

		surface.configured = true;
		wayland_null_configure ( client, surface, 0, 0, 0 );

	}

	if ( surface.icon_waiting ) {

		surface.icon_waiting = false;
		surface.icon = surface.icon_next;
		surface.icon_size = surface.icon_next_size;

	}

	if ( !surface.attached )
		return;

	surface.attached = false;

	if ( surface.pending == 0 ) {

		surface.pixels.clear ( );
		surface.width = 0;
		surface.height = 0;

		return;

	}

	int32_t width = 0;
	int32_t height = 0;

	if ( !wayland_null_buffer_read ( client, surface.pending, surface.pixels, width, height ) )
		return;

	surface.width = width;
	surface.height = height;
	surface.commits++;

	int32_t started = wayland_null_begin ( client, surface.pending, 0 );

	wayland_end ( client.out, started );

}

bool os::wayland_null_buffer_read ( const wayland_null_client& client, uint32_t id, stock::list < uint32_t >& out, int32_t& width, int32_t& height ) {

	const wayland_null_buffer* buffer = nullptr;
	const wayland_null_pool* pool = nullptr;

	for ( const wayland_null_buffer& one : client.buffers )
		if ( one.id == id )
			buffer = &one;

	for ( const wayland_null_pool& one : client.pools )
		if ( buffer && one.id == buffer->pool )
			pool = &one;

	if ( !buffer || !pool || !pool->bytes || buffer->width <= 0 || buffer->height <= 0 || buffer->stride < buffer->width * 4 )
		return false;

	if ( static_cast < int64_t > ( buffer->offset ) + static_cast < int64_t > ( buffer->stride ) * buffer->height > pool->size )
		return false;

	width = buffer->width;
	height = buffer->height;
	out.resize ( buffer->width * buffer->height );

	for ( int32_t y = 0; y < buffer->height; y++ )
		stock::bytes_copy ( out.data ( ) + static_cast < int64_t > ( y ) * buffer->width, pool->bytes + buffer->offset + static_cast < int64_t > ( y ) * buffer->stride, static_cast < int64_t > ( buffer->width ) * 4 );

	return true;

}

void os::wayland_null_text_request ( wayland_null_client& client, wayland_kind kind, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::TEXT_MANAGER ) {

		if ( opcode != 1 )
			return;

		client.text_input = wayland_get ( body, size, at );
		wayland_null_object ( client, client.text_input, wayland_kind::TEXT_INPUT );

		if ( client.keyboard_focus != 0 ) {

			int32_t started = wayland_null_begin ( client, client.text_input, 0 );

			wayland_put ( client.out, client.keyboard_focus );
			wayland_end ( client.out, started );

		}

		return;

	}

	if ( opcode == 0 ) {

		client.text_input = 0;
		client.text_enabled = false;

	} else if ( opcode == 1 || opcode == 2 ) {

		client.text_asked = opcode == 1;

	} else if ( opcode == 6 ) {

		for ( int32_t& side : client.text_asked_area )
			side = static_cast < int32_t > ( wayland_get ( body, size, at ) );

	} else if ( opcode == 7 ) {

		client.text_enabled = client.text_asked;
		client.text_commits++;

		for ( int32_t i = 0; i < 4; i++ )
			client.text_area [ i ] = client.text_asked_area [ i ];

	}

}

void os::wayland_null_text_send ( wayland_null_client& client, const wayland_null_order& order ) {

	if ( client.text_input == 0 )
		return;

	int32_t started = wayland_null_begin ( client, client.text_input, order.kind == WAYLAND_NULL_PREEDIT ? 2u : 3u );

	wayland_put_text ( client.out, order.words.get ( ), order.words.size ( ) );

	if ( order.kind == WAYLAND_NULL_PREEDIT ) {

		wayland_put ( client.out, static_cast < uint32_t > ( order.first ) );
		wayland_put ( client.out, static_cast < uint32_t > ( order.first ) );

	}

	wayland_end ( client.out, started );
	started = wayland_null_begin ( client, client.text_input, 5 );
	wayland_put ( client.out, client.text_commits );
	wayland_end ( client.out, started );

}

void os::wayland_null_icon_request ( wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::ICONS && opcode == 1 ) {

		wayland_null_icon made;

		made.id = wayland_get ( body, size, at );
		wayland_null_object ( client, made.id, wayland_kind::ICON );
		client.icons.push ( stock::move ( made ) );

		return;

	}

	if ( kind == wayland_kind::ICONS && opcode == 2 ) {

		wayland_null_surface* surface = wayland_null_surface_of ( client, wayland_get ( body, size, at ), wayland_kind::TOPLEVEL );
		uint32_t icon = wayland_get ( body, size, at );

		if ( !surface )
			return;

		surface->icon_waiting = true;
		surface->icon_next.clear ( );
		surface->icon_next_size = 0;

		for ( const wayland_null_icon& one : client.icons ) {

			if ( one.id != icon )
				continue;

			for ( uint32_t buffer : one.buffers ) {

				stock::list < uint32_t > pixels;
				int32_t width = 0;
				int32_t height = 0;

				if ( wayland_null_buffer_read ( client, buffer, pixels, width, height ) && width == height && width > surface->icon_next_size ) {

					surface->icon_next = stock::move ( pixels );
					surface->icon_next_size = width;

				}

			}

		}

		return;

	}

	for ( int32_t i = 0; i < client.icons.count ( ); i++ ) {

		if ( client.icons [ i ].id != object )
			continue;

		if ( opcode == 2 )
			client.icons [ i ].buffers.push ( wayland_get ( body, size, at ) );
		else if ( opcode == 0 )
			client.icons.remove ( i );

		return;

	}

}

void os::wayland_null_configure ( wayland_null_client& client, wayland_null_surface& surface, int32_t width, int32_t height, uint32_t states ) {

	if ( surface.toplevel == 0 || surface.role == 0 )
		return;

	int32_t started = wayland_null_begin ( client, surface.toplevel, 0 );
	int32_t count = 0;

	for ( uint32_t bit = 0; bit < 31; bit++ )
		count += ( states & ( 1u << bit ) ) != 0 ? 1 : 0;

	wayland_put ( client.out, static_cast < uint32_t > ( width ) );
	wayland_put ( client.out, static_cast < uint32_t > ( height ) );
	wayland_put ( client.out, static_cast < uint32_t > ( count * 4 ) );

	for ( uint32_t bit = 0; bit < 31; bit++ )
		if ( ( states & ( 1u << bit ) ) != 0 )
			wayland_put ( client.out, bit + 1 );

	wayland_end ( client.out, started );
	surface.serial = client.serial++;
	surface.acked = false;
	started = wayland_null_begin ( client, surface.role, 0 );
	wayland_put ( client.out, surface.serial );
	wayland_end ( client.out, started );

}

void os::wayland_null_keyboard ( wayland_null_client& client ) {

	int32_t size = stock::length ( wayland_null_keymap ) + 1;
	int32_t file = wayland_memory ( size );

	if ( file < 0 )
		return;

	linux_call ( LINUX_CALL_PWRITE, file, wayland_null_keymap, size, 0 );

	int32_t started = wayland_null_begin ( client, client.keyboard, 0 );

	wayland_put ( client.out, WAYLAND_KEYMAP_XKB );
	wayland_put ( client.out, static_cast < uint32_t > ( size ) );
	wayland_end ( client.out, started );
	client.out_files.push ( file );
	started = wayland_null_begin ( client, client.keyboard, 5 );
	wayland_put ( client.out, 25 );
	wayland_put ( client.out, 600 );
	wayland_end ( client.out, started );

}

void os::wayland_null_data ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::DATA_OFFER && wayland_null_drag_request ( server, client, object, opcode, body, size ) )
		return;

	if ( kind == wayland_kind::DATA_MANAGER ) {

		uint32_t id = wayland_get ( body, size, at );

		if ( opcode == 0 ) {

			wayland_null_source made;

			made.id = id;
			wayland_null_object ( client, id, wayland_kind::DATA_SOURCE );
			client.sources.push ( stock::move ( made ) );

		} else if ( opcode == 1 ) {

			wayland_null_object ( client, id, wayland_kind::DATA_DEVICE );
			client.data_device = id;
			wayland_null_offer_send ( server, client );

		}

		return;

	}

	if ( kind == wayland_kind::DATA_SOURCE ) {

		for ( int32_t i = 0; i < client.sources.count ( ); i++ ) {

			if ( client.sources [ i ].id != object )
				continue;

			if ( opcode == 0 ) {

				client.sources [ i ].kinds.push ( wayland_get_text ( body, size, at ) );

			} else if ( opcode == 1 ) {

				client.sources.remove ( i );

				if ( !server.selection.ours && server.selection.socket == client.socket && server.selection.source == object )
					wayland_null_select ( server, -1, 0, stock::list < stock::text > ( ), stock::text ( ), false );

			}

			return;

		}

		return;

	}

	if ( kind == wayland_kind::DATA_DEVICE ) {

		if ( opcode == 1 ) {

			uint32_t source = wayland_get ( body, size, at );
			const wayland_null_source* found = nullptr;
			stock::list < stock::text > kinds;

			for ( const wayland_null_source& one : client.sources )
				if ( one.id == source )
					found = &one;

			if ( found )
				kinds = found->kinds;

			wayland_null_select ( server, found ? client.socket : -1, found ? source : 0u, kinds, stock::text ( ), false );

		} else if ( opcode == 2 ) {

			client.data_device = 0;

		}

		return;

	}

	if ( opcode == 1 ) {

		stock::text mime = wayland_get_text ( body, size, at );

		if ( client.files.empty ( ) )
			return;

		int32_t file = client.files [ 0 ];

		client.files.remove ( 0 );
		wayland_null_receive ( server, mime, file );

	} else if ( opcode == 2 ) {

		int32_t found = client.offers.find ( object );

		if ( found >= 0 )
			client.offers.remove ( found );

	}

}

void os::wayland_null_select ( wayland_null_server& server, int32_t socket, uint32_t source, const stock::list < stock::text >& kinds, const stock::text& words, bool ours ) {

	wayland_null_selection& now = server.selection;

	if ( !now.ours && now.socket >= 0 && ( now.socket != socket || now.source != source ) ) {

		wayland_null_client* before = wayland_null_client_of ( server, now.socket );

		if ( before ) {

			int32_t started = wayland_null_begin ( *before, now.source, 2 );

			wayland_end ( before->out, started );

		}

	}

	now.socket = ours ? -1 : socket;
	now.source = ours ? 0u : source;
	now.ours = ours;
	now.kinds = kinds;
	now.words = words;

	for ( wayland_null_client& one : server.clients )
		wayland_null_offer_send ( server, one );

}

void os::wayland_null_offer_send ( wayland_null_server& server, wayland_null_client& client ) {

	if ( client.data_device == 0 )
		return;

	uint32_t offer = 0;
	int32_t started = 0;

	if ( server.selection.ours || server.selection.socket >= 0 ) {

		offer = client.next_offer++;
		client.offers.push ( offer );
		started = wayland_null_begin ( client, client.data_device, 0 );
		wayland_put ( client.out, offer );
		wayland_end ( client.out, started );

		for ( const stock::text& kind : server.selection.kinds ) {

			started = wayland_null_begin ( client, offer, 0 );
			wayland_put_text ( client.out, kind.get ( ), kind.size ( ) );
			wayland_end ( client.out, started );

		}

	}

	started = wayland_null_begin ( client, client.data_device, 5 );
	wayland_put ( client.out, offer );
	wayland_end ( client.out, started );

}

void os::wayland_null_receive ( wayland_null_server& server, const stock::text& kind, int32_t file ) {

	wayland_null_selection& now = server.selection;
	wayland_null_client* owner = !now.ours && now.socket >= 0 ? wayland_null_client_of ( server, now.socket ) : nullptr;

	if ( now.ours ) {

		wayland_pipe_write ( file, now.words.get ( ), now.words.size ( ), WAYLAND_COPY_WAIT );
		linux_call ( LINUX_CALL_CLOSE, file );

		return;

	}

	if ( !owner ) {

		linux_call ( LINUX_CALL_CLOSE, file );

		return;

	}

	int32_t started = wayland_null_begin ( *owner, now.source, 1 );

	wayland_put_text ( owner->out, kind.get ( ), kind.size ( ) );
	wayland_end ( owner->out, started );
	owner->out_files.push ( file );

}

void os::wayland_null_scale_request ( wayland_null_server& server, wayland_null_client& client, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( ( kind == wayland_kind::VIEWPORTER || kind == wayland_kind::FRACTIONS ) && opcode == 1 ) {

		uint32_t id = wayland_get ( body, size, at );
		wayland_null_surface* surface = wayland_null_surface_of ( client, wayland_get ( body, size, at ), wayland_kind::SURFACE );
		bool viewing = kind == wayland_kind::VIEWPORTER;

		wayland_null_object ( client, id, viewing ? wayland_kind::VIEWPORT : wayland_kind::FRACTION );

		if ( !surface )
			return;

		if ( viewing ) {

			surface->viewport = id;

			return;

		}

		surface->fraction = id;

		int32_t started = wayland_null_begin ( client, id, 0 );

		wayland_put ( client.out, static_cast < uint32_t > ( server.fraction ) );
		wayland_end ( client.out, started );

		return;

	}

	wayland_null_surface* surface = wayland_null_surface_of ( client, object, kind );

	if ( !surface )
		return;

	if ( kind == wayland_kind::VIEWPORT && opcode == 2 ) {

		surface->destination_width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		surface->destination_height = static_cast < int32_t > ( wayland_get ( body, size, at ) );

	} else if ( kind == wayland_kind::VIEWPORT && opcode == 0 ) {

		surface->viewport = 0;
		surface->destination_width = 0;
		surface->destination_height = 0;

	} else if ( kind == wayland_kind::FRACTION && opcode == 0 ) {

		surface->fraction = 0;

	}

}

void os::wayland_null_scale_send ( wayland_null_server& server, wayland_null_client& client ) {

	int32_t started = 0;

	wayland_null_output_scaled ( server, client );

	for ( const wayland_null_surface& surface : client.surfaces ) {

		if ( surface.fraction != 0 ) {

			started = wayland_null_begin ( client, surface.fraction, 0 );
			wayland_put ( client.out, static_cast < uint32_t > ( server.fraction ) );
			wayland_end ( client.out, started );

		}

		if ( surface.entered && client.compositor_version >= 6 ) {

			started = wayland_null_begin ( client, surface.id, 2 );
			wayland_put ( client.out, static_cast < uint32_t > ( server.output_scale ) );
			wayland_end ( client.out, started );

		}

	}

}

os::wayland_null_client* os::wayland_null_client_of ( wayland_null_server& server, int32_t socket ) {

	for ( wayland_null_client& one : server.clients )
		if ( one.socket == socket )
			return &one;

	return nullptr;

}

void os::wayland_null_order_run ( wayland_null_server& server, const wayland_null_order& order ) {

	if ( order.kind == WAYLAND_NULL_SELECT ) {

		stock::list < stock::text > kinds;

		for ( int32_t i = 0; i < WAYLAND_TEXT_KINDS; i++ )
			if ( ( order.first & ( 1 << i ) ) != 0 )
				kinds.push ( stock::text ( wayland_text_kinds [ i ] ) );

		wayland_null_select ( server, -1, 0, kinds, order.words, true );

		return;

	}

	if ( order.kind == WAYLAND_NULL_PASTE ) {

		wayland_null_receive ( server, order.words, order.first );

		return;

	}

	if ( order.kind == WAYLAND_NULL_SCALE ) {

		server.fraction = order.first;
		server.output_scale = order.second;

		for ( wayland_null_client& one : server.clients )
			wayland_null_scale_send ( server, one );

		return;

	}

	if ( order.kind == WAYLAND_NULL_OUTPUT || order.kind == WAYLAND_NULL_OUTPUT_GONE || order.kind == WAYLAND_NULL_ENTER ) {

		wayland_null_output_order ( server, order );

		return;

	}

	if ( order.kind == WAYLAND_NULL_PRIMARY_SELECT || order.kind == WAYLAND_NULL_PRIMARY_PASTE ) {

		wayland_null_primary_order ( server, order );

		return;

	}

	if ( order.kind >= WAYLAND_NULL_DRAG && order.kind <= WAYLAND_NULL_DRAG_LEAVE ) {

		wayland_null_drag_order ( server, order );

		return;

	}

	wayland_null_client* client = wayland_null_owner ( server, order.surface );

	if ( !client )
		return;

	wayland_null_surface* surface = wayland_null_surface_of ( *client, order.surface, wayland_kind::SURFACE );
	int32_t started = 0;
	uint32_t time = static_cast < uint32_t > ( clock_now ( ) / 1000000ll );

	if ( !surface )
		return;

	if ( order.kind == WAYLAND_NULL_OFFER ) {

		wayland_null_configure ( *client, *surface, order.first, order.second, order.third != 0 ? WAYLAND_STATE_MAXIMIZED : 0u );

		return;

	}

	if ( order.kind == WAYLAND_NULL_PREEDIT || order.kind == WAYLAND_NULL_COMMIT_TEXT ) {

		wayland_null_text_send ( *client, order );

		return;

	}

	if ( order.kind == WAYLAND_NULL_FINGER || order.kind == WAYLAND_NULL_STYLUS ) {

		wayland_null_contacts_order ( *client, order, time );

		return;

	}

	if ( order.kind == WAYLAND_NULL_TURN ) {

		wayland_null_relative_order ( *client, order, time );

		return;

	}

	if ( order.kind == WAYLAND_NULL_CLOSE ) {

		if ( surface->toplevel != 0 ) {

			started = wayland_null_begin ( *client, surface->toplevel, 1 );
			wayland_end ( client->out, started );

		}

		return;

	}

	if ( order.kind == WAYLAND_NULL_KEY && client->keyboard != 0 ) {

		if ( client->keyboard_focus != order.surface ) {

			client->keyboard_focus = order.surface;
			started = wayland_null_begin ( *client, client->keyboard, 1 );
			wayland_put ( client->out, client->serial++ );
			wayland_put ( client->out, order.surface );
			wayland_put ( client->out, 0 );
			wayland_end ( client->out, started );

			if ( client->text_input != 0 ) {

				started = wayland_null_begin ( *client, client->text_input, 0 );
				wayland_put ( client->out, order.surface );
				wayland_end ( client->out, started );

			}

		}

		started = wayland_null_begin ( *client, client->keyboard, 3 );
		wayland_put ( client->out, client->serial++ );
		wayland_put ( client->out, time );
		wayland_put ( client->out, static_cast < uint32_t > ( order.first ) );
		wayland_put ( client->out, order.second != 0 ? 1u : 0u );
		wayland_end ( client->out, started );

		if ( static_cast < uint32_t > ( order.first ) == WAYLAND_NULL_SHIFT ) {

			client->modifiers = order.second != 0 ? 1u : 0u;
			started = wayland_null_begin ( *client, client->keyboard, 4 );
			wayland_put ( client->out, client->serial++ );
			wayland_put ( client->out, client->modifiers );
			wayland_put ( client->out, 0 );
			wayland_put ( client->out, 0 );
			wayland_put ( client->out, 0 );
			wayland_end ( client->out, started );

		}

		return;

	}

	if ( client->pointer == 0 )
		return;

	if ( order.kind == WAYLAND_NULL_POINT ) {

		bool entering = client->pointer_focus != order.surface;

		if ( !entering && client->locked == order.surface )
			return;

		client->pointer_focus = order.surface;
		started = wayland_null_begin ( *client, client->pointer, entering ? 0u : 2u );

		if ( entering ) {

			wayland_put ( client->out, client->serial++ );
			wayland_put ( client->out, order.surface );

		} else {

			wayland_put ( client->out, time );

		}

		wayland_put ( client->out, static_cast < uint32_t > ( order.first * 256 ) );
		wayland_put ( client->out, static_cast < uint32_t > ( order.second * 256 ) );
		wayland_end ( client->out, started );

	} else if ( order.kind == WAYLAND_NULL_BUTTON ) {

		started = wayland_null_begin ( *client, client->pointer, 3 );
		wayland_put ( client->out, client->serial++ );
		wayland_put ( client->out, time );
		wayland_put ( client->out, static_cast < uint32_t > ( order.first ) );
		wayland_put ( client->out, order.second != 0 ? 1u : 0u );
		wayland_end ( client->out, started );

	} else if ( order.kind == WAYLAND_NULL_WHEEL ) {

		started = wayland_null_begin ( *client, client->pointer, 4 );
		wayland_put ( client->out, time );
		wayland_put ( client->out, 0 );
		wayland_put ( client->out, static_cast < uint32_t > ( order.first ) );
		wayland_end ( client->out, started );

	} else {

		return;

	}

	started = wayland_null_begin ( *client, client->pointer, 5 );
	wayland_end ( client->out, started );

}

void os::wayland_null_flush ( wayland_null_client& client ) {

	int64_t done = 0;

	while ( done < client.out.count ( ) && client.socket >= 0 ) {

		int32_t count = done == 0 ? stock::min ( client.out_files.count ( ), WAYLAND_FILES_MOST ) : 0;
		int64_t sent = wayland_send ( client.socket, client.out.data ( ) + done, client.out.count ( ) - done, client.out_files.data ( ), count );

		if ( sent == -LINUX_EAGAIN ) {

			linux_poll wait;
			linux_time span = linux_span ( WAYLAND_NULL_TICK );

			wait.file = client.socket;
			wait.wanted = LINUX_POLL_OUT;
			linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 );

			continue;

		}

		if ( sent <= 0 )
			break;

		for ( int32_t i = 0; i < count; i++ )
			linux_call ( LINUX_CALL_CLOSE, client.out_files [ i ] );

		for ( int32_t i = 0; i < count; i++ )
			client.out_files.remove ( 0 );

		done += sent;

	}

	client.out.clear ( );

}

void os::wayland_null_drop ( wayland_null_client& client ) {

	for ( wayland_null_pool& pool : client.pools )
		if ( pool.bytes )
			linux_call ( LINUX_CALL_MUNMAP, pool.bytes, pool.size );

	for ( int32_t file : client.files )
		linux_call ( LINUX_CALL_CLOSE, file );

	for ( int32_t file : client.out_files )
		linux_call ( LINUX_CALL_CLOSE, file );

	if ( client.socket >= 0 )
		linux_call ( LINUX_CALL_CLOSE, client.socket );

	client.pools.clear ( );
	client.files.clear ( );
	client.out_files.clear ( );
	client.socket = -1;

}

os::wayland_null_surface* os::wayland_null_surface_of ( wayland_null_client& client, uint32_t id, wayland_kind kind ) {

	for ( wayland_null_surface& one : client.surfaces )
		if ( ( kind == wayland_kind::SURFACE && one.id == id ) || ( kind == wayland_kind::XDG_SURFACE && one.role == id ) || ( kind == wayland_kind::TOPLEVEL && one.toplevel == id ) || ( kind == wayland_kind::VIEWPORT && one.viewport == id ) || ( kind == wayland_kind::FRACTION && one.fraction == id ) )
			return &one;

	return nullptr;

}

os::wayland_null_client* os::wayland_null_owner ( wayland_null_server& server, uint32_t surface ) {

	for ( wayland_null_client& client : server.clients )
		if ( wayland_null_surface_of ( client, surface, wayland_kind::SURFACE ) )
			return &client;

	return nullptr;

}

bool os::wayland_null_push ( const wayland_null_order& order ) {

	wayland_null_server* server = wayland_null_now.server;

	if ( !server )
		return false;

	stock::spin_hold hold ( server->lock );
	uint64_t one = 1;

	server->orders.push ( order );
	server->asked.add ( 1 );
	linux_call ( LINUX_CALL_WRITE, server->wake, &one, sizeof ( one ) );

	return true;

}

bool os::wayland_null_settle ( ) {

	wayland_null_server* server = wayland_null_now.server;

	if ( !server )
		return false;

	int64_t until = clock_now ( ) + WAYLAND_NULL_WAIT;

	while ( server->done.load ( ) < server->asked.load ( ) ) {

		if ( clock_now ( ) > until )
			return false;

		clock_rest ( 1000000 );

	}

	return true;

}

#endif