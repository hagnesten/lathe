#include "play/interface/interface.h"
#include "os/files/files/files.h"
#include "fonts/file/view/view.h"
#include "stock/strings/paths/paths.h"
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

void play::interface_style_load ( gui::stage& on, const stock::text& root, const stock::text& relative ) {

	gui::sheet plain;

	on.sheet_root = root;
	on.sheet_path = relative.empty ( ) ? stock::text ( ) : stock::path_is_absolute ( relative ) ? relative : stock::path_join ( root, relative );
	on.sheet_problem = stock::text ( );
	on.sheet_stamp = 0;
	on.sheet_size = -1;
	on.sheet_checked = 0;

	if ( on.sheet_path.empty ( ) ) {

		gui::stage_use_sheet ( on, plain );

		return;

	}

	interface_style_read ( on );

}

void play::interface_style_want ( gui::stage& on, const stock::text& root, const stock::text& relative ) {

	stock::text wanted = relative.empty ( ) ? stock::text ( ) : stock::path_is_absolute ( relative ) ? relative : stock::path_join ( root, relative );

	if ( wanted != on.sheet_path || ( !wanted.empty ( ) && root != on.sheet_root ) )
		interface_style_load ( on, root, relative );

}

bool play::interface_style_poll ( gui::stage& on, int64_t now ) {

	if ( on.sheet_path.empty ( ) || ( on.sheet_checked != 0 && now >= on.sheet_checked && now - on.sheet_checked < INTERFACE_POLL ) )
		return false;

	int64_t stamp = 0;
	int64_t size = -1;

	on.sheet_checked = now;
	os::file_modified ( on.sheet_path, stamp );
	os::file_size ( on.sheet_path, size );

	if ( stamp == on.sheet_stamp && size == on.sheet_size )
		return false;

	return interface_style_read ( on );

}

bool play::interface_style_read ( gui::stage& on ) {

	stock::list < uint8_t > bytes;
	gui::sheet made;
	gui::stage_font loaded [ SHEET_FONTS_MOST ];
	stock::text why;

	os::file_modified ( on.sheet_path, on.sheet_stamp );
	os::file_size ( on.sheet_path, on.sheet_size );

	if ( os::file_load ( on.sheet_path, bytes ) != os::file_error::NONE ) {

		on.sheet_problem = stock::text ( stock::writer ( ).add ( "cannot read the style sheet " ).add ( on.sheet_path ).get ( ) );

		return false;

	}

	if ( !gui::sheet_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), made, why ) ) {

		on.sheet_problem = stock::text ( stock::writer ( ).add ( stock::path_name ( on.sheet_path ) ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	if ( !interface_fonts_load ( on.sheet_root, made, loaded, why ) ) {

		on.sheet_problem = stock::text ( stock::writer ( ).add ( stock::path_name ( on.sheet_path ) ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i < SHEET_FONTS_MOST; i++ ) {

		on.fonts [ i ].bytes = stock::move ( loaded [ i ].bytes );
		on.fonts [ i ].face = loaded [ i ].face;
		on.fonts [ i ].open = loaded [ i ].open;
		on.fonts [ i ].id = loaded [ i ].open ? STAGE_FACE_FIRST + on.fonts_made++ : 0u;

	}

	gui::stage_use_sheet ( on, made );
	on.sheet_problem = stock::text ( );

	return true;

}

bool play::interface_fonts_load ( const stock::text& root, const gui::sheet& made, gui::stage_font* out, stock::text& why ) {

	for ( int32_t i = 0; i < made.fonts.count ( ) && i < SHEET_FONTS_MOST; i++ ) {

		const gui::sheet_font& font = made.fonts [ i ];
		stock::text path = stock::path_is_absolute ( font.path ) ? font.path : stock::path_join ( root, font.path );

		if ( os::file_load ( path, out [ i ].bytes ) != os::file_error::NONE ) {

			why = stock::text ( stock::writer ( ).add ( "the font " ).add ( font.name ).add ( " cannot be read from " ).add ( path ).get ( ) );

			return false;

		}

		if ( !fonts::face_open ( fonts::view { out [ i ].bytes.data ( ), out [ i ].bytes.count ( ) }, 0, out [ i ].face ) ) {

			why = stock::text ( stock::writer ( ).add ( "the font " ).add ( font.name ).add ( " in " ).add ( path ).add ( " is not a font Lathe reads" ).get ( ) );

			return false;

		}

		out [ i ].open = true;

	}

	return true;

}

void play::interface_settle ( gui::stage& on ) {

	on.fresh = false;

	if ( !on.late )
		return;

	on.pointer.down = false;
	on.late = false;

}