#include "os/window/touching/touching.h"
#include "os/window/window/window.h"

int32_t os::touching_find ( const touching& of, uint32_t id ) {

	for ( int32_t i = 0; i < of.live.count ( ); i++ )
		if ( of.live [ i ].id == id )
			return i;

	return TOUCHING_NONE;

}

void os::window_note_contact ( window* on, event_kind kind, const contact& what ) {

	touching& of = on->input.touch;
	int32_t at = touching_find ( of, what.id );
	bool starts = kind == event_kind::CONTACT_DOWN;
	bool hovers = kind == event_kind::CONTACT_MOVED && what.tool != contact_tool::FINGER;

	if ( starts ? at != TOUCHING_NONE || of.live.count ( ) >= TOUCHING_MOST : at == TOUCHING_NONE && !hovers )
		return;

	event made = event_make ( on, kind );

	made.touch = what;
	made.touch.down = starts || ( kind == event_kind::CONTACT_MOVED && at != TOUCHING_NONE );
	made.x = static_cast < int32_t > ( what.x );
	made.y = static_cast < int32_t > ( what.y );
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

	if ( starts )
		of.live.push ( made.touch );
	else if ( at != TOUCHING_NONE && kind == event_kind::CONTACT_MOVED )
		of.live [ at ] = made.touch;
	else if ( at != TOUCHING_NONE )
		of.live.remove ( at );

	window_lead_contact ( on, kind, what );

}

void os::window_lead_contact ( window* on, event_kind kind, const contact& what ) {

	touching& of = on->input.touch;
	bool starts = kind == event_kind::CONTACT_DOWN && !of.led;
	bool leads = starts || ( of.led ? of.leader == what.id : what.tool != contact_tool::FINGER );

	if ( !leads )
		return;

	event made = event_make ( on, event_kind::MOUSE_MOVED );

	made.touched = true;
	made.x = kind == event_kind::CONTACT_CANCELED ? TOUCHING_AWAY : static_cast < int32_t > ( what.x );
	made.y = kind == event_kind::CONTACT_CANCELED ? TOUCHING_AWAY : static_cast < int32_t > ( what.y );
	made.modifiers = window_modifiers_now ( on );
	event_push ( made );

	if ( kind == event_kind::CONTACT_MOVED )
		return;

	if ( starts ) {

		of.leader = what.id;
		of.button = what.barrel ? mouse_button::RIGHT : mouse_button::LEFT;

	}

	of.led = starts;
	made.kind = starts ? event_kind::MOUSE_DOWN : event_kind::MOUSE_UP;
	made.button = of.button;
	event_push ( made );

	if ( starts || what.tool != contact_tool::FINGER )
		return;

	made.kind = event_kind::MOUSE_LEFT;
	event_push ( made );

}

void os::window_cancel_contacts ( window* on ) {

	while ( !on->input.touch.live.empty ( ) ) {

		contact last = on->input.touch.live.back ( );

		window_note_contact ( on, event_kind::CONTACT_CANCELED, last );

	}

}