#include "os/linux/wayland_relative/wayland_relative.h"
#include "os/window/window_input/window_input.h"
#include "os/time/clock/clock.h"

#if defined ( __linux__ )

void os::wayland_relative_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.hold.relatives = wayland_bind ( link, "zwp_relative_pointer_manager_v1", 1, wayland_kind::RELATIVES, version );
	link.hold.constraints = wayland_bind ( link, "zwp_pointer_constraints_v1", 1, wayland_kind::CONSTRAINTS, version );

}

bool os::wayland_relative_known ( const wayland_link& link ) {

	return link.hold.relatives != 0 && link.hold.constraints != 0;

}

bool os::wayland_relative_hold ( wayland_link& link, const window* on ) {

	const wayland_view* view = static_cast < const wayland_view* > ( on->presenter );

	if ( !view || link.pointer == 0 || !wayland_relative_known ( link ) )
		return false;

	link.hold.surface = view->surface;
	link.hold.relative = wayland_new ( link, wayland_kind::RELATIVE );

	int32_t at = wayland_begin ( link, link.hold.relatives, 1 );

	wayland_put ( link.out, link.hold.relative );
	wayland_put ( link.out, link.pointer );
	wayland_end ( link.out, at );
	link.hold.locked = wayland_new ( link, wayland_kind::LOCKED );
	at = wayland_begin ( link, link.hold.constraints, 1 );
	wayland_put ( link.out, link.hold.locked );
	wayland_put ( link.out, link.hold.surface );
	wayland_put ( link.out, link.pointer );
	wayland_put ( link.out, 0 );
	wayland_put ( link.out, WAYLAND_LOCK_PERSISTENT );
	wayland_end ( link.out, at );
	wayland_flush ( link );

	return true;

}

void os::wayland_relative_free ( wayland_link& link ) {

	if ( link.hold.surface == 0 )
		return;

	wayland_end ( link.out, wayland_begin ( link, link.hold.locked, 0 ) );
	wayland_end ( link.out, wayland_begin ( link, link.hold.relative, 0 ) );
	wayland_flush ( link );
	link.hold.locked = 0;
	link.hold.relative = 0;
	link.hold.surface = 0;

}

void os::wayland_relative_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	window* on = wayland_window_of ( link, link.hold.surface );
	int32_t at = 0;

	if ( opcode != 0 || !on )
		return;

	uint64_t high = wayland_get ( body, size, at );
	uint64_t microseconds = high << 32 | wayland_get ( body, size, at );

	at += 8;

	double x = static_cast < double > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / 256.0;
	double y = static_cast < double > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / 256.0;
	event_moment heard ( event_time ( events_now.clock, static_cast < uint32_t > ( microseconds / 1000 ), clock_now ( ) ) );

	window_note_drift ( on, x, y );

}

#endif