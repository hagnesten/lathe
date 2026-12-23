#include "os/linux/wayland/wayland.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/wayland_primary/wayland_primary.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/linux/wayland_outputs/wayland_outputs.h"
#include "os/linux/wayland_icon/wayland_icon.h"
#include "os/linux/wayland_text/wayland_text.h"
#include "os/linux/wayland_contacts/wayland_contacts.h"
#include "os/linux/wayland_relative/wayland_relative.h"
#include "os/linux/window/window.h"
#include "os/window/keysyms/keysyms.h"
#include "os/window/keys/keys.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/window/monitors/monitors.h"
#include "os/process/environment/environment.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

constinit const uint32_t os::wayland_shapes [ WAYLAND_SHAPES ] = { 1u, 9u, 4u, 26u, 27u, 29u, 28u, 13u, 8u, 6u, 5u, 15u, 1u };

bool os::wayland_place ( stock::text& path ) {

	stock::text display;
	stock::text off;

	path = stock::text ( );

	if ( environment_get ( WAYLAND_OFF, off ) && !off.empty ( ) && off != "0" )
		return false;

	if ( !environment_get ( "WAYLAND_DISPLAY", display ) || display.empty ( ) )
		return false;

	if ( display [ 0 ] == '/' ) {

		path = display;

	} else {

		stock::text runtime;

		if ( !environment_get ( "XDG_RUNTIME_DIR", runtime ) || runtime.empty ( ) )
			return false;

		path = stock::path_join ( runtime, display );

	}

	return path.size ( ) < LINUX_LOCAL_PATH_ROOM - 1;

}

bool os::wayland_available ( ) {

	stock::text path;

	return wayland_place ( path ) && file_exists ( path );

}

bool os::wayland_connect ( wayland_link& link, stock::text& why ) {

	stock::text path;

	if ( !wayland_place ( path ) ) {

		why = stock::text ( "WAYLAND_DISPLAY names no compositor" );

		return false;

	}

	int64_t socket = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC, 0 );

	if ( linux_failed ( socket ) ) {

		why = stock::text ( "no socket for the compositor" );

		return false;

	}

	linux_local_address address;

	stock::bytes_copy ( address.path, path.get ( ), path.size ( ) );

	if ( linux_failed ( linux_call ( LINUX_CALL_CONNECT, socket, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + path.size ( ) + 1 ) ) ) {

		linux_call ( LINUX_CALL_CLOSE, socket );
		why = stock::text ( "the compositor does not answer" );

		return false;

	}

	linux_call ( LINUX_CALL_FCNTL, socket, LINUX_F_SETFL, LINUX_O_NONBLOCK );
	link.socket = static_cast < int32_t > ( socket );
	link.kinds.fill ( 2, 0 );
	link.kinds [ 1 ] = static_cast < uint8_t > ( wayland_kind::DISPLAY );
	link.registry = wayland_new ( link, wayland_kind::REGISTRY );

	int32_t at = wayland_begin ( link, WAYLAND_DISPLAY_OBJECT, 1 );

	wayland_put ( link.out, link.registry );
	wayland_end ( link.out, at );

	if ( !wayland_roundtrip ( link ) ) {

		why = link.problem.empty ( ) ? stock::text ( "the compositor sent no globals" ) : link.problem;
		wayland_disconnect ( link );

		return false;

	}

	uint32_t version = 0;

	link.compositor = wayland_bind ( link, "wl_compositor", WAYLAND_COMPOSITOR_MOST, wayland_kind::COMPOSITOR, link.compositor_version );
	link.shm = wayland_bind ( link, "wl_shm", 1, wayland_kind::SHM, version );
	link.wm = wayland_bind ( link, "xdg_wm_base", 1, wayland_kind::WM_BASE, version );
	link.seat = wayland_bind ( link, "wl_seat", WAYLAND_SEAT_MOST, wayland_kind::SEAT, version );
	wayland_scale_start ( link );
	wayland_outputs_start ( link );
	wayland_icon_start ( link );
	link.shapes = wayland_bind ( link, "wp_cursor_shape_manager_v1", 1, wayland_kind::SHAPES, version );
	link.data_manager = wayland_bind ( link, "wl_data_device_manager", WAYLAND_DATA_MOST, wayland_kind::DATA_MANAGER, link.data_version );
	wayland_clipboard_start ( link );
	wayland_primary_start ( link );
	wayland_text_start ( link );
	wayland_contacts_start ( link );
	wayland_relative_start ( link );

	if ( link.compositor == 0 || link.shm == 0 || link.wm == 0 ) {

		why = stock::text ( "the compositor offers no wl_compositor, wl_shm or xdg_wm_base" );
		wayland_disconnect ( link );

		return false;

	}

	if ( !wayland_roundtrip ( link ) || !wayland_roundtrip ( link ) ) {

		why = link.problem.empty ( ) ? stock::text ( "the compositor stopped answering" ) : link.problem;
		wayland_disconnect ( link );

		return false;

	}

	link.outputs_ready = true;

	return true;

}

void os::wayland_disconnect ( wayland_link& link ) {

	if ( link.socket >= 0 )
		linux_call ( LINUX_CALL_CLOSE, link.socket );

	for ( int32_t file : link.in_files )
		linux_call ( LINUX_CALL_CLOSE, file );

	for ( int32_t file : link.out_files )
		linux_call ( LINUX_CALL_CLOSE, file );

	link.in_files.clear ( );
	link.out_files.clear ( );
	link.socket = -1;
	link.broken = true;

}

int64_t os::wayland_send ( int32_t socket, const uint8_t* bytes, int64_t size, const int32_t* files, int32_t count ) {

	linux_io_piece piece;
	linux_message message;
	uint64_t control [ WAYLAND_CONTROL_WORDS ] = { };

	piece.base = const_cast < uint8_t* > ( bytes );
	piece.size = static_cast < uint64_t > ( size );
	message.pieces = &piece;
	message.piece_count = 1;

	if ( files && count > 0 && count <= WAYLAND_FILES_MOST ) {

		uint8_t* head = reinterpret_cast < uint8_t* > ( control );
		uint64_t length = 16 + static_cast < uint64_t > ( count ) * 4;
		int32_t level = LINUX_SOL_SOCKET;
		int32_t type = LINUX_SCM_RIGHTS;

		stock::bytes_copy ( head, &length, 8 );
		stock::bytes_copy ( head + 8, &level, 4 );
		stock::bytes_copy ( head + 12, &type, 4 );
		stock::bytes_copy ( head + 16, files, static_cast < int64_t > ( count ) * 4 );
		message.control = control;
		message.control_size = ( length + 7 ) & ~7ull;

	}

	for ( ;; ) {

		int64_t sent = linux_call ( LINUX_CALL_SENDMSG, socket, &message, LINUX_MSG_NOSIGNAL | LINUX_MSG_DONTWAIT );

		if ( sent != -LINUX_EINTR )
			return sent;

	}

}

int64_t os::wayland_receive ( int32_t socket, uint8_t* into, int64_t room, stock::list < int32_t >& files ) {

	linux_io_piece piece;
	linux_message message;
	uint64_t control [ WAYLAND_CONTROL_WORDS ] = { };
	int64_t got = 0;

	piece.base = into;
	piece.size = static_cast < uint64_t > ( room );
	message.pieces = &piece;
	message.piece_count = 1;
	message.control = control;
	message.control_size = sizeof ( control );

	do
		got = linux_call ( LINUX_CALL_RECVMSG, socket, &message, LINUX_MSG_CMSG_CLOEXEC | LINUX_MSG_DONTWAIT );
	while ( got == -LINUX_EINTR );

	if ( got < 0 )
		return got;

	const uint8_t* head = reinterpret_cast < const uint8_t* > ( control );
	uint64_t at = 0;

	while ( at + 16 <= message.control_size && at + 16 <= sizeof ( control ) ) {

		uint64_t length = 0;
		int32_t level = 0;
		int32_t type = 0;

		stock::bytes_copy ( &length, head + at, 8 );
		stock::bytes_copy ( &level, head + at + 8, 4 );
		stock::bytes_copy ( &type, head + at + 12, 4 );

		if ( length < 16 || at + length > message.control_size || at + length > sizeof ( control ) )
			break;

		if ( level == LINUX_SOL_SOCKET && type == LINUX_SCM_RIGHTS ) {

			for ( uint64_t i = 16; i + 4 <= length; i += 4 ) {

				int32_t file = -1;

				stock::bytes_copy ( &file, head + at + i, 4 );
				files.push ( file );

			}

		}

		at += ( length + 7 ) & ~7ull;

	}

	return got;

}

int32_t os::wayland_memory ( int64_t size ) {

	int64_t file = linux_call ( LINUX_CALL_MEMFD_CREATE, "lathe-frame", LINUX_MFD_CLOEXEC );

	if ( linux_failed ( file ) )
		return -1;

	if ( linux_failed ( linux_call ( LINUX_CALL_FTRUNCATE, file, size ) ) ) {

		linux_call ( LINUX_CALL_CLOSE, file );

		return -1;

	}

	return static_cast < int32_t > ( file );

}

uint32_t os::wayland_new ( wayland_link& link, wayland_kind kind ) {

	uint32_t id = link.next_id++;

	while ( link.kinds.count ( ) <= static_cast < int32_t > ( id ) )
		link.kinds.push ( 0 );

	link.kinds [ static_cast < int32_t > ( id ) ] = static_cast < uint8_t > ( kind );

	return id;

}

os::wayland_kind os::wayland_kind_of ( const wayland_link& link, uint32_t id ) {

	if ( id >= WAYLAND_SERVER_FIRST ) {

		for ( const wayland_offer& one : link.offers )
			if ( one.id == id )
				return one.primary ? wayland_kind::PRIMARY_OFFER : wayland_kind::DATA_OFFER;

		return wayland_kind::NONE;

	}

	return id < static_cast < uint32_t > ( link.kinds.count ( ) ) ? static_cast < wayland_kind > ( link.kinds [ static_cast < int32_t > ( id ) ] ) : wayland_kind::NONE;

}

int32_t os::wayland_begin ( wayland_link& link, uint32_t object, uint32_t opcode ) {

	int32_t at = link.out.count ( );

	wayland_put ( link.out, object );
	wayland_put ( link.out, opcode );

	return at;

}

void os::wayland_put ( stock::list < uint8_t >& out, uint32_t value ) {

	uint8_t bytes [ 4 ];

	stock::bytes_copy ( bytes, &value, 4 );
	out.add ( bytes, 4 );

}

void os::wayland_put_text ( stock::list < uint8_t >& out, const char* letters, int32_t size ) {

	if ( !letters ) {

		wayland_put ( out, 0 );

		return;

	}

	wayland_put ( out, static_cast < uint32_t > ( size + 1 ) );
	out.add ( reinterpret_cast < const uint8_t* > ( letters ), size );
	out.push ( 0 );

	while ( out.count ( ) % 4 != 0 )
		out.push ( 0 );

}

void os::wayland_end ( stock::list < uint8_t >& out, int32_t at ) {

	uint32_t word = 0;
	uint32_t size = static_cast < uint32_t > ( out.count ( ) - at );

	stock::bytes_copy ( &word, out.data ( ) + at + 4, 4 );
	word = ( word & 0xFFFFu ) | ( size << 16 );
	stock::bytes_copy ( out.data ( ) + at + 4, &word, 4 );

}

uint32_t os::wayland_get ( const uint8_t* body, int32_t size, int32_t& at ) {

	uint32_t value = 0;

	if ( at < 0 || at + 4 > size ) {

		at = size;

		return 0;

	}

	stock::bytes_copy ( &value, body + at, 4 );
	at += 4;

	return value;

}

stock::text os::wayland_get_text ( const uint8_t* body, int32_t size, int32_t& at ) {

	uint32_t length = wayland_get ( body, size, at );

	if ( length == 0 || static_cast < int64_t > ( at ) + length > size ) {

		at = length == 0 ? at : size;

		return stock::text ( );

	}

	stock::text made ( reinterpret_cast < const char* > ( body + at ), static_cast < int32_t > ( length - 1 ) );

	at += static_cast < int32_t > ( ( length + 3 ) & ~3u );

	return made;

}

bool os::wayland_flush ( wayland_link& link ) {

	if ( link.socket < 0 )
		return false;

	int64_t done = 0;

	while ( done < link.out.count ( ) ) {

		int32_t count = done == 0 ? stock::min ( link.out_files.count ( ), WAYLAND_FILES_MOST ) : 0;
		int64_t sent = wayland_send ( link.socket, link.out.data ( ) + done, link.out.count ( ) - done, link.out_files.data ( ), count );

		if ( sent == -LINUX_EAGAIN ) {

			linux_poll wait;
			linux_time span = linux_span ( WAYLAND_ROUND_WAIT );

			wait.file = link.socket;
			wait.wanted = LINUX_POLL_OUT;

			if ( linux_call ( LINUX_CALL_PPOLL, &wait, 1, &span, nullptr, 8 ) <= 0 ) {

				link.broken = true;

				return false;

			}

			continue;

		}

		if ( sent <= 0 ) {

			link.broken = true;

			return false;

		}

		for ( int32_t i = 0; i < count; i++ )
			linux_call ( LINUX_CALL_CLOSE, link.out_files [ i ] );

		for ( int32_t i = 0; i < count; i++ )
			link.out_files.remove ( 0 );

		done += sent;

	}

	link.out.clear ( );

	return true;

}

bool os::wayland_read ( wayland_link& link, int64_t nanoseconds ) {

	if ( link.socket < 0 )
		return false;

	linux_poll wait;
	linux_time span = linux_span ( nanoseconds < 0 ? 0 : nanoseconds );

	wait.file = link.socket;
	wait.wanted = LINUX_POLL_IN;

	if ( linux_call ( LINUX_CALL_PPOLL, &wait, 1, nanoseconds < 0 ? nullptr : &span, nullptr, 8 ) <= 0 )
		return true;

	uint8_t room [ WAYLAND_READ_ROOM ];

	for ( ;; ) {

		int64_t got = wayland_receive ( link.socket, room, WAYLAND_READ_ROOM, link.in_files );

		if ( got == -LINUX_EAGAIN )
			break;

		if ( got <= 0 ) {

			link.broken = true;

			return false;

		}

		link.in.add ( room, static_cast < int32_t > ( got ) );

	}

	return true;

}

void os::wayland_dispatch ( wayland_link& link ) {

	int32_t at = 0;

	while ( link.in.count ( ) - at >= WAYLAND_HEADER ) {

		uint32_t object = 0;
		uint32_t word = 0;

		stock::bytes_copy ( &object, link.in.data ( ) + at, 4 );
		stock::bytes_copy ( &word, link.in.data ( ) + at + 4, 4 );

		int32_t size = static_cast < int32_t > ( word >> 16 );

		if ( size < WAYLAND_HEADER || ( size & 3 ) != 0 ) {

			link.broken = true;
			at = link.in.count ( );

			break;

		}

		if ( link.in.count ( ) - at < size )
			break;

		stock::list < uint8_t > body;

		body.add ( link.in.data ( ) + at + WAYLAND_HEADER, size - WAYLAND_HEADER );
		at += size;
		wayland_event ( link, object, word & 0xFFFFu, body.data ( ), body.count ( ) );

	}

	int32_t kept = link.in.count ( ) - at;

	stock::bytes_move ( link.in.data ( ), link.in.data ( ) + at, kept );
	link.in.cut ( kept );

}

bool os::wayland_roundtrip ( wayland_link& link ) {

	if ( link.socket < 0 || link.broken )
		return false;

	link.round = wayland_new ( link, wayland_kind::CALLBACK );
	link.round_done = false;

	int32_t at = wayland_begin ( link, WAYLAND_DISPLAY_OBJECT, 0 );

	wayland_put ( link.out, link.round );
	wayland_end ( link.out, at );

	if ( !wayland_flush ( link ) )
		return false;

	int64_t until = clock_now ( ) + WAYLAND_ROUND_WAIT;

	for ( ;; ) {

		wayland_dispatch ( link );

		if ( link.round_done || link.broken )
			break;

		int64_t left = until - clock_now ( );

		if ( left <= 0 || !wayland_read ( link, left ) )
			return false;

	}

	return link.round_done && !link.broken;

}

uint32_t os::wayland_bind ( wayland_link& link, const char* interface, uint32_t most, wayland_kind kind, uint32_t& version ) {

	version = 0;

	for ( const wayland_global& one : link.globals ) {

		if ( one.interface != interface )
			continue;

		uint32_t id = wayland_new ( link, kind );
		int32_t at = wayland_begin ( link, link.registry, 0 );

		version = stock::min ( one.version, most );
		wayland_put ( link.out, one.name );
		wayland_put_text ( link.out, interface, stock::length ( interface ) );
		wayland_put ( link.out, version );
		wayland_put ( link.out, id );
		wayland_end ( link.out, at );

		return id;

	}

	return 0;

}

void os::wayland_event ( wayland_link& link, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	wayland_kind kind = wayland_kind_of ( link, object );
	int32_t at = 0;

	if ( wayland_contacts_event ( link, kind, object, opcode, body, size ) )
		return;

	if ( kind == wayland_kind::DISPLAY ) {

		if ( opcode == 0 ) {

			wayland_get ( body, size, at );
			wayland_get ( body, size, at );
			link.problem = wayland_get_text ( body, size, at );
			link.broken = true;

		}

		return;

	}

	if ( kind == wayland_kind::REGISTRY && opcode == 0 ) {

		wayland_global made;

		made.name = wayland_get ( body, size, at );
		made.interface = wayland_get_text ( body, size, at );
		made.version = wayland_get ( body, size, at );

		if ( link.compositor != 0 && made.interface == "wl_output" ) {

			wayland_output_bind ( link, made );
			wayland_flush ( link );

		}

		link.globals.push ( stock::move ( made ) );

		return;

	}

	if ( kind == wayland_kind::REGISTRY && opcode == 1 ) {

		uint32_t name = wayland_get ( body, size, at );

		for ( int32_t i = link.globals.count ( ) - 1; i >= 0; i-- )
			if ( link.globals [ i ].name == name )
				link.globals.remove ( i );

		wayland_output_gone ( link, name );

		return;

	}

	if ( kind == wayland_kind::SURFACE ) {

		wayland_surface_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::FRACTION ) {

		wayland_fraction_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::CALLBACK ) {

		if ( object == link.round )
			link.round_done = true;

		return;

	}

	if ( kind == wayland_kind::BUFFER && opcode == 0 ) {

		for ( wayland_view* view : link.views )
			for ( wayland_buffer& buffer : view->buffers )
				if ( buffer.id == object )
					buffer.busy = false;

		return;

	}

	if ( kind == wayland_kind::SEAT ) {

		wayland_seat_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::POINTER ) {

		wayland_pointer_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::RELATIVE ) {

		if ( object == link.hold.relative )
			wayland_relative_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::KEYBOARD ) {

		wayland_keyboard_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::DATA_DEVICE ) {

		wayland_device_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::DATA_OFFER ) {

		wayland_offer_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::DATA_SOURCE ) {

		wayland_source_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::PRIMARY_DEVICE ) {

		wayland_primary_device_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::PRIMARY_OFFER ) {

		wayland_primary_offer_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::PRIMARY_SOURCE ) {

		wayland_primary_source_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::TEXT_INPUT ) {

		wayland_text_event ( link, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::OUTPUT ) {

		wayland_output_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::XDG_OUTPUT ) {

		wayland_xdg_output_event ( link, object, opcode, body, size );

		return;

	}

	if ( kind == wayland_kind::WM_BASE && opcode == 0 ) {

		uint32_t serial = wayland_get ( body, size, at );
		int32_t started = wayland_begin ( link, link.wm, 3 );

		wayland_put ( link.out, serial );
		wayland_end ( link.out, started );
		wayland_flush ( link );

		return;

	}

	if ( kind == wayland_kind::XDG_SURFACE || kind == wayland_kind::TOPLEVEL )
		wayland_role_event ( link, kind, object, opcode, body, size );

}

void os::wayland_seat_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode != 0 )
		return;

	link.seat_abilities = wayland_get ( body, size, at );

	if ( ( link.seat_abilities & WAYLAND_SEAT_POINTER ) != 0 && link.pointer == 0 ) {

		link.pointer = wayland_new ( link, wayland_kind::POINTER );

		int32_t started = wayland_begin ( link, link.seat, 0 );

		wayland_put ( link.out, link.pointer );
		wayland_end ( link.out, started );

		if ( link.shapes != 0 ) {

			link.shape_device = wayland_new ( link, wayland_kind::SHAPE_DEVICE );
			started = wayland_begin ( link, link.shapes, 1 );
			wayland_put ( link.out, link.shape_device );
			wayland_put ( link.out, link.pointer );
			wayland_end ( link.out, started );

		}

	}

	if ( ( link.seat_abilities & WAYLAND_SEAT_KEYBOARD ) != 0 && link.keyboard == 0 ) {

		link.keyboard = wayland_new ( link, wayland_kind::KEYBOARD );

		int32_t started = wayland_begin ( link, link.seat, 1 );

		wayland_put ( link.out, link.keyboard );
		wayland_end ( link.out, started );

	}

	wayland_contacts_seat ( link );
	wayland_flush ( link );

}

void os::wayland_pointer_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		link.pointer_serial = wayland_get ( body, size, at );
		link.pointer_focus = wayland_get ( body, size, at );

		window* entered = wayland_window_of ( link, link.pointer_focus );
		float scale = entered ? entered->scale : 1.0f;

		link.pointer_x = wayland_point ( wayland_get ( body, size, at ), scale );
		link.pointer_y = wayland_point ( wayland_get ( body, size, at ), scale );

		if ( entered ) {

			window_note_mouse_move ( entered, link.pointer_x, link.pointer_y );
			wayland_apply_cursor ( link, entered );

		}

		return;

	}

	window* on = wayland_window_of ( link, link.pointer_focus );

	if ( opcode == 1 ) {

		if ( on )
			window_note_mouse_left ( on );

		link.pointer_focus = 0;

		return;

	}

	if ( !on )
		return;

	if ( opcode == 2 ) {

		event_moment heard ( event_time ( events_now.clock, wayland_get ( body, size, at ), clock_now ( ) ) );

		link.pointer_x = wayland_point ( wayland_get ( body, size, at ), on->scale );
		link.pointer_y = wayland_point ( wayland_get ( body, size, at ), on->scale );
		window_note_mouse_move ( on, link.pointer_x, link.pointer_y );

	} else if ( opcode == 3 ) {

		link.pointer_serial = wayland_get ( body, size, at );
		link.input_serial = link.pointer_serial;

		event_moment heard ( event_time ( events_now.clock, wayland_get ( body, size, at ), clock_now ( ) ) );
		uint32_t button = wayland_get ( body, size, at );
		bool down = wayland_get ( body, size, at ) == 1;
		mouse_button which = button == WAYLAND_BUTTON_RIGHT ? mouse_button::RIGHT : button == WAYLAND_BUTTON_MIDDLE ? mouse_button::MIDDLE : button == WAYLAND_BUTTON_SIDE ? mouse_button::BACK : button == WAYLAND_BUTTON_EXTRA ? mouse_button::FORWARD : mouse_button::LEFT;

		if ( down && which == mouse_button::LEFT && wayland_grab ( link, on ) )
			return;

		if ( button >= WAYLAND_BUTTON_LEFT && button <= WAYLAND_BUTTON_EXTRA )
			window_note_button ( on, which, down, link.pointer_x, link.pointer_y );

	} else if ( opcode == 4 ) {

		wayland_get ( body, size, at );

		uint32_t axis = wayland_get ( body, size, at );
		float steps = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / 256.0f / WAYLAND_AXIS_STEP;

		if ( axis == 0 )
			window_note_wheel ( on, 0.0f, -steps, link.pointer_x, link.pointer_y );
		else
			window_note_wheel ( on, steps, 0.0f, link.pointer_x, link.pointer_y );

	}

}

bool os::wayland_grab ( wayland_link& link, window* on ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	if ( !view || view->toplevel == 0 || link.seat == 0 )
		return false;

	int32_t x = link.pointer_x;
	int32_t y = link.pointer_y;
	int32_t edge = wayland_physical ( WAYLAND_EDGE, on->scale );
	uint32_t edges = 0;

	if ( on->resizable && !on->maximized && !on->fullscreen ) {

		edges |= x < edge ? WAYLAND_EDGE_LEFT : x >= on->width - edge ? WAYLAND_EDGE_RIGHT : 0u;
		edges |= y < edge ? WAYLAND_EDGE_TOP : y >= on->height - edge ? WAYLAND_EDGE_BOTTOM : 0u;

	}

	int32_t at = 0;

	if ( edges != 0 ) {

		at = wayland_begin ( link, view->toplevel, 6 );
		wayland_put ( link.out, link.seat );
		wayland_put ( link.out, link.pointer_serial );
		wayland_put ( link.out, edges );
		wayland_end ( link.out, at );

		return wayland_flush ( link );

	}

	if ( !on->own_frame || y < 0 || y >= on->caption )
		return false;

	for ( int32_t i = 0; i + 3 < on->caption_holes.count ( ); i += 4 ) {

		const int32_t* hole = on->caption_holes.data ( ) + i;

		if ( x >= hole [ 0 ] && x < hole [ 0 ] + hole [ 2 ] && y >= hole [ 1 ] && y < hole [ 1 ] + hole [ 3 ] )
			return false;

	}

	at = wayland_begin ( link, view->toplevel, 5 );
	wayland_put ( link.out, link.seat );
	wayland_put ( link.out, link.pointer_serial );
	wayland_end ( link.out, at );

	return wayland_flush ( link );

}

void os::wayland_keyboard_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		uint32_t format = wayland_get ( body, size, at );
		uint32_t length = wayland_get ( body, size, at );

		wayland_keymap ( link, format, length );

		return;

	}

	if ( opcode == 1 || opcode == 2 ) {

		uint32_t serial = wayland_get ( body, size, at );
		uint32_t surface = wayland_get ( body, size, at );

		if ( opcode == 1 )
			link.input_serial = serial;
		window* on = wayland_window_of ( link, surface );

		link.repeat_code = 0;
		link.keyboard_focus = opcode == 1 ? surface : 0;

		if ( on )
			window_note_focus ( on, opcode == 1 );

		return;

	}

	if ( opcode == 3 ) {

		link.input_serial = wayland_get ( body, size, at );

		event_moment heard ( event_time ( events_now.clock, wayland_get ( body, size, at ), clock_now ( ) ) );
		uint32_t code = wayland_get ( body, size, at );
		uint32_t state = wayland_get ( body, size, at );

		wayland_key ( link, code, state == 1 );

		return;

	}

	if ( opcode == 4 ) {

		wayland_get ( body, size, at );

		uint32_t depressed = wayland_get ( body, size, at );
		uint32_t latched = wayland_get ( body, size, at );
		uint32_t locked = wayland_get ( body, size, at );

		link.modifiers = ( depressed | latched | locked ) & 0xFFu;

		return;

	}

	if ( opcode == 5 ) {

		link.repeat_rate = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		link.repeat_delay = static_cast < int32_t > ( wayland_get ( body, size, at ) );

	}

}

void os::wayland_keymap ( wayland_link& link, uint32_t format, int64_t size ) {

	if ( link.in_files.empty ( ) )
		return;

	int32_t file = link.in_files [ 0 ];

	link.in_files.remove ( 0 );

	if ( format == WAYLAND_KEYMAP_XKB && size > 0 && size <= WAYLAND_KEYMAP_MOST ) {

		void* mapped = linux_map ( nullptr, size, LINUX_PROT_READ, LINUX_MAP_PRIVATE, file, 0 );

		if ( mapped ) {

			keymap made;

			if ( keymap_read ( static_cast < const char* > ( mapped ), size, made ) )
				link.keys = stock::move ( made );

			linux_call ( LINUX_CALL_MUNMAP, mapped, size );

		}

	}

	linux_call ( LINUX_CALL_CLOSE, file );

}

void os::wayland_key ( wayland_link& link, uint32_t code, bool down ) {

	window* on = wayland_window_of ( link, link.keyboard_focus );

	if ( !on )
		return;

	key which = key_from_evdev ( code );

	if ( which != key::NONE )
		window_note_key ( on, which, down, key_code ( which ) );

	if ( !down ) {

		if ( code == link.repeat_code )
			link.repeat_code = 0;

		return;

	}

	uint32_t keysym = keymap_keysym ( link.keys, code + 8, link.modifiers );

	if ( keysym != 0 )
		window_note_keysym ( on, keysym, ( link.modifiers & ( KEYSYMS_CONTROL | KEYSYMS_ALT ) ) == 0 );

	bool lasting = which != key::NONE && !( which >= key::CONTROL_LEFT && which <= key::META_RIGHT ) && which != key::CAPS_LOCK && which != key::NUM_LOCK;

	if ( link.repeat_code != code || !lasting )
		link.repeat_next = clock_now ( ) + static_cast < int64_t > ( link.repeat_delay ) * 1000000ll;

	link.repeat_code = lasting && link.repeat_rate > 0 ? code : 0;

}

void os::wayland_role_event ( wayland_link& link, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;
	wayland_view* view = nullptr;

	for ( wayland_view* each : link.views )
		if ( ( kind == wayland_kind::XDG_SURFACE && each->role == object ) || ( kind == wayland_kind::TOPLEVEL && each->toplevel == object ) )
			view = each;

	if ( !view || !view->owner )
		return;

	window* on = view->owner;

	if ( kind == wayland_kind::TOPLEVEL && opcode == 0 ) {

		view->offered_width = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		view->offered_height = static_cast < int32_t > ( wayland_get ( body, size, at ) );
		view->states = 0;

		uint32_t length = wayland_get ( body, size, at );

		for ( uint32_t i = 0; i + 4 <= length && at + 4 <= size; i += 4 ) {

			uint32_t state = wayland_get ( body, size, at );

			if ( state >= 1 && state <= 31 )
				view->states |= 1u << ( state - 1 );

		}

		return;

	}

	if ( kind == wayland_kind::TOPLEVEL && opcode == 1 ) {

		event_push ( event_make ( on, event_kind::CLOSE_REQUESTED ) );

		return;

	}

	if ( kind != wayland_kind::XDG_SURFACE || opcode != 0 )
		return;

	uint32_t serial = wayland_get ( body, size, at );
	int32_t started = wayland_begin ( link, view->role, 4 );

	wayland_put ( link.out, serial );
	wayland_end ( link.out, started );
	wayland_flush ( link );
	view->configured = true;

	bool maximized = ( view->states & WAYLAND_STATE_MAXIMIZED ) != 0;
	bool filled = ( view->states & WAYLAND_STATE_FULLSCREEN ) != 0;

	if ( view->offered_width > 0 )
		view->logical_width = view->offered_width;

	if ( view->offered_height > 0 )
		view->logical_height = view->offered_height;

	int32_t width = wayland_physical ( view->logical_width, on->scale );
	int32_t height = wayland_physical ( view->logical_height, on->scale );

	on->fullscreen = filled;

	if ( width != on->width || height != on->height || maximized != on->maximized )
		window_note_size ( on, maximized ? WINDOW_SIZE_MAXIMIZED : WINDOW_SIZE_RESTORED, width, height );

}

os::wayland_view* os::wayland_view_of ( const wayland_link& link, uint32_t surface ) {

	for ( wayland_view* view : link.views )
		if ( view->surface == surface )
			return view;

	return nullptr;

}

os::window* os::wayland_window_of ( const wayland_link& link, uint32_t surface ) {

	wayland_view* view = surface != 0 ? wayland_view_of ( link, surface ) : nullptr;

	return view ? view->owner : nullptr;

}

os::window* os::wayland_window_open ( wayland_link& link, const window_options& options ) {

	window* made = stock::construct < window > ( stock::allocate ( sizeof ( window ), stock::memory_tag::WINDOW ) );
	wayland_view* view = stock::construct < wayland_view > ( stock::allocate ( sizeof ( wayland_view ), stock::memory_tag::WINDOW ) );
	int32_t width = stock::max ( options.width, 1 );
	int32_t height = stock::max ( options.height, 1 );
	int32_t x = options.x;
	int32_t y = options.y;

	if ( x == WINDOW_CENTERED || y == WINDOW_CENTERED ) {

		monitor primary = monitor_primary ( );

		if ( x == WINDOW_CENTERED )
			x = primary.work_x + ( primary.work_width - width ) / 2;

		if ( y == WINDOW_CENTERED )
			y = primary.work_y + ( primary.work_height - height ) / 2;

	}

	uint32_t dpi = wayland_dpi ( wayland_scale_guess ( link ) );

	view->owner = made;
	view->surface = wayland_new ( link, wayland_kind::SURFACE );
	view->title = stock::text ( options.title ? options.title : "" );

	int32_t at = wayland_begin ( link, link.compositor, 0 );

	wayland_put ( link.out, view->surface );
	wayland_end ( link.out, at );
	wayland_scale_view ( link, *view );
	made->resizable = options.resizable;
	made->decorated = options.decorated;
	made->focusable = options.focusable;
	made->own_frame = options.own_frame && options.decorated;
	made->handle = reinterpret_cast < void* > ( static_cast < uintptr_t > ( view->surface ) );
	made->presenter = view;
	made->x = x;
	made->y = y;
	made->width = width;
	made->height = height;
	made->dpi = dpi;
	made->scale = static_cast < float > ( dpi ) / WAYLAND_DPI_ONE;
	made->monitor_id = wayland_primary_id ( link );
	view->logical_width = wayland_logical ( width, made->scale );
	view->logical_height = wayland_logical ( height, made->scale );
	link.views.push ( view );
	wayland_flush ( link );

	return made;

}

void os::wayland_window_close ( wayland_link& link, window* closing ) {

	wayland_view* view = static_cast < wayland_view* > ( closing->presenter );

	if ( !view )
		return;

	wayland_contacts_leave ( link, view->surface );
	wayland_window_hide ( link, closing );

	for ( wayland_buffer& buffer : view->buffers )
		wayland_buffer_drop ( link, buffer );

	wayland_scale_drop ( link, *view );

	int32_t at = wayland_begin ( link, view->surface, 0 );

	wayland_end ( link.out, at );
	wayland_flush ( link );

	if ( link.keyboard_focus == view->surface )
		link.keyboard_focus = 0;

	if ( link.pointer_focus == view->surface )
		link.pointer_focus = 0;

	if ( link.typing.surface == view->surface ) {

		link.typing.surface = 0;
		link.typing.enabled = false;

	}

	int32_t found = link.views.find ( view );

	if ( found >= 0 )
		link.views.remove ( found );

	stock::destruct ( view );
	stock::release ( view );
	closing->presenter = nullptr;

}

void os::wayland_window_show ( wayland_link& link, window* shown ) {

	wayland_view* view = static_cast < wayland_view* > ( shown->presenter );

	if ( !view || view->toplevel != 0 )
		return;

	view->role = wayland_new ( link, wayland_kind::XDG_SURFACE );
	view->toplevel = wayland_new ( link, wayland_kind::TOPLEVEL );
	view->configured = false;

	int32_t at = wayland_begin ( link, link.wm, 2 );

	wayland_put ( link.out, view->role );
	wayland_put ( link.out, view->surface );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->role, 1 );
	wayland_put ( link.out, view->toplevel );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->toplevel, 3 );
	wayland_put_text ( link.out, WAYLAND_APP, stock::length ( WAYLAND_APP ) );
	wayland_end ( link.out, at );
	wayland_window_title ( link, shown, view->title.get ( ) );

	if ( !shown->resizable ) {

		for ( uint32_t opcode = 7; opcode <= 8; opcode++ ) {

			at = wayland_begin ( link, view->toplevel, opcode );
			wayland_put ( link.out, static_cast < uint32_t > ( view->logical_width ) );
			wayland_put ( link.out, static_cast < uint32_t > ( view->logical_height ) );
			wayland_end ( link.out, at );

		}

	}

	wayland_icon_apply ( link, *view );
	at = wayland_begin ( link, view->surface, 6 );
	wayland_end ( link.out, at );
	shown->visible = true;
	wayland_roundtrip ( link );

}

void os::wayland_window_hide ( wayland_link& link, window* hidden ) {

	wayland_view* view = static_cast < wayland_view* > ( hidden->presenter );

	if ( !view || view->toplevel == 0 )
		return;

	wayland_icon_drop ( link, *view );

	int32_t at = wayland_begin ( link, view->toplevel, 0 );

	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->role, 0 );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->surface, 1 );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, 0 );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->surface, 6 );
	wayland_end ( link.out, at );
	wayland_flush ( link );
	view->toplevel = 0;
	view->role = 0;
	view->configured = false;
	hidden->visible = false;

}

void os::wayland_window_title ( wayland_link& link, window* titled, const char* title ) {

	wayland_view* view = static_cast < wayland_view* > ( titled->presenter );

	if ( !view )
		return;

	view->title = stock::text ( title ? title : "" );

	if ( view->toplevel == 0 )
		return;

	int32_t at = wayland_begin ( link, view->toplevel, 2 );

	wayland_put_text ( link.out, view->title.get ( ), view->title.size ( ) );
	wayland_end ( link.out, at );
	wayland_flush ( link );

}

void os::wayland_window_state ( wayland_link& link, window* on, uint32_t opcode ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	if ( !view || view->toplevel == 0 )
		return;

	int32_t at = wayland_begin ( link, view->toplevel, opcode );

	if ( opcode == 11 )
		wayland_put ( link.out, 0 );

	wayland_end ( link.out, at );
	wayland_flush ( link );

}

bool os::wayland_window_present ( wayland_link& link, window* on, const uint32_t* pixels, int32_t width, int32_t height ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	if ( !view || !pixels || width <= 0 || height <= 0 || link.broken )
		return false;

	if ( view->toplevel == 0 )
		return true;

	if ( !view->configured && ( !wayland_roundtrip ( link ) || !view->configured ) )
		return false;

	int64_t until = clock_now ( ) + WAYLAND_BUFFER_WAIT;
	wayland_buffer* free = nullptr;

	for ( ;; ) {

		for ( int32_t i = 0; i < WAYLAND_VIEW_BUFFERS && !free; i++ ) {

			wayland_buffer& one = view->buffers [ ( view->turn + i ) % WAYLAND_VIEW_BUFFERS ];

			if ( !one.busy )
				free = &one;

		}

		int64_t left = until - clock_now ( );

		if ( free || left <= 0 || !wayland_read ( link, left ) )
			break;

		wayland_dispatch ( link );

	}

	if ( !free )
		return true;

	if ( ( free->width != width || free->height != height ) && !wayland_buffer_make ( link, *free, width, height, WAYLAND_FORMAT_XRGB ) )
		return false;

	stock::bytes_copy ( free->bytes, pixels, static_cast < int64_t > ( width ) * height * 4 );

	int32_t at = wayland_begin ( link, view->surface, 1 );

	wayland_put ( link.out, free->id );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, 0 );
	wayland_end ( link.out, at );
	wayland_scale_frame ( link, *view, width, height );
	at = wayland_begin ( link, view->surface, link.compositor_version >= 4 ? 9u : 2u );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, static_cast < uint32_t > ( width ) );
	wayland_put ( link.out, static_cast < uint32_t > ( height ) );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, view->surface, 6 );
	wayland_end ( link.out, at );
	free->busy = true;
	view->turn = ( view->turn + 1 ) % WAYLAND_VIEW_BUFFERS;

	return wayland_flush ( link );

}

bool os::wayland_buffer_make ( wayland_link& link, wayland_buffer& buffer, int32_t width, int32_t height, uint32_t format ) {

	wayland_buffer_drop ( link, buffer );

	int64_t size = static_cast < int64_t > ( width ) * height * 4;

	if ( width > 32767 || height > 32767 || size > 0x7FFFFFFFll )
		return false;

	int32_t file = wayland_memory ( size );

	if ( file < 0 )
		return false;

	void* mapped = linux_map ( nullptr, size, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_SHARED, file, 0 );

	if ( !mapped ) {

		linux_call ( LINUX_CALL_CLOSE, file );

		return false;

	}

	uint32_t pool = wayland_new ( link, wayland_kind::POOL );

	buffer.id = wayland_new ( link, wayland_kind::BUFFER );
	buffer.bytes = static_cast < uint8_t* > ( mapped );
	buffer.size = size;
	buffer.width = width;
	buffer.height = height;
	buffer.busy = false;

	int32_t at = wayland_begin ( link, link.shm, 0 );

	wayland_put ( link.out, pool );
	wayland_put ( link.out, static_cast < uint32_t > ( size ) );
	wayland_end ( link.out, at );
	link.out_files.push ( file );
	at = wayland_begin ( link, pool, 0 );
	wayland_put ( link.out, buffer.id );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, static_cast < uint32_t > ( width ) );
	wayland_put ( link.out, static_cast < uint32_t > ( height ) );
	wayland_put ( link.out, static_cast < uint32_t > ( width * 4 ) );
	wayland_put ( link.out, format );
	wayland_end ( link.out, at );
	at = wayland_begin ( link, pool, 1 );
	wayland_end ( link.out, at );

	return wayland_flush ( link );

}

void os::wayland_buffer_drop ( wayland_link& link, wayland_buffer& buffer ) {

	if ( buffer.id != 0 && link.socket >= 0 ) {

		int32_t at = wayland_begin ( link, buffer.id, 0 );

		wayland_end ( link.out, at );

	}

	if ( buffer.bytes )
		linux_call ( LINUX_CALL_MUNMAP, buffer.bytes, buffer.size );

	buffer = wayland_buffer ( );

}

void os::wayland_pump ( wayland_link& link ) {

	wayland_flush ( link );
	wayland_read ( link, 0 );
	wayland_dispatch ( link );

	int64_t now = clock_now ( );
	window* on = wayland_window_of ( link, link.keyboard_focus );

	if ( link.repeat_code == 0 || !on || link.repeat_rate <= 0 || now < link.repeat_next )
		return;

	uint32_t code = link.repeat_code;
	key which = key_from_evdev ( code );
	uint32_t keysym = keymap_keysym ( link.keys, code + 8, link.modifiers );

	if ( which != key::NONE )
		window_note_key ( on, which, true, key_code ( which ) );

	if ( keysym != 0 && keysym != COMPOSE_MULTI && !compose_dead_key ( keysym ) )
		window_note_keysym ( on, keysym, ( link.modifiers & ( KEYSYMS_CONTROL | KEYSYMS_ALT ) ) == 0 );

	link.repeat_next = stock::max ( now, link.repeat_next + 1000000000ll / link.repeat_rate );

}

void os::wayland_apply_cursor ( wayland_link& link, window* on ) {

	wayland_view* view = static_cast < wayland_view* > ( on->presenter );

	if ( !view || link.pointer == 0 || link.pointer_focus != view->surface )
		return;

	cursor_shape shape = on->input.capture_applied ? cursor_shape::HIDDEN : on->input.shape == cursor_shape::CUSTOM ? cursor_shape::ARROW : on->input.shape;
	int32_t at = 0;

	if ( shape == cursor_shape::HIDDEN ) {

		at = wayland_begin ( link, link.pointer, 0 );
		wayland_put ( link.out, link.pointer_serial );
		wayland_put ( link.out, 0 );
		wayland_put ( link.out, 0 );
		wayland_put ( link.out, 0 );
		wayland_end ( link.out, at );

	} else if ( link.shape_device != 0 ) {

		int32_t index = static_cast < int32_t > ( shape );

		at = wayland_begin ( link, link.shape_device, 1 );
		wayland_put ( link.out, link.pointer_serial );
		wayland_put ( link.out, index >= 0 && index < WAYLAND_SHAPES ? wayland_shapes [ index ] : WAYLAND_SHAPES_DEFAULT );
		wayland_end ( link.out, at );

	}

	wayland_flush ( link );

}

#endif