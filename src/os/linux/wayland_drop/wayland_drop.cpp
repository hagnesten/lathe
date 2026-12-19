#include "os/linux/wayland_drop/wayland_drop.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/wayland_scale/wayland_scale.h"
#include "os/window/window_input/window_input.h"
#include "os/window/drop_paths/drop_paths.h"
#include "stock/strings/text/text.h"

#if defined ( __linux__ )

void os::wayland_drop_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 1 ) {

		wayland_drop_enter ( link, body, size );

	} else if ( opcode == 2 ) {

		wayland_drop_forget ( link );

	} else if ( opcode == 3 ) {

		wayland_get ( body, size, at );

		uint32_t x = wayland_get ( body, size, at );

		wayland_drop_place ( link, x, wayland_get ( body, size, at ) );

	} else if ( opcode == 4 ) {

		wayland_drop_take ( link );

	}

	wayland_flush ( link );

}

void os::wayland_drop_enter ( wayland_link& link, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	wayland_drop_forget ( link );
	link.drop_serial = wayland_get ( body, size, at );
	link.drop_surface = wayland_get ( body, size, at );

	uint32_t x = wayland_get ( body, size, at );
	uint32_t y = wayland_get ( body, size, at );

	link.drop_offer = wayland_get ( body, size, at );
	wayland_drop_place ( link, x, y );

	wayland_offer* offer = wayland_offer_of ( link, link.drop_offer );

	if ( !offer )
		return;

	bool wanted = offer->files && wayland_window_of ( link, link.drop_surface ) != nullptr;

	offer->dragged = true;
	at = wayland_begin ( link, offer->id, 0 );
	wayland_put ( link.out, link.drop_serial );
	wayland_put_text ( link.out, wanted ? DROP_PATHS_KIND : nullptr, wanted ? stock::length ( DROP_PATHS_KIND ) : 0 );
	wayland_end ( link.out, at );

	if ( link.data_version < 3 )
		return;

	at = wayland_begin ( link, offer->id, 4 );
	wayland_put ( link.out, wanted ? WAYLAND_DROP_COPY : 0u );
	wayland_put ( link.out, wanted ? WAYLAND_DROP_COPY : 0u );
	wayland_end ( link.out, at );

}

void os::wayland_drop_place ( wayland_link& link, uint32_t x, uint32_t y ) {

	window* on = wayland_window_of ( link, link.drop_surface );
	float scale = on ? on->scale : 1.0f;

	link.drop_x = wayland_point ( x, scale );
	link.drop_y = wayland_point ( y, scale );

}

void os::wayland_drop_take ( wayland_link& link ) {

	wayland_offer* offer = wayland_offer_of ( link, link.drop_offer );
	window* on = wayland_window_of ( link, link.drop_surface );
	bool able = offer && on && offer->files && ( link.data_version < 3 || offer->action != 0 );
	int32_t files [ 2 ] = { -1, -1 };

	if ( able && !linux_failed ( linux_call ( LINUX_CALL_PIPE2, files, LINUX_O_CLOEXEC ) ) ) {

		stock::list < char > got;
		stock::list < stock::text > paths;
		char host [ DROP_PATHS_HOST_ROOM ] = { };
		int32_t at = wayland_begin ( link, offer->id, 1 );

		wayland_put_text ( link.out, DROP_PATHS_KIND, stock::length ( DROP_PATHS_KIND ) );
		wayland_end ( link.out, at );
		link.out_files.push ( files [ 1 ] );

		bool fine = wayland_flush ( link ) && wayland_pipe_read ( files [ 0 ], WAYLAND_DROP_WAIT, WAYLAND_DROP_MOST, got );

		linux_call ( LINUX_CALL_CLOSE, files [ 0 ] );
		drop_host ( host, DROP_PATHS_HOST_ROOM );

		if ( fine && drop_paths ( got.data ( ), got.count ( ), host, paths ) > 0 )
			window_note_paths ( on, link.drop_x, link.drop_y, paths );

		if ( link.data_version >= 3 ) {

			at = wayland_begin ( link, offer->id, 3 );
			wayland_end ( link.out, at );

		}

	}

	wayland_drop_forget ( link );

}

void os::wayland_drop_forget ( wayland_link& link ) {

	if ( link.drop_offer != 0 && link.drop_offer != link.selection )
		wayland_offer_drop ( link, link.drop_offer );

	link.drop_offer = 0;
	link.drop_surface = 0;
	link.drop_serial = 0;

}

#endif