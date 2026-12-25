#include "program/feeding/feeding.h"
#include "os/files/files/files.h"
#include "os/window/window_events/window_events.h"
#include "os/window/keys/keys.h"
#include "os/window/window_input/window_input.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/utf/utf.h"

bool program::feeding_read ( const stock::text& path, stock::list < feed_step >& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.clear ( );

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	const char* letters = reinterpret_cast < const char* > ( bytes.data ( ) );
	int32_t start = 0;
	int32_t line = 0;

	for ( int32_t at = 0; at <= bytes.count ( ); at++ ) {

		if ( at < bytes.count ( ) && letters [ at ] != '\n' )
			continue;

		stock::list < stock::text > words;
		feed_step step;

		line++;
		feeding_split ( letters + start, at - start, words );
		start = at + 1;

		if ( words.empty ( ) || ( line == 1 && words [ 0 ] == "lathe" ) )
			continue;

		if ( !feeding_line ( words, step, why ) ) {

			why = stock::writer ( ).add ( path ).letter ( ':' ).number ( line ).add ( ": " ).add ( why ).take ( );

			return false;

		}

		if ( out.count ( ) >= FEEDING_STEPS_MOST ) {

			why = stock::writer ( ).add ( "a feed holds at most " ).number ( FEEDING_STEPS_MOST ).add ( " steps" ).take ( );

			return false;

		}

		out.push ( stock::move ( step ) );

	}

	return true;

}

void program::feeding_split ( const char* letters, int32_t size, stock::list < stock::text >& out ) {

	int32_t at = 0;

	while ( at < size ) {

		while ( at < size && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' ) )
			at++;

		if ( at >= size )
			break;

		stock::writer word;

		if ( letters [ at ] == '"' ) {

			at++;

			while ( at < size && letters [ at ] != '"' ) {

				if ( letters [ at ] == '\\' && at + 1 < size ) {

					at++;
					word.letter ( letters [ at ] == 'n' ? '\n' : letters [ at ] == 't' ? '\t' : letters [ at ] );

				} else {

					word.letter ( letters [ at ] );

				}

				at++;

			}

			at++;

		} else {

			while ( at < size && letters [ at ] != ' ' && letters [ at ] != '\t' && letters [ at ] != '\r' )
				word.letter ( letters [ at++ ] );

		}

		out.push ( stock::text ( word.get ( ), word.size ( ) ) );

	}

}

bool program::feeding_line ( const stock::list < stock::text >& words, feed_step& out, stock::text& why ) {

	int64_t number = 0;
	const char* kinds [ FEEDING_KINDS ] = { "move", "press", "release", "click", "type", "key", "wheel", "grab", "probe", "hold", "let", "turn", "window" };

	if ( words.count ( ) < 3 || !( words [ 0 ] == "at" ) || !feeding_number ( words [ 1 ], number ) || number < 0 ) {

		why = stock::text ( "a step is: at <frame> <what> ..." );

		return false;

	}

	out.frame = static_cast < int32_t > ( number );
	out.kind = -1;

	for ( int32_t i = 0; i < FEEDING_KINDS; i++ )
		if ( words [ 2 ] == kinds [ i ] )
			out.kind = i;

	if ( out.kind < 0 ) {

		why = stock::text ( "the step is move, press, release, click, type, key, hold, let, wheel, turn, window, grab or probe" );

		return false;

	}

	if ( out.kind == FEEDING_PROBE )
		return true;

	if ( out.kind == FEEDING_WINDOW ) {

		if ( words.count ( ) != 4 || !feeding_number ( words [ 3 ], number ) || number < 0 || number > FEEDING_WINDOWS_MOST ) {

			why = stock::text ( "window takes the number of a view's own window, or 0 for the main one" );

			return false;

		}

		out.x = static_cast < int32_t > ( number );

		return true;

	}

	if ( out.kind == FEEDING_TYPE || out.kind == FEEDING_GRAB ) {

		if ( words.count ( ) != 4 ) {

			why = stock::text ( "type and grab take one quoted word" );

			return false;

		}

		out.words = words [ 3 ];

		return true;

	}

	if ( out.kind == FEEDING_HOLD || out.kind == FEEDING_LET ) {

		out.pressed = words.count ( ) == 4 ? feeding_held ( words [ 3 ] ) : os::key::NONE;

		if ( out.pressed == os::key::NONE ) {

			why = stock::text ( "hold and let take one key, such as Alt, Ctrl, Shift or W" );

			return false;

		}

		return true;

	}

	if ( out.kind == FEEDING_KEY ) {

		out.pressed = words.count ( ) == 4 ? feeding_key ( words [ 3 ], out.modifiers ) : os::key::NONE;

		if ( out.pressed == os::key::NONE ) {

			why = stock::text ( "key takes a key name such as Enter, Escape, Tab or Ctrl+S" );

			return false;

		}

		return true;

	}

	int64_t x = 0;
	int64_t y = 0;

	if ( words.count ( ) < 5 || !feeding_number ( words [ 3 ], x ) || !feeding_number ( words [ 4 ], y ) ) {

		why = stock::text ( out.kind == FEEDING_TURN ? "turn takes how far the mouse moves across and down, in its own steps" : "the step takes x and y in the window's pixels" );

		return false;

	}

	out.x = static_cast < int32_t > ( x );
	out.y = static_cast < int32_t > ( y );

	if ( words.count ( ) > 5 && out.kind == FEEDING_WHEEL ) {

		int64_t notches = 0;

		if ( !feeding_number ( words [ 5 ], notches ) ) {

			why = stock::text ( "wheel takes a whole number of notches" );

			return false;

		}

		out.amount = static_cast < float > ( notches );

	} else if ( words.count ( ) > 5 ) {

		out.button = words [ 5 ] == "right" ? os::mouse_button::RIGHT : words [ 5 ] == "middle" ? os::mouse_button::MIDDLE : os::mouse_button::LEFT;

	}

	return true;

}

void program::feeding_send ( os::event made ) {

	made.fed = true;
	os::event_push ( made );

}

bool program::feeding_input ( const os::event& got ) {

	switch ( got.kind ) {

		case os::event_kind::MOUSE_MOVED:
		case os::event_kind::MOUSE_MOTION:
		case os::event_kind::MOUSE_DOWN:
		case os::event_kind::MOUSE_UP:
		case os::event_kind::MOUSE_WHEEL:
		case os::event_kind::MOUSE_LEFT:
		case os::event_kind::MOUSE_ENTERED:
		case os::event_kind::KEY_DOWN:
		case os::event_kind::KEY_UP:
		case os::event_kind::TEXT:
			return true;

		default:
			return false;

	}

}

bool program::feeding_number ( const stock::text& word, int64_t& out ) {

	stock::scanned read = stock::scan_number ( word.get ( ), word.size ( ), out );

	return read.fine && read.used == word.size ( );

}

os::key program::feeding_held ( const stock::text& name ) {

	uint32_t modifiers = 0;

	if ( name == "Ctrl" || name == "Control" )
		return os::key::CONTROL_LEFT;

	if ( name == "Shift" )
		return os::key::SHIFT_LEFT;

	if ( name == "Alt" )
		return os::key::ALT_LEFT;

	os::key found = feeding_key ( name, modifiers );

	return modifiers == 0 ? found : os::key::NONE;

}

int64_t program::feeding_elapsed ( bool fed, int64_t interval, int64_t now, int64_t previous ) {

	return fed ? interval : now - previous;

}

os::key program::feeding_key ( const stock::text& name, uint32_t& modifiers ) {

	stock::text rest = name;

	modifiers = 0;

	for ( int32_t round = 0; round < 3; round++ ) {

		if ( rest.starts ( "Ctrl+" ) ) {

			modifiers |= WINDOW_MODIFIER_CONTROL;
			rest = rest.part ( 5, rest.size ( ) - 5 );

		} else if ( rest.starts ( "Shift+" ) ) {

			modifiers |= WINDOW_MODIFIER_SHIFT;
			rest = rest.part ( 6, rest.size ( ) - 6 );

		} else if ( rest.starts ( "Alt+" ) ) {

			modifiers |= WINDOW_MODIFIER_ALT;
			rest = rest.part ( 4, rest.size ( ) - 4 );

		}

	}

	for ( int32_t i = 1; i < static_cast < int32_t > ( os::key::COUNT ); i++ ) {

		const char* known = os::key_name ( static_cast < os::key > ( i ) );

		if ( known && rest == known )
			return static_cast < os::key > ( i );

	}

	return os::key::NONE;

}

void program::feeding_push ( os::window* shown, const feed_step& step, int32_t& at_x, int32_t& at_y ) {

	if ( step.kind == FEEDING_MOVE || step.kind == FEEDING_PRESS || step.kind == FEEDING_RELEASE || step.kind == FEEDING_CLICK || step.kind == FEEDING_WHEEL ) {

		os::event moved = os::event_make ( shown, os::event_kind::MOUSE_MOVED );

		at_x = step.x;
		at_y = step.y;
		moved.x = at_x;
		moved.y = at_y;
		feeding_send ( moved );

	}

	if ( step.kind == FEEDING_PRESS || step.kind == FEEDING_CLICK ) {

		os::event down = os::event_make ( shown, os::event_kind::MOUSE_DOWN );

		down.x = at_x;
		down.y = at_y;
		down.button = step.button;
		os::window_hold_button ( shown, step.button, true );
		feeding_send ( down );

	}

	if ( step.kind == FEEDING_RELEASE || step.kind == FEEDING_CLICK ) {

		os::event up = os::event_make ( shown, os::event_kind::MOUSE_UP );

		up.x = at_x;
		up.y = at_y;
		up.button = step.button;
		os::window_hold_button ( shown, step.button, false );
		feeding_send ( up );

	}

	if ( step.kind == FEEDING_WHEEL ) {

		os::event turned = os::event_make ( shown, os::event_kind::MOUSE_WHEEL );

		turned.x = at_x;
		turned.y = at_y;
		turned.delta_y = step.amount;
		feeding_send ( turned );

	}

	if ( step.kind == FEEDING_TURN ) {

		os::event turned = os::event_make ( shown, os::event_kind::MOUSE_MOTION );

		turned.delta_x = static_cast < float > ( step.x );
		turned.delta_y = static_cast < float > ( step.y );
		feeding_send ( turned );

	}

	if ( step.kind == FEEDING_HOLD || step.kind == FEEDING_LET ) {

		bool holding = step.kind == FEEDING_HOLD;
		os::event made = os::event_make ( shown, holding ? os::event_kind::KEY_DOWN : os::event_kind::KEY_UP );

		os::window_hold_key ( shown, step.pressed, holding );
		made.pressed = step.pressed;
		made.modifiers = shown ? os::key_modifiers ( shown ) : 0u;
		feeding_send ( made );

	}

	if ( step.kind == FEEDING_KEY ) {

		os::event down = os::event_make ( shown, os::event_kind::KEY_DOWN );
		os::event up = os::event_make ( shown, os::event_kind::KEY_UP );

		down.pressed = step.pressed;
		down.modifiers = step.modifiers;
		up.pressed = step.pressed;
		up.modifiers = step.modifiers;
		feeding_send ( down );
		feeding_send ( up );

	}

	if ( step.kind == FEEDING_TYPE ) {

		int32_t at = 0;

		while ( at < step.words.size ( ) ) {

			int32_t from = at;

			at++;

			while ( at < step.words.size ( ) && ( static_cast < uint8_t > ( step.words [ at ] ) & 0xC0u ) == 0x80u )
				at++;

			os::event typed = os::event_make ( shown, os::event_kind::TEXT );

			typed.code = static_cast < uint8_t > ( step.words [ from ] );
			feeding_send ( typed );

			os::event* kept = os::event_last ( );

			if ( kept )
				os::event_keep ( *kept, step.words.get ( ) + from, at - from );

		}

	}

}