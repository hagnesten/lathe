#include "program/handling/handling.h"
#include "program/brightening/brightening.h"
#include "workshop/arriving/arriving.h"
#include "graphics/offscreen/offscreen.h"
#include "os/window/window/window.h"
#include "os/window/window_events/window_events.h"
#include "os/window/window_input/window_input.h"
#include "os/window/dialogs/dialogs.h"
#include "os/time/clock/clock.h"
#include "play/interface/interface.h"
#include "world/assets/assets.h"
#include "os/threading/locks/locks.h"
#include "workshop/calling/calling.h"
#include "os/window/appearance/appearance.h"
#include "os/window/cursors/cursors.h"
#include "os/window/clipboard/clipboard.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool program::editing_handled ( workshop::shell& made, const os::event& got ) {

	play::play_state& steered = workshop::shell_steered ( made );
	const float* fit = made.game_fit;
	os::event seen = got;
	bool starts = got.kind == os::event_kind::CONTACT_DOWN || got.kind == os::event_kind::MOUSE_DOWN;
	bool contact = got.kind >= os::event_kind::CONTACT_DOWN && got.kind <= os::event_kind::CONTACT_CANCELED;
	float x = contact ? got.touch.x : static_cast < float > ( got.x );
	float y = contact ? got.touch.y : static_cast < float > ( got.y );
	bool inside = x >= fit [ 0 ] && y >= fit [ 1 ] && x < fit [ 0 ] + fit [ 2 ] && y < fit [ 1 ] + fit [ 3 ];

	if ( starts && ( !inside || made.ui.popup_id != 0 || ( !contact && workshop::shell_looks ( made ) ) ) )
		return false;

	seen.touch.x = ( x - fit [ 0 ] ) / made.game_scale;
	seen.touch.y = ( y - fit [ 1 ] ) / made.game_scale;
	seen.x = static_cast < int32_t > ( seen.touch.x );
	seen.y = static_cast < int32_t > ( seen.touch.y );
	steered.handling.fingers.unit = made.handset.device == HANDSETS_NONE ? made.dpi / made.game_scale : workshop::handsets_of ( made.handset ).density;
	workshop::handsets_finger ( made.handset, seen );

	return play::handling_event ( steered, seen, false, made.held );

}

bool program::editing_event ( workshop::shell& made, const os::window* shown, const os::event& got, editing_hands& hands, editing_hdr& hdr ) {

	gui::pointer_state& pointer = hands.pointer;

	bool handled = made.play.playing && !made.previewing.active && editing_handled ( made, got );

	if ( made.captured && made.play.playing && !handled ) {

		input::stamps_note ( made.held.changes, got );
		play::interface_key ( made.previewing.active ? made.previewing.stage : made.play.stage, got );

	}

	if ( made.sensing.on )
		input::stamps_note ( made.sensing.seen.changes, got );

	if ( got.kind == os::event_kind::CLOSE_REQUESTED )
		return workshop::shell_ask_leave ( made, SHELL_LEAVE_WINDOW, -1, stock::text ( ) );

	if ( got.kind == os::event_kind::FOCUS_LOST && workshop::shell_looks ( made ) )
		workshop::shell_capture ( made, false );

	if ( got.kind == os::event_kind::APPEARANCE_CHANGED ) {

		made.system_light = os::appearance_light ( );

	} else if ( got.kind == os::event_kind::DPI_CHANGED || got.kind == os::event_kind::MONITOR_CHANGED || got.kind == os::event_kind::MONITORS_CHANGED ) {

		if ( got.kind != os::event_kind::MONITORS_CHANGED )
			made.dpi = got.scale > 0.0f ? got.scale : made.dpi;

		if ( got.kind != os::event_kind::DPI_CHANGED ) {

			editing_hdr_facts ( made, shown );
			hdr.range = made.hdr_range != 0 ? -1 : hdr.range;

		}

	} else if ( got.kind == os::event_kind::MOUSE_MOVED || got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP ) {

		pointer.x = static_cast < float > ( got.x );
		pointer.y = static_cast < float > ( got.y );
		pointer.inside = true;

		if ( got.button == os::mouse_button::LEFT && got.kind == os::event_kind::MOUSE_DOWN ) {

			int64_t at = os::clock_now ( );

			pointer.twice = at - hands.pressed_at < EDITING_TWICE && stock::abs ( pointer.x - hands.pressed_x ) <= EDITING_TWICE_REACH && stock::abs ( pointer.y - hands.pressed_y ) <= EDITING_TWICE_REACH;
			hands.pressed_at = pointer.twice ? 0 : at;
			hands.pressed_x = pointer.x;
			hands.pressed_y = pointer.y;

		}

		editing_button ( pointer, hands.buttons, got );

	} else if ( got.kind == os::event_kind::MOUSE_WHEEL ) {

		if ( editing_held ( shown, os::key::CONTROL_LEFT, os::key::CONTROL_RIGHT ) )
			hands.zoom_wheel += got.delta_y;
		else
			pointer.wheel += got.delta_y;

		pointer.wheel_across += got.delta_x;

	} else if ( got.kind == os::event_kind::MOUSE_LEFT ) {

		pointer.inside = false;

	} else if ( got.kind == os::event_kind::FILES_DROPPED ) {

		stock::list < stock::text > dropped;

		os::event_texts ( got, dropped );
		workshop::shell_dropped ( made, dropped );

	} else if ( made.captured ) {

		if ( got.kind == os::event_kind::KEY_DOWN && got.pressed == os::key::ESCAPE )
			workshop::shell_capture ( made, false );

	} else if ( got.kind == os::event_kind::TEXT ) {

		const char* letters = os::event_text ( got );

		if ( letters && static_cast < uint8_t > ( letters [ 0 ] ) >= 32 && letters [ 0 ] != 127 )
			made.ui.keys.typed = stock::writer ( ).add ( made.ui.keys.typed ).add ( letters ).take ( );

	} else if ( got.kind == os::event_kind::KEY_DOWN ) {

		editing_key ( made, shown, got );

	}

	return false;

}

void program::editing_key ( workshop::shell& made, const os::window* shown, const os::event& got ) {

	gui::keyboard_state& keys = made.ui.keys;
	stock::writer chord;

	keys.backspace = keys.backspace || got.pressed == os::key::BACKSPACE;
	keys.erase = keys.erase || got.pressed == os::key::DELETE;
	keys.enter = keys.enter || got.pressed == os::key::ENTER || got.pressed == os::key::NUMPAD_ENTER;
	keys.escape = keys.escape || got.pressed == os::key::ESCAPE;
	keys.left = keys.left || got.pressed == os::key::LEFT;
	keys.right = keys.right || got.pressed == os::key::RIGHT;
	keys.up = keys.up || got.pressed == os::key::UP;
	keys.down = keys.down || got.pressed == os::key::DOWN;
	keys.home = keys.home || got.pressed == os::key::HOME;
	keys.end = keys.end || got.pressed == os::key::END;
	keys.tab = keys.tab || got.pressed == os::key::TAB;
	keys.pressed = stock::text ( os::key_name ( got.pressed ) );

	if ( got.pressed >= os::key::CONTROL_LEFT && got.pressed <= os::key::META_RIGHT )
		return;

	if ( ( got.modifiers & WINDOW_MODIFIER_CONTROL ) != 0 || editing_held ( shown, os::key::CONTROL_LEFT, os::key::CONTROL_RIGHT ) )
		chord.add ( "Ctrl+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_SHIFT ) != 0 || editing_held ( shown, os::key::SHIFT_LEFT, os::key::SHIFT_RIGHT ) )
		chord.add ( "Shift+" );

	if ( ( got.modifiers & WINDOW_MODIFIER_ALT ) != 0 || editing_held ( shown, os::key::ALT_LEFT, os::key::ALT_RIGHT ) )
		chord.add ( "Alt+" );

	chord.add ( os::key_name ( got.pressed ) );
	keys.chord = stock::text ( chord.get ( ) );
	keys.chords.push ( keys.chord );

	if ( made.ui.focus == 0 && !got.repeat )
		workshop::shell_shortcut ( made, chord.get ( ) );

}

bool program::editing_held ( const os::window* shown, os::key left, os::key right ) {

	return os::key_down ( shown, left ) || os::key_down ( shown, right );

}