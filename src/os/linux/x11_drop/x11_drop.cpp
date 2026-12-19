#include "os/linux/x11_drop/x11_drop.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/window/window/window.h"
#include "os/window/window_input/window_input.h"
#include "os/window/drop_paths/drop_paths.h"
#include "stock/memory/bytes/bytes.h"

#if defined ( __linux__ )

void os::x11_drop_start ( x11_link& link ) {

	link.xdnd_aware = x11_atom ( link, "XdndAware" );
	link.xdnd_enter = x11_atom ( link, "XdndEnter" );
	link.xdnd_position = x11_atom ( link, "XdndPosition" );
	link.xdnd_status = x11_atom ( link, "XdndStatus" );
	link.xdnd_leave = x11_atom ( link, "XdndLeave" );
	link.xdnd_drop = x11_atom ( link, "XdndDrop" );
	link.xdnd_finished = x11_atom ( link, "XdndFinished" );
	link.xdnd_selection = x11_atom ( link, "XdndSelection" );
	link.xdnd_types = x11_atom ( link, "XdndTypeList" );
	link.xdnd_copy = x11_atom ( link, "XdndActionCopy" );
	link.uri_list = x11_atom ( link, DROP_PATHS_KIND );

}

void os::x11_drop_aware ( x11_link& link, uint32_t window ) {

	uint32_t version = X11_DROP_VERSION;

	if ( link.xdnd_aware != 0 )
		x11_change_property ( link, window, link.xdnd_aware, X11_ATOM_ATOM, 32, &version, 1 );

}

bool os::x11_drop_event ( x11_link& link, const uint8_t* event ) {

	if ( ( event [ 0 ] & 0x7Fu ) != X11_CLIENT_MESSAGE || event [ 1 ] != 32 || link.xdnd_enter == 0 )
		return false;

	uint32_t target = x11_read32 ( event + 4 );
	uint32_t type = x11_read32 ( event + 8 );
	const uint8_t* data = event + 12;
	uint32_t source = x11_read32 ( data );

	if ( type == link.xdnd_enter ) {

		uint32_t version = x11_read32 ( data + 4 ) >> 24;

		x11_drop_forget ( link );

		if ( version < X11_DROP_OLDEST )
			return true;

		link.drag_source = source;
		link.drag_target = target;
		link.drag_version = version < X11_DROP_VERSION ? version : X11_DROP_VERSION;
		link.drag_files = x11_drop_offers_files ( link, source, data );

		return true;

	}

	if ( type != link.xdnd_position && type != link.xdnd_leave && type != link.xdnd_drop )
		return false;

	if ( link.drag_source == 0 || source != link.drag_source )
		return true;

	if ( type == link.xdnd_leave ) {

		x11_drop_forget ( link );

		return true;

	}

	if ( type == link.xdnd_position ) {

		uint32_t at = x11_read32 ( data + 8 );
		bool wanted = link.drag_files && window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( target ) ) ) != nullptr;
		uint32_t words [ 5 ] = { target, ( wanted ? X11_DROP_ACCEPT : 0u ) | X11_DROP_EVERY_MOVE, 0, 0, wanted ? link.xdnd_copy : 0u };

		link.drag_target = target;
		x11_drop_place ( link, target, static_cast < int16_t > ( at >> 16 ), static_cast < int16_t > ( at & 0xFFFFu ) );
		x11_drop_message ( link, source, link.xdnd_status, words );

		return true;

	}

	bool taken = x11_drop_take ( link, target, x11_read32 ( data + 8 ) );
	bool told = link.drag_version >= X11_DROP_VERSION;
	uint32_t words [ 5 ] = { target, taken && told ? X11_DROP_ACCEPT : 0u, taken && told ? link.xdnd_copy : 0u, 0, 0 };

	x11_drop_message ( link, source, link.xdnd_finished, words );
	x11_drop_forget ( link );

	return true;

}

bool os::x11_drop_offers_files ( x11_link& link, uint32_t source, const uint8_t* data ) {

	stock::list < uint8_t > value;

	if ( ( x11_read32 ( data + 4 ) & X11_DROP_MORE_TYPES ) != 0 && x11_get_property ( link, source, link.xdnd_types, X11_ATOM_ATOM, value ) ) {

		for ( int32_t i = 0; i + 4 <= value.count ( ); i += 4 )
			if ( x11_read32 ( value.data ( ) + i ) == link.uri_list )
				return true;

		return false;

	}

	for ( int32_t i = 2; i < 5; i++ )
		if ( x11_read32 ( data + i * 4 ) == link.uri_list )
			return true;

	return false;

}

void os::x11_drop_place ( x11_link& link, uint32_t target, int32_t root_x, int32_t root_y ) {

	stock::list < uint8_t > reply;
	uint32_t sequence = x11_begin ( link, X11_TRANSLATE_COORDINATES, 0, 4 );

	x11_put32 ( link.out, link.screen.root );
	x11_put32 ( link.out, target );
	x11_put16 ( link.out, static_cast < uint32_t > ( root_x ) );
	x11_put16 ( link.out, static_cast < uint32_t > ( root_y ) );

	if ( x11_reply ( link, sequence, reply ) && reply.count ( ) >= 16 ) {

		link.drag_x = static_cast < int16_t > ( x11_read16 ( reply.data ( ) + 12 ) );
		link.drag_y = static_cast < int16_t > ( x11_read16 ( reply.data ( ) + 14 ) );

		return;

	}

	const window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( target ) ) );

	link.drag_x = root_x - ( on ? on->x : 0 );
	link.drag_y = root_y - ( on ? on->y : 0 );

}

bool os::x11_drop_take ( x11_link& link, uint32_t target, uint32_t time ) {

	window* on = window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( target ) ) );
	stock::list < uint8_t > got;
	stock::list < stock::text > paths;
	char host [ DROP_PATHS_HOST_ROOM ] = { };
	uint32_t kind = 0;

	if ( !on || !link.drag_files || !x11_selection_convert_at ( link, target, link.xdnd_selection, link.uri_list, time, got, kind ) )
		return false;

	drop_host ( host, DROP_PATHS_HOST_ROOM );

	if ( drop_paths ( reinterpret_cast < const char* > ( got.data ( ) ), got.count ( ), host, paths ) == 0 )
		return false;

	window_note_paths ( on, link.drag_x, link.drag_y, paths );

	return true;

}

void os::x11_drop_message ( x11_link& link, uint32_t to, uint32_t type, const uint32_t* words ) {

	uint8_t event [ X11_EVENT_SIZE ] = { };

	event [ 0 ] = X11_CLIENT_MESSAGE;
	event [ 1 ] = 32;
	stock::bytes_copy ( event + 4, &to, 4 );
	stock::bytes_copy ( event + 8, &type, 4 );
	stock::bytes_copy ( event + 12, words, 20 );
	x11_send_event ( link, to, event );
	x11_flush ( link );

}

void os::x11_drop_forget ( x11_link& link ) {

	link.drag_source = 0;
	link.drag_target = 0;
	link.drag_version = 0;
	link.drag_files = false;

}

#endif