#include "play/interface/interface.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/containers/sorting/sorting.h"
#include "content/cooking/serving/serving.h"
#include "fonts/file/view/view.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void play::interface_event ( gui::stage& on, const os::event& got ) {

	gui::pointer_state& pointer = on.pointer;

	if ( got.kind == os::event_kind::MOUSE_MOVED || got.kind == os::event_kind::MOUSE_DOWN || got.kind == os::event_kind::MOUSE_UP ) {

		pointer.x = static_cast < float > ( got.x );
		pointer.y = static_cast < float > ( got.y );
		pointer.inside = true;

		if ( got.button == os::mouse_button::RIGHT && got.kind != os::event_kind::MOUSE_MOVED ) {

			bool pressed = got.kind == os::event_kind::MOUSE_DOWN;

			on.right_late = !pressed && on.right_fresh;
			on.right_fresh = on.right_fresh || pressed;
			pointer.right = pressed || on.right_late;

			return;

		}

		if ( got.button != os::mouse_button::LEFT || got.kind == os::event_kind::MOUSE_MOVED )
			return;

		if ( got.kind == os::event_kind::MOUSE_DOWN ) {

			pointer.down = true;
			pointer.aimed = true;
			on.fresh = true;

		} else if ( on.fresh ) {

			on.late = true;

		} else {

			pointer.down = false;
			pointer.aimed = false;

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
	keys.up = keys.up || got.pressed == os::key::UP;
	keys.down = keys.down || got.pressed == os::key::DOWN;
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

	if ( stamp == on.sheet_stamp && size == on.sheet_size && interface_fonts_stamp ( on.font_paths ) == on.font_stamp )
		return false;

	return interface_style_read ( on );

}

bool play::interface_style_read ( gui::stage& on ) {

	on.prompted.clear ( );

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

	on.font_paths.clear ( );

	for ( const gui::sheet_font& font : made.fonts )
		on.font_paths.push ( stock::path_is_absolute ( font.path ) ? font.path : stock::path_join ( on.sheet_root, font.path ) );

	on.font_stamp = interface_fonts_stamp ( on.font_paths );

	if ( !interface_fonts_load ( on.sheet_root, made, loaded, why ) ) {

		on.sheet_problem = stock::text ( stock::writer ( ).add ( stock::path_name ( on.sheet_path ) ).add ( ", " ).add ( why ).get ( ) );

		return false;

	}

	for ( int32_t i = 0; i < SHEET_FONTS_MOST; i++ ) {

		on.fonts [ i ].bytes = stock::move ( loaded [ i ].bytes );
		on.fonts [ i ].face = loaded [ i ].face;
		on.fonts [ i ].open = loaded [ i ].open;
		on.fonts [ i ].id = loaded [ i ].open ? on.face_first + on.fonts_made++ : 0u;

	}

	gui::stage_use_sheet ( on, made );
	on.sheet_problem = stock::text ( );

	return true;

}

uint64_t play::interface_files_stamp ( const stock::list < stock::text >& paths ) {

	uint64_t mixed = 0;

	for ( const stock::text& path : paths ) {

		int64_t stamp = 0;
		int64_t size = -1;

		os::file_modified ( path, stamp );
		os::file_size ( path, size );
		mixed = ( mixed ^ static_cast < uint64_t > ( stamp ) ) * 0x9e3779b97f4a7c15ull + static_cast < uint64_t > ( size );

	}

	return mixed;

}

uint64_t play::interface_fonts_stamp ( const stock::list < stock::text >& paths ) {

	uint64_t mixed = interface_files_stamp ( paths );
	stock::list < content::settled_setting > settled;

	for ( const stock::text& path : paths ) {

		stock::text words = content::serving_settled ( path, settled ) ? content::defaults_words ( settled ) : stock::text ( );

		mixed = mixed * 0x9e3779b97f4a7c15ull + stock::hash_bytes ( words.get ( ), words.size ( ) );

	}

	return mixed;

}

bool play::interface_fonts_load ( const stock::text& root, const gui::sheet& made, gui::stage_font* out, stock::text& why ) {

	for ( int32_t i = 0; i < made.fonts.count ( ) && i < SHEET_FONTS_MOST; i++ ) {

		const gui::sheet_font& font = made.fonts [ i ];
		stock::text path = stock::path_is_absolute ( font.path ) ? font.path : stock::path_join ( root, font.path );

		if ( content::mounting_load ( path, out [ i ].bytes ) != os::file_error::NONE ) {

			why = stock::text ( stock::writer ( ).add ( "the font " ).add ( font.name ).add ( " cannot be read from " ).add ( path ).get ( ) );

			return false;

		}

		if ( !fonts::face_open ( fonts::view { out [ i ].bytes.data ( ), out [ i ].bytes.count ( ) }, 0, out [ i ].face ) ) {

			why = stock::text ( stock::writer ( ).add ( "the font " ).add ( font.name ).add ( " in " ).add ( path ).add ( " does not open: " ).add ( fonts::face_problem ( fonts::view { out [ i ].bytes.data ( ), out [ i ].bytes.count ( ) } ) ).get ( ) );

			return false;

		}

		out [ i ].open = true;

	}

	return true;

}

void play::interface_steer ( gui::stage& on, const input::action_map& map, input::action_player& player, const input::device_frame& now, double seconds ) {

	const gui::sheet_steer& settings = on.styled.steer;

	if ( on.desk )
		input::remapping_listen ( *on.desk, now );

	player.uncovered = true;
	input::actions_sample ( map, player, now, static_cast < int64_t > ( seconds * 1.0e9 ) );

	const input::action_value* move = input::actions_value ( map, player, settings.navigate.get ( ) );
	const input::action_value* confirm = input::actions_value ( map, player, settings.confirm.get ( ) );
	const input::action_value* back = input::actions_value ( map, player, settings.back.get ( ) );
	const input::action_value* menu = input::actions_value ( map, player, settings.menu.get ( ) );
	int32_t dx = 0;
	int32_t dy = 0;

	if ( move ) {

		float across = move->x < 0.0f ? -move->x : move->x;
		float down = move->y < 0.0f ? -move->y : move->y;

		if ( across >= settings.push && across >= down )
			dx = move->x < 0.0f ? -1 : 1;
		else if ( down >= settings.push )
			dy = move->y < 0.0f ? -1 : 1;

	}

	if ( dx != on.repeat_dx || dy != on.repeat_dy ) {

		on.repeat_dx = dx;
		on.repeat_dy = dy;
		on.repeat_at = seconds + static_cast < double > ( settings.delay );

		if ( dx != 0 || dy != 0 ) {

			on.steer.dx = dx;
			on.steer.dy = dy;

		}

	} else if ( ( dx != 0 || dy != 0 ) && seconds >= on.repeat_at ) {

		on.repeat_at = seconds + static_cast < double > ( settings.every );
		on.steer.dx = dx;
		on.steer.dy = dy;

	}

	on.steer.confirm = on.steer.confirm || ( confirm && confirm->pressed );
	on.steer.back = on.steer.back || ( back && back->pressed );
	on.steer.menu = on.steer.menu || ( menu && menu->pressed );

}

void play::interface_strings_load ( gui::stage& on, const stock::text& root, const stock::text& folder, const stock::text& language ) {

	stock::list < os::folder_entry > found;
	gui::language_set made;
	stock::text path = folder.empty ( ) ? stock::text ( ) : stock::path_is_absolute ( folder ) ? folder : stock::path_join ( root, folder );
	stock::text kept ( gui::stage_language ( on, nullptr ) );

	on.strings_root = root;
	on.strings_folder = folder;
	on.strings_language = language;
	on.strings_problem = stock::text ( );
	on.strings_stamp = interface_strings_stamp ( on );
	on.strings_checked = 0;

	if ( path.empty ( ) ) {

		on.languages = gui::language_set ( );

		return;

	}

	if ( os::folder_list ( path, found ) != os::file_error::NONE ) {

		on.strings_problem = stock::text ( stock::writer ( ).add ( "cannot read the string tables in " ).add ( path ).get ( ) );
		on.languages = gui::language_set ( );

		return;

	}

	stock::sort_stable ( found, [ ] ( const os::folder_entry& a, const os::folder_entry& b ) {

		return a.name < b.name;

	} );

	for ( const os::folder_entry& entry : found ) {

		stock::list < uint8_t > bytes;
		gui::language_table table;
		stock::text why;

		if ( entry.folder || !interface_strings_file ( entry.name ) )
			continue;

		if ( os::file_load ( stock::path_join ( path, entry.name ), bytes ) != os::file_error::NONE || !gui::strings_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), table, why ) ) {

			if ( on.strings_problem.empty ( ) )
				on.strings_problem = stock::text ( stock::writer ( ).add ( entry.name ).add ( ", " ).add ( why.empty ( ) ? stock::text ( "cannot be read" ) : why ).get ( ) );

			continue;

		}

		if ( gui::strings_table ( made, table.code.get ( ) ) != STRINGS_NONE ) {

			if ( on.strings_problem.empty ( ) )
				on.strings_problem = stock::text ( stock::writer ( ).add ( entry.name ).add ( " speaks " ).add ( table.code ).add ( ", which another table speaks already" ).get ( ) );

			continue;

		}

		made.tables.push ( stock::move ( table ) );

	}

	made.fallback = gui::strings_table ( made, language.get ( ) );

	if ( made.fallback == STRINGS_NONE && !made.tables.empty ( ) )
		made.fallback = 0;

	made.current = made.fallback;

	if ( !kept.empty ( ) )
		gui::strings_pick ( made, kept.get ( ) );

	on.languages = stock::move ( made );

}

void play::interface_strings_want ( gui::stage& on, const stock::text& root, const stock::text& folder, const stock::text& language ) {

	if ( root != on.strings_root || folder != on.strings_folder || language != on.strings_language )
		interface_strings_load ( on, root, folder, language );

}

uint64_t play::interface_strings_stamp ( const gui::stage& on ) {

	stock::list < os::folder_entry > found;
	stock::list < stock::text > paths;
	stock::text path = on.strings_folder.empty ( ) ? stock::text ( ) : stock::path_is_absolute ( on.strings_folder ) ? on.strings_folder : stock::path_join ( on.strings_root, on.strings_folder );

	if ( path.empty ( ) || os::folder_list ( path, found ) != os::file_error::NONE )
		return 0;

	for ( const os::folder_entry& entry : found )
		if ( !entry.folder && interface_strings_file ( entry.name ) )
			paths.push ( stock::path_join ( path, entry.name ) );

	return interface_files_stamp ( paths );

}

bool play::interface_strings_poll ( gui::stage& on, int64_t now ) {

	if ( on.strings_folder.empty ( ) || ( on.strings_checked != 0 && now >= on.strings_checked && now - on.strings_checked < INTERFACE_POLL ) )
		return false;

	on.strings_checked = now;

	if ( interface_strings_stamp ( on ) == on.strings_stamp )
		return false;

	gui::language_set before = on.languages;
	stock::text root = on.strings_root;
	stock::text folder = on.strings_folder;
	stock::text language = on.strings_language;

	interface_strings_load ( on, root, folder, language );
	on.strings_checked = now;

	if ( on.strings_problem.empty ( ) || before.tables.empty ( ) )
		return true;

	on.languages = stock::move ( before );

	return false;

}

bool play::interface_strings_file ( const stock::text& name ) {

	return name.ends ( ".strings" ) && name.size ( ) > 8;

}

void play::interface_settle ( gui::stage& on ) {

	on.fresh = false;
	on.right_fresh = false;

	if ( on.right_late )
		on.pointer.right = false;

	on.right_late = false;

	if ( !on.late )
		return;

	on.pointer.down = false;
	on.pointer.aimed = false;
	on.late = false;

}