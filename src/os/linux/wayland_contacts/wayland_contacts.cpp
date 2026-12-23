#include "os/linux/wayland_contacts/wayland_contacts.h"
#include "os/window/touching/touching.h"
#include "os/time/clock/clock.h"

#if defined ( __linux__ )

void os::wayland_contacts_start ( wayland_link& link ) {

	uint32_t version = 0;

	link.tablets = wayland_bind ( link, "zwp_tablet_manager_v2", 1, wayland_kind::TABLETS, version );

	if ( link.tablets == 0 || link.seat == 0 )
		return;

	uint32_t made = wayland_new ( link, wayland_kind::TABLET_SEAT );
	int32_t at = wayland_begin ( link, link.tablets, 0 );

	wayland_put ( link.out, made );
	wayland_put ( link.out, link.seat );
	wayland_end ( link.out, at );

}

void os::wayland_contacts_seat ( wayland_link& link ) {

	if ( ( link.seat_abilities & WAYLAND_SEAT_TOUCH ) == 0 || link.touch != 0 )
		return;

	link.touch = wayland_new ( link, wayland_kind::TOUCH );

	int32_t at = wayland_begin ( link, link.seat, 2 );

	wayland_put ( link.out, link.touch );
	wayland_end ( link.out, at );

}

bool os::wayland_contacts_event ( wayland_link& link, wayland_kind kind, uint32_t object, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( kind == wayland_kind::TOUCH ) {

		wayland_touch_event ( link, opcode, body, size );

		return true;

	}

	if ( kind == wayland_kind::TABLET_SEAT ) {

		wayland_tool made;

		made.id = wayland_get ( body, size, at );

		if ( opcode == 1 && made.id >= WAYLAND_SERVER_FIRST && !wayland_tool_of ( link, made.id ) )
			link.tools.push ( made );

		return true;

	}

	wayland_tool* tool = object >= WAYLAND_SERVER_FIRST ? wayland_tool_of ( link, object ) : nullptr;

	if ( tool )
		wayland_tool_event ( link, *tool, opcode, body, size );

	return tool != nullptr;

}

void os::wayland_touch_event ( wayland_link& link, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;

	if ( opcode == 0 ) {

		link.input_serial = wayland_get ( body, size, at );

		uint32_t time = wayland_get ( body, size, at );
		wayland_finger made;

		made.surface = wayland_get ( body, size, at );
		made.id = wayland_get ( body, size, at );

		if ( link.fingers.count ( ) >= TOUCHING_MOST )
			return;

		link.fingers.push ( made );
		wayland_touch_note ( link, made.id, event_kind::CONTACT_DOWN, time, body, size, at );

	} else if ( opcode == 1 ) {

		link.input_serial = wayland_get ( body, size, at );

		uint32_t time = wayland_get ( body, size, at );

		wayland_touch_note ( link, wayland_get ( body, size, at ), event_kind::CONTACT_UP, time, body, size, at );

	} else if ( opcode == 2 ) {

		uint32_t time = wayland_get ( body, size, at );
		uint32_t id = wayland_get ( body, size, at );

		wayland_touch_note ( link, id, event_kind::CONTACT_MOVED, time, body, size, at );

	} else if ( opcode == 4 ) {

		while ( !link.fingers.empty ( ) )
			wayland_touch_note ( link, link.fingers.back ( ).id, event_kind::CONTACT_CANCELED, 0, body, size, at );

	}

}

void os::wayland_touch_note ( wayland_link& link, uint32_t id, event_kind kind, uint32_t milliseconds, const uint8_t* body, int32_t size, int32_t at ) {

	int32_t found = link.fingers.count ( ) - 1;

	while ( found >= 0 && link.fingers [ found ].id != id )
		found--;

	if ( found < 0 )
		return;

	wayland_finger& finger = link.fingers [ found ];
	window* on = wayland_window_of ( link, finger.surface );
	int64_t now = clock_now ( );
	event_moment heard ( kind == event_kind::CONTACT_CANCELED ? now : event_time ( events_now.clock, milliseconds, now ) );

	if ( kind == event_kind::CONTACT_DOWN || kind == event_kind::CONTACT_MOVED ) {

		float scale = on ? on->scale / WAYLAND_FIXED : 0.0f;

		finger.x = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) * scale;
		finger.y = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) * scale;

	}

	contact made;

	made.id = id;
	made.pressure = kind == event_kind::CONTACT_UP || kind == event_kind::CONTACT_CANCELED ? 0.0f : 1.0f;
	made.x = finger.x;
	made.y = finger.y;

	if ( kind == event_kind::CONTACT_UP || kind == event_kind::CONTACT_CANCELED )
		link.fingers.remove ( found );

	if ( on )
		window_note_contact ( on, kind, made );

}

void os::wayland_tool_event ( wayland_link& link, wayland_tool& tool, uint32_t opcode, const uint8_t* body, int32_t size ) {

	int32_t at = 0;
	window* on = wayland_window_of ( link, tool.surface );
	float scale = on ? on->scale : 1.0f;

	if ( opcode == 0 ) {

		tool.type = wayland_get ( body, size, at );

	} else if ( opcode == 3 ) {

		tool.pressed = tool.pressed || wayland_get ( body, size, at ) == WAYLAND_TOOL_PRESSURE;

	} else if ( opcode == 5 ) {

		wayland_contacts_leave ( link, tool.surface );
		wayland_end ( link.out, wayland_begin ( link, tool.id, 1 ) );
		link.tools.remove ( static_cast < int32_t > ( &tool - link.tools.data ( ) ) );
		wayland_flush ( link );

	} else if ( opcode == 6 ) {

		link.input_serial = wayland_get ( body, size, at );
		wayland_get ( body, size, at );
		tool.surface = wayland_get ( body, size, at );

	} else if ( opcode == 7 ) {

		tool.away = true;

	} else if ( opcode == 8 ) {

		link.input_serial = wayland_get ( body, size, at );
		tool.lands = true;

	} else if ( opcode == 9 ) {

		tool.lifts = true;

	} else if ( opcode == 10 ) {

		tool.now.x = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) * scale / WAYLAND_FIXED;
		tool.now.y = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) * scale / WAYLAND_FIXED;

	} else if ( opcode == 11 ) {

		tool.now.pressure = static_cast < float > ( wayland_get ( body, size, at ) ) / WAYLAND_TOOL_PRESSURE_FULL;

	} else if ( opcode == 13 ) {

		tool.now.tilt_x = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / WAYLAND_FIXED;
		tool.now.tilt_y = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / WAYLAND_FIXED;

	} else if ( opcode == 14 ) {

		tool.now.twist = static_cast < float > ( static_cast < int32_t > ( wayland_get ( body, size, at ) ) ) / WAYLAND_FIXED;

	} else if ( opcode == 17 ) {

		link.input_serial = wayland_get ( body, size, at );

		if ( wayland_get ( body, size, at ) == WAYLAND_BUTTON_STYLUS )
			tool.now.barrel = wayland_get ( body, size, at ) == 1;

	} else if ( opcode == 18 ) {

		wayland_tool_frame ( link, tool, wayland_get ( body, size, at ) );

	}

}

void os::wayland_tool_frame ( wayland_link& link, wayland_tool& tool, uint32_t milliseconds ) {

	window* on = wayland_window_of ( link, tool.surface );
	event_moment heard ( event_time ( events_now.clock, milliseconds, clock_now ( ) ) );

	tool.now.id = tool.id;
	tool.now.tool = tool.type == WAYLAND_TOOL_ERASER ? contact_tool::ERASER : contact_tool::PEN;

	if ( tool.lands && !tool.pressed )
		tool.now.pressure = 1.0f;

	if ( tool.lifts || tool.away )
		tool.now.pressure = 0.0f;

	if ( on ) {

		if ( tool.lands )
			window_note_contact ( on, event_kind::CONTACT_DOWN, tool.now );

		if ( tool.lifts )
			window_note_contact ( on, event_kind::CONTACT_UP, tool.now );

		if ( !tool.lands && !tool.lifts && !tool.away )
			window_note_contact ( on, event_kind::CONTACT_MOVED, tool.now );

	}

	if ( tool.away )
		tool.surface = 0;

	tool.lands = false;
	tool.lifts = false;
	tool.away = false;

}

os::wayland_tool* os::wayland_tool_of ( wayland_link& link, uint32_t id ) {

	for ( wayland_tool& one : link.tools )
		if ( one.id == id )
			return &one;

	return nullptr;

}

void os::wayland_contacts_leave ( wayland_link& link, uint32_t surface ) {

	window* on = wayland_window_of ( link, surface );

	if ( on )
		window_cancel_contacts ( on );

	for ( int32_t i = link.fingers.count ( ) - 1; i >= 0; i-- )
		if ( link.fingers [ i ].surface == surface )
			link.fingers.remove ( i );

	for ( wayland_tool& one : link.tools )
		if ( one.surface == surface )
			one.surface = 0;

}

#endif