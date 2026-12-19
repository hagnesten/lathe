#include "play/interface/interface.h"
#include "stock/strings/writer/writer.h"

void play::interface_event ( gui::stage& on, const os::event& got ) {

	gui::pointer_state& pointer = on.pointer;

	if ( got.kind == os::event_kind::MOUSE_MOVED || got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP ) {

		pointer.x = static_cast < float > ( got.x );
		pointer.y = static_cast < float > ( got.y );
		pointer.inside = true;

		if ( got.button != os::mouse_button::LEFT || got.kind == os::event_kind::MOUSE_MOVED )
			return;

		if ( got.kind == os::event_kind::MOUSE_DOWN ) {

			pointer.down = true;
			on.fresh = true;

		} else if ( on.fresh ) {

			on.late = true;

		} else {

			pointer.down = false;

		}

	} else if ( got.kind == os::event_kind::MOUSE_WHEEL ) {

		pointer.wheel += got.delta_y;

	} else if ( got.kind == os::event_kind::MOUSE_LEFT ) {

		pointer.inside = false;

	} else {

		interface_key ( on, got );

	}

}

void play::interface_key ( gui::stage& on, const os::event& got ) {

	gui::keyboard_state& keys = on.keys;

	if ( got.kind == os::event_kind::TEXT ) {

		const char* letters = os::event_text ( got );

		if ( letters && static_cast < uint8_t > ( letters [ 0 ] ) >= 32 && letters [ 0 ] != 127 )
			keys.typed = stock::text ( stock::writer ( ).add ( keys.typed ).add ( letters ).get ( ) );

		return;

	}

	if ( got.kind != os::event_kind::KEY_DOWN )
		return;

	keys.backspace = keys.backspace || got.pressed == os::key::BACKSPACE;
	keys.erase = keys.erase || got.pressed == os::key::DELETE;
	keys.enter = keys.enter || got.pressed == os::key::ENTER || got.pressed == os::key::NUMPAD_ENTER;
	keys.escape = keys.escape || got.pressed == os::key::ESCAPE;
	keys.left = keys.left || got.pressed == os::key::LEFT;
	keys.right = keys.right || got.pressed == os::key::RIGHT;
	keys.home = keys.home || got.pressed == os::key::HOME;
	keys.end = keys.end || got.pressed == os::key::END;
	keys.tab = keys.tab || got.pressed == os::key::TAB;

	if ( got.pressed >= os::key::CONTROL_LEFT && got.pressed <= os::key::META_RIGHT )
		return;

	stock::writer chord;

	if ( ( got.modifiers & WINDOW_MODIFIER_CONTROL ) != 0 )
		chord.add ( "Ctrl+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_SHIFT ) != 0 )
		chord.add ( "Shift+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_ALT ) != 0 )
		chord.add ( "Alt+" );

	chord.add ( os::key_name ( got.pressed ) );
	keys.chord = stock::text ( chord.get ( ) );
	keys.chords.push ( keys.chord );

}

void play::interface_settle ( gui::stage& on ) {

	on.fresh = false;

	if ( !on.late )
		return;

	on.pointer.down = false;
	on.late = false;

}