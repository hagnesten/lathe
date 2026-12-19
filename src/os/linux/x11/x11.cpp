#include "os/linux/x11/x11.h"
#include "os/window/keysyms/keysyms.h"
#include "os/time/clock/clock.h"
#include "os/process/environment/environment.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

constinit uint32_t os::x11_ids_made = 0;

bool os::x11_display ( stock::text& path, stock::text& number ) {

	stock::text display;

	if ( !environment_get ( "DISPLAY", display ) || display.empty ( ) )
		return false;

	int32_t colon = display.find_last ( ':' );

	if ( colon < 0 || ( colon > 0 && display.part ( 0, colon ) != "unix" ) )
		return false;

	int32_t end = colon + 1;

	while ( end < display.size ( ) && display [ end ] >= '0' && display [ end ] <= '9' )
		end++;

	if ( end == colon + 1 )
		return false;

	number = display.part ( colon + 1, end - colon - 1 );

	stock::list < char > made;

	made.add ( "/tmp/.X11-unix/X", 16 );
	made.add ( number.get ( ), number.size ( ) );
	path = stock::text ( made.data ( ), made.count ( ) );

	return true;

}

bool os::x11_available ( ) {

	stock::text path;
	stock::text number;

	return x11_display ( path, number ) && file_exists ( path );

}

bool os::x11_authority ( const stock::text& number, stock::text& name, stock::list < uint8_t >& data ) {

	stock::text file;
	stock::list < uint8_t > bytes;

	name = stock::text ( );
	data.clear ( );

	if ( !environment_get ( "XAUTHORITY", file ) || file.empty ( ) ) {

		stock::text home;

		if ( !environment_get ( "HOME", home ) || home.empty ( ) )
			return false;

		file = stock::path_join ( home, ".Xauthority" );

	}

	if ( file_load ( file, bytes ) != file_error::NONE )
		return false;

	int32_t at = 0;

	auto field = [ & ] ( int32_t& from, int32_t& size ) {

		if ( at + 2 > bytes.count ( ) )
			return false;

		size = ( bytes [ at ] << 8 ) | bytes [ at + 1 ];
		from = at + 2;
		at = from + size;

		return at <= bytes.count ( );

	};

	while ( at + 2 <= bytes.count ( ) ) {

		int32_t family = ( bytes [ at ] << 8 ) | bytes [ at + 1 ];
		int32_t address = 0;
		int32_t address_size = 0;
		int32_t display = 0;
		int32_t display_size = 0;
		int32_t method = 0;
		int32_t method_size = 0;
		int32_t secret = 0;
		int32_t secret_size = 0;

		at += 2;

		if ( !field ( address, address_size ) || !field ( display, display_size ) || !field ( method, method_size ) || !field ( secret, secret_size ) )
			return false;

		bool same = display_size == 0 || ( display_size == number.size ( ) && stock::bytes_equal ( bytes.data ( ) + display, number.get ( ), display_size ) );
		bool local = family == 256 || family == 65535;

		if ( !same || !local || method_size != 18 || !stock::bytes_equal ( bytes.data ( ) + method, "MIT-MAGIC-COOKIE-1", 18 ) )
			continue;

		name = stock::text ( "MIT-MAGIC-COOKIE-1" );
		data.add ( bytes.data ( ) + secret, secret_size );

		return true;

	}

	return false;

}

bool os::x11_connect ( x11_link& link, stock::text& why ) {

	stock::text path;
	stock::text number;

	if ( !x11_display ( path, number ) ) {

		why = stock::text ( "DISPLAY does not name a local X server" );

		return false;

	}

	int64_t socket = linux_call ( LINUX_CALL_SOCKET, LINUX_AF_UNIX, LINUX_SOCK_STREAM | LINUX_SOCK_CLOEXEC, 0 );

	if ( linux_failed ( socket ) ) {

		why = stock::text ( "no socket for the X server" );

		return false;

	}

	linux_local_address address;
	int32_t length = stock::min ( path.size ( ), LINUX_LOCAL_PATH_ROOM - 2 );

	stock::bytes_copy ( address.path, path.get ( ), length );

	int64_t joined = linux_call ( LINUX_CALL_CONNECT, socket, &address, static_cast < int64_t > ( sizeof ( uint16_t ) ) + length + 1 );

	if ( linux_failed ( joined ) ) {

		linux_local_address hidden;

		stock::bytes_copy ( hidden.path + 1, path.get ( ), length );
		joined = linux_call ( LINUX_CALL_CONNECT, socket, &hidden, static_cast < int64_t > ( sizeof ( uint16_t ) ) + length + 1 );

	}

	if ( linux_failed ( joined ) ) {

		linux_call ( LINUX_CALL_CLOSE, socket );
		why = stock::text ( "the X server does not answer" );

		return false;

	}

	link.socket = static_cast < int32_t > ( socket );

	stock::text method;
	stock::list < uint8_t > secret;
	stock::list < uint8_t > setup;

	x11_authority ( number, method, secret );
	x11_put8 ( setup, 'l' );
	x11_put8 ( setup, 0 );
	x11_put16 ( setup, 11 );
	x11_put16 ( setup, 0 );
	x11_put16 ( setup, static_cast < uint32_t > ( method.size ( ) ) );
	x11_put16 ( setup, static_cast < uint32_t > ( secret.count ( ) ) );
	x11_put16 ( setup, 0 );
	x11_put_bytes ( setup, method.get ( ), method.size ( ) );
	x11_put_bytes ( setup, secret.data ( ), secret.count ( ) );

	if ( linux_write_all ( link.socket, setup.data ( ), setup.count ( ) ) != setup.count ( ) ) {

		x11_disconnect ( link );
		why = stock::text ( "the X server closed the connection" );

		return false;

	}

	uint8_t head [ 8 ] = { };
	int64_t got = 0;

	while ( got < 8 ) {

		int64_t part = linux_call ( LINUX_CALL_READ, link.socket, head + got, 8 - got );

		if ( part == -LINUX_EINTR )
			continue;

		if ( part <= 0 )
			break;

		got += part;

	}

	int64_t more = got == 8 ? static_cast < int64_t > ( x11_read16 ( head + 6 ) ) * 4 : 0;

	if ( got < 8 || more > X11_SETUP_ROOM ) {

		x11_disconnect ( link );
		why = stock::text ( "the X server sent no setup" );

		return false;

	}

	stock::list < uint8_t > reply;

	reply.resize ( static_cast < int32_t > ( more ) );
	got = 0;

	while ( got < more ) {

		int64_t part = linux_call ( LINUX_CALL_READ, link.socket, reply.data ( ) + got, more - got );

		if ( part == -LINUX_EINTR )
			continue;

		if ( part <= 0 )
			break;

		got += part;

	}

	if ( got < more || head [ 0 ] != 1 || more < 40 ) {

		stock::text reason ( reinterpret_cast < const char* > ( reply.data ( ) ), stock::min ( static_cast < int32_t > ( head [ 1 ] ), reply.count ( ) ) );

		x11_disconnect ( link );
		why = head [ 0 ] == 1 ? stock::text ( "the X server setup was cut short" ) : reason.empty ( ) ? stock::text ( "the X server refused the connection" ) : reason;

		return false;

	}

	const uint8_t* data = reply.data ( );
	int32_t vendor = ( x11_read16 ( data + 16 ) + 3 ) & ~3;
	int32_t formats = data [ 21 ];
	int32_t screen_at = 32 + vendor + formats * 8;

	link.id_base = x11_read32 ( data + 4 );
	link.id_mask = x11_read32 ( data + 8 );
	link.request_most = static_cast < int64_t > ( x11_read16 ( data + 18 ) ) * 4;
	link.min_keycode = data [ 26 ];
	link.max_keycode = data [ 27 ];

	for ( int32_t i = 0; i < formats; i++ )
		if ( data [ 32 + vendor + i * 8 ] == 24 )
			link.image_bits = data [ 32 + vendor + i * 8 + 1 ];

	if ( screen_at + 40 > reply.count ( ) || data [ 20 ] == 0 ) {

		x11_disconnect ( link );
		why = stock::text ( "the X server has no screen" );

		return false;

	}

	const uint8_t* screen = data + screen_at;

	link.screen.root = x11_read32 ( screen );
	link.screen.white = x11_read32 ( screen + 8 );
	link.screen.black = x11_read32 ( screen + 12 );
	link.screen.width = x11_read16 ( screen + 20 );
	link.screen.height = x11_read16 ( screen + 22 );
	link.screen.width_mm = x11_read16 ( screen + 24 );
	link.screen.height_mm = x11_read16 ( screen + 26 );
	link.screen.visual = x11_read32 ( screen + 32 );
	link.screen.depth = screen [ 38 ];
	linux_call ( LINUX_CALL_FCNTL, link.socket, LINUX_F_SETFL, LINUX_O_NONBLOCK );

	link.protocols = x11_atom ( link, "WM_PROTOCOLS" );
	link.delete_window = x11_atom ( link, "WM_DELETE_WINDOW" );
	link.net_name = x11_atom ( link, "_NET_WM_NAME" );
	link.utf8 = x11_atom ( link, "UTF8_STRING" );
	link.net_state = x11_atom ( link, "_NET_WM_STATE" );
	link.net_fullscreen = x11_atom ( link, "_NET_WM_STATE_FULLSCREEN" );
	link.net_hidden = x11_atom ( link, "_NET_WM_STATE_HIDDEN" );
	link.net_maximized_horizontal = x11_atom ( link, "_NET_WM_STATE_MAXIMIZED_HORZ" );
	link.net_maximized_vertical = x11_atom ( link, "_NET_WM_STATE_MAXIMIZED_VERT" );
	link.net_user_time = x11_atom ( link, "_NET_WM_USER_TIME" );
	link.change_state = x11_atom ( link, "WM_CHANGE_STATE" );
	link.clipboard = x11_atom ( link, "CLIPBOARD" );
	link.targets = x11_atom ( link, "TARGETS" );
	link.text = x11_atom ( link, "TEXT" );
	link.incremental = x11_atom ( link, "INCR" );
	link.pasted = x11_atom ( link, "LATHE_PASTED" );
	link.gc = x11_new_id ( link );
	x11_begin ( link, X11_CREATE_GC, 0, 4 );
	x11_put32 ( link.out, link.gc );
	x11_put32 ( link.out, link.screen.root );
	x11_put32 ( link.out, 0 );

	if ( link.delete_window == 0 || !x11_flush ( link ) ) {

		x11_disconnect ( link );
		why = stock::text ( "the X server stopped answering" );

		return false;

	}

	x11_keymap ( link );
	x11_shm_start ( link );

	return true;

}

bool os::x11_shm_start ( x11_link& link ) {

	stock::text off;
	stock::list < uint8_t > reply;
	int32_t size = stock::length ( X11_SHM_NAME );

	link.shm_major = 0;
	link.shm_event = 0;
	link.shm_broken = false;

	if ( link.image_bits != 32 || ( environment_get ( X11_SHM_OFF, off ) && !off.empty ( ) && off != "0" ) )
		return false;

	uint32_t sequence = x11_begin ( link, X11_QUERY_EXTENSION, 0, 2 + ( size + 3 ) / 4 );

	x11_put16 ( link.out, static_cast < uint32_t > ( size ) );
	x11_put16 ( link.out, 0 );
	x11_put_bytes ( link.out, X11_SHM_NAME, size );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 8 ] == 0 )
		return false;

	uint8_t major = reply [ 9 ];
	uint8_t event = reply [ 10 ];

	sequence = x11_begin ( link, major, X11_SHM_QUERY_VERSION, 1 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || x11_read16 ( reply.data ( ) + 8 ) < 1 )
		return false;

	link.shm_major = major;
	link.shm_event = event;

	return true;

}

bool os::x11_shm_make ( x11_link& link, x11_shared& out, int64_t size ) {

	out = x11_shared ( );

	if ( link.shm_major == 0 || link.shm_broken || size <= 0 || link.socket < 0 )
		return false;

	int64_t room = ( size + 4095 ) & ~4095ll;
	int64_t id = linux_call ( LINUX_CALL_SHMGET, LINUX_IPC_PRIVATE, room, LINUX_IPC_CREAT | LINUX_SHM_OWNER_ONLY );

	if ( linux_failed ( id ) ) {

		link.shm_broken = true;

		return false;

	}

	int64_t at = linux_call ( LINUX_CALL_SHMAT, id, 0, 0 );

	if ( linux_failed ( at ) ) {

		linux_call ( LINUX_CALL_SHMCTL, id, LINUX_IPC_RMID, 0 );
		link.shm_broken = true;

		return false;

	}

	out.id = static_cast < int32_t > ( id );
	out.bytes = reinterpret_cast < uint8_t* > ( at );
	out.size = room;
	out.segment = x11_new_id ( link );

	uint32_t attach = x11_begin ( link, link.shm_major, X11_SHM_ATTACH, 4 );

	x11_put32 ( link.out, out.segment );
	x11_put32 ( link.out, static_cast < uint32_t > ( id ) );
	x11_put8 ( link.out, 1 );
	x11_put8 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	link.error_seen = false;

	bool attached = x11_shm_probe ( link, out ) && !x11_failed ( link, attach );

	linux_call ( LINUX_CALL_SHMCTL, id, LINUX_IPC_RMID, 0 );

	if ( attached )
		return true;

	linux_call ( LINUX_CALL_SHMDT, out.bytes );
	out = x11_shared ( );
	link.shm_broken = true;

	return false;

}

void os::x11_shm_drop ( x11_link& link, x11_shared& buffer ) {

	if ( buffer.segment != 0 && link.socket >= 0 && link.shm_major != 0 ) {

		x11_begin ( link, link.shm_major, X11_SHM_DETACH, 2 );
		x11_put32 ( link.out, buffer.segment );
		x11_flush ( link );

	}

	if ( buffer.bytes )
		linux_call ( LINUX_CALL_SHMDT, buffer.bytes );

	buffer = x11_shared ( );

}

bool os::x11_shm_probe ( x11_link& link, x11_shared& buffer ) {

	uint32_t token = ( static_cast < uint32_t > ( clock_now ( ) ) ^ ( buffer.segment * 2654435761u ) ) & 0xFFFFFFu;
	uint32_t pixmap = x11_new_id ( link );
	stock::list < uint32_t > back;

	stock::bytes_copy ( buffer.bytes, &token, 4 );
	x11_begin ( link, X11_CREATE_PIXMAP, link.screen.depth, 4 );
	x11_put32 ( link.out, pixmap );
	x11_put32 ( link.out, link.screen.root );
	x11_put16 ( link.out, 1 );
	x11_put16 ( link.out, 1 );

	bool same = x11_shm_put ( link, pixmap, buffer, 1, 1, false ) && x11_get_image ( link, pixmap, 1, 1, back ) && ( back [ 0 ] & 0xFFFFFFu ) == token;

	x11_begin ( link, X11_FREE_PIXMAP, 0, 2 );
	x11_put32 ( link.out, pixmap );

	return x11_flush ( link ) && same;

}

bool os::x11_shm_put ( x11_link& link, uint32_t drawable, x11_shared& buffer, int32_t width, int32_t height, bool notify ) {

	if ( buffer.segment == 0 || width <= 0 || height <= 0 || width > 32767 || height > 32767 || static_cast < int64_t > ( width ) * height * 4 > buffer.size )
		return false;

	x11_begin ( link, link.shm_major, X11_SHM_PUT_IMAGE, 10 );
	x11_put32 ( link.out, drawable );
	x11_put32 ( link.out, link.gc );
	x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( height ) );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( height ) );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put8 ( link.out, link.screen.depth );
	x11_put8 ( link.out, X11_Z_PIXMAP );
	x11_put8 ( link.out, notify ? 1u : 0u );
	x11_put8 ( link.out, 0 );
	x11_put32 ( link.out, buffer.segment );
	x11_put32 ( link.out, 0 );
	buffer.busy = notify;

	return x11_flush ( link );

}

bool os::x11_shm_wait ( x11_link& link, x11_shared& buffer, int64_t nanoseconds ) {

	int64_t until = clock_now ( ) + nanoseconds;

	while ( buffer.busy ) {

		for ( int32_t at = link.events_at; at + X11_EVENT_SIZE <= link.events.count ( ); at += X11_EVENT_SIZE ) {

			const uint8_t* each = link.events.data ( ) + at;

			if ( ( each [ 0 ] & 0x7Fu ) != link.shm_event || x11_read32 ( each + 12 ) != buffer.segment )
				continue;

			stock::bytes_move ( link.events.data ( ) + at, link.events.data ( ) + at + X11_EVENT_SIZE, link.events.count ( ) - at - X11_EVENT_SIZE );
			link.events.cut ( link.events.count ( ) - X11_EVENT_SIZE );
			buffer.busy = false;

			break;

		}

		if ( !buffer.busy )
			break;

		int64_t left = until - clock_now ( );

		if ( left <= 0 || !x11_read ( link, left ) ) {

			buffer.busy = false;

			return false;

		}

	}

	return true;

}

void os::x11_note_error ( x11_link& link, const uint8_t* packet ) {

	link.error_sequence = x11_read16 ( packet + 2 );
	link.error_code = packet [ 1 ];
	link.error_seen = true;

}

bool os::x11_failed ( const x11_link& link, uint32_t sequence ) {

	return link.error_seen && link.error_sequence == ( sequence & 0xFFFFu );

}

bool os::x11_get_image ( x11_link& link, uint32_t drawable, int32_t width, int32_t height, stock::list < uint32_t >& out ) {

	stock::list < uint8_t > reply;
	int64_t wanted = static_cast < int64_t > ( width ) * height * 4;

	out.clear ( );

	if ( width <= 0 || height <= 0 || width > 32767 || height > 32767 || link.image_bits != 32 )
		return false;

	uint32_t sequence = x11_begin ( link, X11_GET_IMAGE, X11_Z_PIXMAP, 5 );

	x11_put32 ( link.out, drawable );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( height ) );
	x11_put32 ( link.out, 0xFFFFFFFFu );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 + wanted )
		return false;

	out.resize ( width * height );
	stock::bytes_copy ( out.data ( ), reply.data ( ) + 32, wanted );

	return true;

}

bool os::x11_keymap ( x11_link& link ) {

	stock::list < uint8_t > reply;

	if ( link.max_keycode < link.min_keycode || link.min_keycode < 8 )
		return false;

	uint32_t sequence = x11_begin ( link, X11_GET_KEYBOARD_MAPPING, 0, 2 );

	x11_put8 ( link.out, link.min_keycode );
	x11_put8 ( link.out, static_cast < uint32_t > ( link.max_keycode - link.min_keycode + 1 ) );
	x11_put16 ( link.out, 0 );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 )
		return false;

	int32_t per = reply [ 1 ];
	int32_t count = ( reply.count ( ) - 32 ) / 4;

	link.keysyms_per = per;
	link.keysyms.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		link.keysyms.push ( x11_read32 ( reply.data ( ) + 32 + i * 4 ) );

	return per > 0;

}

uint32_t os::x11_typed ( const x11_link& link, uint8_t keycode, uint32_t state ) {

	int32_t per = link.keysyms_per;
	int32_t at = ( static_cast < int32_t > ( keycode ) - link.min_keycode ) * per;

	if ( per <= 0 || keycode < link.min_keycode || at + per > link.keysyms.count ( ) )
		return 0;

	return keysym_typed ( link.keysyms.data ( ) + at, per, state );

}

bool os::x11_take_event ( x11_link& link, uint8_t code, uint32_t window, uint8_t* event, int64_t nanoseconds ) {

	int64_t until = clock_now ( ) + nanoseconds;

	if ( !x11_flush ( link ) )
		return false;

	for ( ;; ) {

		for ( int32_t at = link.events_at; at + X11_EVENT_SIZE <= link.events.count ( ); at += X11_EVENT_SIZE ) {

			const uint8_t* each = link.events.data ( ) + at;

			if ( ( each [ 0 ] & 0x7Fu ) != code || x11_read32 ( each + 8 ) != window )
				continue;

			int32_t after = link.events.count ( ) - at - X11_EVENT_SIZE;

			stock::bytes_copy ( event, each, X11_EVENT_SIZE );
			stock::bytes_move ( link.events.data ( ) + at, link.events.data ( ) + at + X11_EVENT_SIZE, after );
			link.events.cut ( link.events.count ( ) - X11_EVENT_SIZE );

			return true;

		}

		int64_t left = until - clock_now ( );

		if ( left <= 0 || !x11_read ( link, left ) )
			return false;

	}

}

void os::x11_send_event ( x11_link& link, uint32_t window, const uint8_t* event ) {

	x11_begin ( link, X11_SEND_EVENT, 0, 11 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, 0 );
	x11_put_bytes ( link.out, event, X11_EVENT_SIZE );

}

uint32_t os::x11_selection_owner ( x11_link& link, uint32_t selection ) {

	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, X11_GET_SELECTION_OWNER, 0, 2 );

	x11_put32 ( link.out, selection );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 12 )
		return 0;

	return x11_read32 ( reply.data ( ) + 8 );

}

void os::x11_selection_own ( x11_link& link, uint32_t window, uint32_t selection ) {

	x11_begin ( link, X11_SET_SELECTION_OWNER, 0, 4 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, selection );
	x11_put32 ( link.out, 0 );
	x11_flush ( link );

}

bool os::x11_selection_fetch ( x11_link& link, uint32_t window, uint32_t selection, stock::text& out ) {

	uint8_t notice [ X11_EVENT_SIZE ] = { };
	stock::list < uint8_t > reply;

	out = stock::text ( );
	x11_begin ( link, X11_CONVERT_SELECTION, 0, 6 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, selection );
	x11_put32 ( link.out, link.utf8 );
	x11_put32 ( link.out, link.pasted );
	x11_put32 ( link.out, 0 );

	if ( !x11_take_event ( link, X11_SELECTION_NOTIFY, window, notice, X11_SELECTION_WAIT ) || x11_read32 ( notice + 20 ) == 0 )
		return false;

	uint32_t sequence = x11_begin ( link, X11_GET_PROPERTY, 1, 6 );

	x11_put32 ( link.out, window );
	x11_put32 ( link.out, link.pasted );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0x100000u );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 || reply [ 1 ] != 8 )
		return false;

	uint32_t kind = x11_read32 ( reply.data ( ) + 8 );
	int64_t bytes = x11_read32 ( reply.data ( ) + 16 );

	if ( kind == link.incremental || ( kind != link.utf8 && kind != X11_ATOM_STRING && kind != link.text ) || bytes > reply.count ( ) - 32 )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( reply.data ( ) + 32 ), static_cast < int32_t > ( bytes ) );

	return true;

}

void os::x11_selection_answer ( x11_link& link, const uint8_t* request, const char* letters, int64_t size ) {

	uint8_t notice [ X11_EVENT_SIZE ] = { };
	uint32_t requestor = x11_read32 ( request + 12 );
	uint32_t selection = x11_read32 ( request + 16 );
	uint32_t target = x11_read32 ( request + 20 );
	uint32_t property = x11_read32 ( request + 24 );

	if ( property == 0 )
		property = target;

	if ( target == link.targets ) {

		uint32_t offered [ 4 ] = { link.targets, link.utf8, X11_ATOM_STRING, link.text };

		x11_change_property ( link, requestor, property, X11_ATOM_ATOM, 32, offered, 4 );

	} else if ( letters && ( target == link.utf8 || target == link.text || target == X11_ATOM_STRING ) && size + X11_PROPERTY_HEAD <= link.request_most ) {

		x11_change_property ( link, requestor, property, target == X11_ATOM_STRING ? X11_ATOM_STRING : link.utf8, 8, letters, static_cast < int32_t > ( size ) );

	} else {

		property = 0;

	}

	notice [ 0 ] = X11_SELECTION_NOTIFY;
	stock::bytes_copy ( notice + 4, request + 4, 4 );
	stock::bytes_copy ( notice + 8, request + 12, 4 );
	stock::bytes_copy ( notice + 12, &selection, 4 );
	stock::bytes_copy ( notice + 16, &target, 4 );
	stock::bytes_copy ( notice + 20, &property, 4 );
	x11_send_event ( link, requestor, notice );
	x11_flush ( link );

}

void os::x11_disconnect ( x11_link& link ) {

	if ( link.socket >= 0 )
		linux_call ( LINUX_CALL_CLOSE, link.socket );

	link.socket = -1;
	link.broken = true;

}

uint32_t os::x11_new_id ( x11_link& link ) {

	uint32_t step = link.id_mask & ( ~link.id_mask + 1 );
	uint32_t made = link.id_base | ( ( x11_ids_made * step ) & link.id_mask );

	x11_ids_made++;

	return made;

}

void os::x11_put8 ( stock::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );

}

void os::x11_put16 ( stock::list < uint8_t >& out, uint32_t value ) {

	out.push ( static_cast < uint8_t > ( value ) );
	out.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void os::x11_put32 ( stock::list < uint8_t >& out, uint32_t value ) {

	x11_put16 ( out, value & 0xFFFFu );
	x11_put16 ( out, value >> 16 );

}

void os::x11_put_bytes ( stock::list < uint8_t >& out, const void* data, int32_t size ) {

	if ( size > 0 )
		out.add ( static_cast < const uint8_t* > ( data ), size );

	while ( out.count ( ) % 4 != 0 )
		out.push ( 0 );

}

uint32_t os::x11_begin ( x11_link& link, uint8_t opcode, uint8_t data, int32_t words ) {

	x11_put8 ( link.out, opcode );
	x11_put8 ( link.out, data );
	x11_put16 ( link.out, static_cast < uint32_t > ( words ) );

	return ++link.sequence;

}

bool os::x11_flush ( x11_link& link ) {

	if ( link.socket < 0 )
		return false;

	int64_t sent = 0;

	while ( sent < link.out.count ( ) ) {

		int64_t wrote = linux_call ( LINUX_CALL_WRITE, link.socket, link.out.data ( ) + sent, link.out.count ( ) - sent );

		if ( wrote == -LINUX_EINTR )
			continue;

		if ( wrote == -LINUX_EAGAIN ) {

			linux_poll wait;

			wait.file = link.socket;
			wait.wanted = 0x004;
			linux_call ( LINUX_CALL_PPOLL, &wait, 1, nullptr, nullptr, 8 );

			continue;

		}

		if ( wrote <= 0 ) {

			x11_disconnect ( link );

			return false;

		}

		sent += wrote;

	}

	link.out.clear ( );

	return true;

}

bool os::x11_read ( x11_link& link, int64_t nanoseconds ) {

	if ( link.socket < 0 )
		return false;

	linux_poll wait;
	linux_time span = linux_span ( nanoseconds < 0 ? 0 : nanoseconds );

	wait.file = link.socket;
	wait.wanted = 0x001;

	if ( linux_call ( LINUX_CALL_PPOLL, &wait, 1, nanoseconds < 0 ? nullptr : &span, nullptr, 8 ) <= 0 )
		return true;

	uint8_t room [ X11_READ_ROOM ];

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_READ, link.socket, room, X11_READ_ROOM );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got == -LINUX_EAGAIN )
			break;

		if ( got <= 0 ) {

			x11_disconnect ( link );

			return false;

		}

		link.in.add ( room, static_cast < int32_t > ( got ) );

	}

	while ( link.in.count ( ) - link.in_at >= 32 ) {

		const uint8_t* packet = link.in.data ( ) + link.in_at;
		int64_t size = 32;

		if ( packet [ 0 ] == X11_REPLY || ( packet [ 0 ] & 0x7Fu ) == X11_GENERIC_EVENT )
			size += static_cast < int64_t > ( x11_read32 ( packet + 4 ) ) * 4;

		if ( link.in.count ( ) - link.in_at < size )
			break;

		if ( packet [ 0 ] != X11_REPLY && packet [ 0 ] != X11_ERROR && ( packet [ 0 ] & 0x7Fu ) != X11_GENERIC_EVENT ) {

			link.events.add ( packet, 32 );
			link.in_at += 32;

			continue;

		}

		bool stray = link.awaiting == 0 || x11_read16 ( packet + 2 ) != ( link.awaiting & 0xFFFFu );

		if ( ( packet [ 0 ] & 0x7Fu ) == X11_GENERIC_EVENT || stray ) {

			if ( packet [ 0 ] == X11_ERROR )
				x11_note_error ( link, packet );

			link.in_at += static_cast < int32_t > ( size );

			continue;

		}

		break;

	}

	if ( link.in_at > 0 && link.in_at == link.in.count ( ) ) {

		link.in.clear ( );
		link.in_at = 0;

	}

	return true;

}

bool os::x11_reply ( x11_link& link, uint32_t sequence, stock::list < uint8_t >& reply ) {

	reply.clear ( );

	if ( !x11_flush ( link ) )
		return false;

	link.awaiting = sequence;

	bool fine = x11_reply_wait ( link, sequence, reply );

	link.awaiting = 0;

	return fine;

}

bool os::x11_reply_wait ( x11_link& link, uint32_t sequence, stock::list < uint8_t >& reply ) {

	for ( int32_t rounds = 0; rounds < 4000; rounds++ ) {

		while ( link.in.count ( ) - link.in_at >= 32 ) {

			const uint8_t* packet = link.in.data ( ) + link.in_at;
			int64_t size = 32;

			if ( packet [ 0 ] == X11_REPLY || ( packet [ 0 ] & 0x7Fu ) == X11_GENERIC_EVENT )
				size += static_cast < int64_t > ( x11_read32 ( packet + 4 ) ) * 4;

			if ( link.in.count ( ) - link.in_at < size )
				break;

			if ( packet [ 0 ] != X11_REPLY && packet [ 0 ] != X11_ERROR ) {

				if ( ( packet [ 0 ] & 0x7Fu ) != X11_GENERIC_EVENT )
					link.events.add ( packet, 32 );

				link.in_at += static_cast < int32_t > ( size );

				continue;

			}

			bool mine = x11_read16 ( packet + 2 ) == ( sequence & 0xFFFFu );
			bool fine = packet [ 0 ] == X11_REPLY;

			if ( !fine )
				x11_note_error ( link, packet );

			if ( mine && fine )
				reply.add ( packet, static_cast < int32_t > ( size ) );

			link.in_at += static_cast < int32_t > ( size );

			if ( mine )
				return fine;

		}

		if ( link.in_at > 0 && link.in_at == link.in.count ( ) ) {

			link.in.clear ( );
			link.in_at = 0;

		}

		if ( !x11_read ( link, 5000000 ) )
			return false;

	}

	return false;

}

bool os::x11_next_event ( x11_link& link, uint8_t* event ) {

	if ( link.events.count ( ) - link.events_at < X11_EVENT_SIZE ) {

		link.events.clear ( );
		link.events_at = 0;

		if ( link.in_at > 0 && link.in_at == link.in.count ( ) ) {

			link.in.clear ( );
			link.in_at = 0;

		}

		return false;

	}

	stock::bytes_copy ( event, link.events.data ( ) + link.events_at, X11_EVENT_SIZE );
	link.events_at += X11_EVENT_SIZE;

	return true;

}

uint16_t os::x11_read16 ( const uint8_t* at ) {

	return static_cast < uint16_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) );

}

uint32_t os::x11_read32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

}

uint32_t os::x11_atom ( x11_link& link, const char* name ) {

	int32_t size = stock::length ( name );
	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, X11_INTERN_ATOM, 0, 2 + ( size + 3 ) / 4 );

	x11_put16 ( link.out, static_cast < uint32_t > ( size ) );
	x11_put16 ( link.out, 0 );
	x11_put_bytes ( link.out, name, size );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 12 )
		return 0;

	return x11_read32 ( reply.data ( ) + 8 );

}

void os::x11_change_property ( x11_link& link, uint32_t window, uint32_t property, uint32_t type, uint8_t format, const void* data, int32_t count ) {

	int32_t bytes = count * ( format / 8 );

	x11_begin ( link, X11_CHANGE_PROPERTY, 0, 6 + ( bytes + 3 ) / 4 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, property );
	x11_put32 ( link.out, type );
	x11_put8 ( link.out, format );
	x11_put8 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put32 ( link.out, static_cast < uint32_t > ( count ) );
	x11_put_bytes ( link.out, data, bytes );

}

bool os::x11_get_property ( x11_link& link, uint32_t window, uint32_t property, uint32_t type, stock::list < uint8_t >& value ) {

	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, X11_GET_PROPERTY, 0, 6 );

	value.clear ( );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, property );
	x11_put32 ( link.out, type );
	x11_put32 ( link.out, 0 );
	x11_put32 ( link.out, 0x100000u );

	if ( !x11_reply ( link, sequence, reply ) || reply.count ( ) < 32 )
		return false;

	int64_t bytes = static_cast < int64_t > ( x11_read32 ( reply.data ( ) + 16 ) ) * ( reply [ 1 ] / 8 );

	if ( reply [ 1 ] == 0 || bytes > reply.count ( ) - 32 )
		return false;

	value.add ( reply.data ( ) + 32, static_cast < int32_t > ( bytes ) );

	return true;

}

void os::x11_configure ( x11_link& link, uint32_t window, uint32_t mask, const int32_t* values, int32_t count ) {

	x11_begin ( link, X11_CONFIGURE_WINDOW, 0, 3 + count );
	x11_put32 ( link.out, window );
	x11_put16 ( link.out, mask );
	x11_put16 ( link.out, 0 );

	for ( int32_t i = 0; i < count; i++ )
		x11_put32 ( link.out, static_cast < uint32_t > ( values [ i ] ) );

}

bool os::x11_put_image ( x11_link& link, uint32_t window, const uint32_t* pixels, int32_t width, int32_t height ) {

	if ( !pixels || width <= 0 || height <= 0 || link.image_bits != 32 )
		return false;

	int64_t row = static_cast < int64_t > ( width ) * 4;
	int32_t rows = static_cast < int32_t > ( stock::max < int64_t > ( 1, ( link.request_most - 32 ) / row ) );

	if ( row + 32 > link.request_most )
		return false;

	for ( int32_t y = 0; y < height; y += rows ) {

		int32_t count = stock::min ( rows, height - y );
		int64_t bytes = row * count;

		x11_begin ( link, X11_PUT_IMAGE, 2, static_cast < int32_t > ( 6 + bytes / 4 ) );
		x11_put32 ( link.out, window );
		x11_put32 ( link.out, link.gc );
		x11_put16 ( link.out, static_cast < uint32_t > ( width ) );
		x11_put16 ( link.out, static_cast < uint32_t > ( count ) );
		x11_put16 ( link.out, 0 );
		x11_put16 ( link.out, static_cast < uint32_t > ( y ) );
		x11_put8 ( link.out, 0 );
		x11_put8 ( link.out, link.screen.depth );
		x11_put16 ( link.out, 0 );
		x11_put_bytes ( link.out, pixels + static_cast < int64_t > ( y ) * width, static_cast < int32_t > ( bytes ) );

		if ( !x11_flush ( link ) )
			return false;

	}

	return true;

}

void os::x11_send_state ( x11_link& link, uint32_t window, bool add, uint32_t first, uint32_t second ) {

	x11_begin ( link, X11_SEND_EVENT, 0, 11 );
	x11_put32 ( link.out, link.screen.root );
	x11_put32 ( link.out, 0x180000u );
	x11_put8 ( link.out, X11_CLIENT_MESSAGE );
	x11_put8 ( link.out, 32 );
	x11_put16 ( link.out, 0 );
	x11_put32 ( link.out, window );
	x11_put32 ( link.out, link.net_state );
	x11_put32 ( link.out, add ? 1u : 0u );
	x11_put32 ( link.out, first );
	x11_put32 ( link.out, second );
	x11_put32 ( link.out, 1 );
	x11_put32 ( link.out, 0 );

}

uint32_t os::x11_cursor ( x11_link& link, int32_t which ) {

	const uint32_t glyphs [ X11_CURSOR_GLYPHS ] = { 68, 152, 60, 108, 116, 14, 12, 52, 34, 150, 150, 24, 68 };

	if ( which < 0 || which >= X11_CURSOR_GLYPHS )
		return 0;

	if ( link.cursors [ which ] )
		return link.cursors [ which ];

	if ( !link.cursor_font ) {

		link.cursor_font = x11_new_id ( link );
		x11_begin ( link, X11_OPEN_FONT, 0, 3 + ( 6 + 3 ) / 4 );
		x11_put32 ( link.out, link.cursor_font );
		x11_put16 ( link.out, 6 );
		x11_put16 ( link.out, 0 );
		x11_put_bytes ( link.out, "cursor", 6 );

	}

	uint32_t made = x11_new_id ( link );

	x11_begin ( link, X11_CREATE_GLYPH_CURSOR, 0, 8 );
	x11_put32 ( link.out, made );
	x11_put32 ( link.out, link.cursor_font );
	x11_put32 ( link.out, link.cursor_font );
	x11_put16 ( link.out, glyphs [ which ] );
	x11_put16 ( link.out, glyphs [ which ] + 1 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0 );
	x11_put16 ( link.out, 0xFFFF );
	x11_put16 ( link.out, 0xFFFF );
	x11_put16 ( link.out, 0xFFFF );
	link.cursors [ which ] = made;

	return made;

}

int32_t os::x11_dpi ( x11_link& link ) {

	stock::list < uint8_t > value;

	if ( !x11_get_property ( link, link.screen.root, X11_ATOM_RESOURCE_MANAGER, X11_ATOM_STRING, value ) )
		return 96;

	stock::text resources ( reinterpret_cast < const char* > ( value.data ( ) ), value.count ( ) );
	int32_t at = resources.find ( "Xft.dpi:" );

	if ( at < 0 )
		return 96;

	at += 8;

	while ( at < resources.size ( ) && ( resources [ at ] == ' ' || resources [ at ] == '\t' ) )
		at++;

	int32_t dpi = 0;

	while ( at < resources.size ( ) && resources [ at ] >= '0' && resources [ at ] <= '9' )
		dpi = dpi * 10 + ( resources [ at++ ] - '0' );

	return dpi >= 48 && dpi <= 960 ? dpi : 96;

}

#endif