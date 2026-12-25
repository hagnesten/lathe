#include "workshop/keying/keying.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::keying_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "shortcut_set",
			.title = "Set shortcut",
			.shape = gui::glyph::RENAME,
			.description = "Gives an action the keys that run it, or takes them away; keys another action has are refused. The editor keeps them for next time.",
			.menu = "Edit/Shortcuts/Set shortcut",
			.keywords = "keys keyboard bind chord hotkey",
			.journaled = false,
			.run = keying_run,
			.arguments = {
				{ .name = "action", .tip = "The action's name, such as edit_undo", .required = true },
				{ .name = "keys", .tip = "The keys, such as Ctrl+Shift+U; none takes the shortcut away" }
			}
		},
		{
			.name = "shortcut_reset",
			.title = "Reset shortcuts",
			.shape = gui::glyph::UNDO,
			.description = "Gives an action its own shortcut back, or every action when none is named. The editor keeps them for next time.",
			.menu = "Edit/Shortcuts/Reset shortcuts",
			.keywords = "keys keyboard default restore",
			.journaled = false,
			.run = keying_reset_run,
			.arguments = { { .name = "action", .tip = "The action's name; every action when left out" } }
		},
		{
			.name = "shortcut_export",
			.title = "Export shortcuts",
			.shape = gui::glyph::SEND,
			.description = "Writes the shortcuts that differ from their actions' own to a file, for another computer or person to import.",
			.menu = "Edit/Shortcuts/Export shortcuts to file",
			.keywords = "keys keyboard share save write",
			.journaled = false,
			.run = keying_export,
			.arguments = { { .name = "path", .tip = "The file in full, or a folder to write " KEYING_FILE " into", .required = true } }
		},
		{
			.name = "shortcut_import",
			.title = "Import shortcuts",
			.shape = gui::glyph::BRING,
			.description = "Takes every shortcut from an exported file; actions the file does not name get their own back. The editor keeps them for next time.",
			.menu = "Edit/Shortcuts/Import shortcuts from file",
			.keywords = "keys keyboard share load read",
			.journaled = false,
			.run = keying_import,
			.arguments = { { .name = "path", .tip = "The exported file in full", .required = true } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::keying_export ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.registry ) {

		out.message = stock::text ( "there are no shortcuts to export here" );

		return false;

	}

	stock::text path = stock::path_normalize ( stock::text ( given.get ( "path" ) ) );

	if ( os::file_is_folder ( path ) )
		path = stock::path_join ( path, KEYING_FILE );

	if ( !keying_save ( *at.registry, path, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "shortcuts written to " ).add ( path ).take ( );

	return true;

}

bool workshop::keying_import ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.registry ) {

		out.message = stock::text ( "there are no shortcuts to change here" );

		return false;

	}

	stock::text path = stock::path_normalize ( stock::text ( given.get ( "path" ) ) );
	stock::list < uint8_t > bytes;
	stock::lines_document document;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) || !stock::lines_heads ( document, "shortcuts" ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " does not hold shortcuts" ).take ( );

		return false;

	}

	keying_reset ( *at.registry, nullptr, out.message );

	int32_t applied = keying_load ( *at.registry, path );

	if ( !at.shortcuts.empty ( ) && !keying_save ( *at.registry, at.shortcuts, out.message ) )
		return false;

	out.message = stock::writer ( ).number ( applied ).add ( applied == 1 ? " shortcut taken from " : " shortcuts taken from " ).add ( path ).take ( );

	return true;

}

const workshop::action_definition* workshop::keying_holder ( const action_registry& registry, const stock::text& keys ) {

	for ( const action_definition& one : registry.actions )
		if ( !keys.empty ( ) && one.shortcut == keys )
			return &one;

	return nullptr;

}

bool workshop::keying_reset_run ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.registry ) {

		out.message = stock::text ( "there are no shortcuts to change here" );

		return false;

	}

	const char* action = given.get ( "action" );
	bool one = action && action [ 0 ];

	if ( !keying_reset ( *at.registry, one ? action : nullptr, out.message ) )
		return false;

	if ( !at.shortcuts.empty ( ) && !keying_save ( *at.registry, at.shortcuts, out.message ) )
		return false;

	if ( !one ) {

		out.message = stock::text ( "every action has its own shortcut again" );

		return true;

	}

	const action_definition* found = actions_find ( *at.registry, action );

	out.message = stock::text ( found->shortcut.empty ( ) ? stock::writer ( ).add ( action ).add ( " has no shortcut of its own" ).get ( ) : stock::writer ( ).add ( action ).add ( " runs on " ).add ( found->shortcut ).add ( " again" ).get ( ) );

	return true;

}

bool workshop::keying_reset ( action_registry& registry, const char* action, stock::text& why ) {

	if ( !action ) {

		for ( action_definition& one : registry.actions )
			one.shortcut = one.standard;

		return true;

	}

	const action_definition* found = actions_find ( registry, action );

	if ( !found ) {

		why = stock::writer ( ).add ( "there is no action named " ).add ( action ).take ( );

		return false;

	}

	stock::text standard = found->standard;

	return keying_set ( registry, action, standard.get ( ), why );

}

bool workshop::keying_run ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.registry ) {

		out.message = stock::text ( "there are no shortcuts to change here" );

		return false;

	}

	const char* action = given.get ( "action" );
	const char* keys = given.get ( "keys" );

	if ( !keying_set ( *at.registry, action, keys, out.message ) )
		return false;

	if ( !at.shortcuts.empty ( ) && !keying_save ( *at.registry, at.shortcuts, out.message ) )
		return false;

	out.message = stock::text ( keys && keys [ 0 ] ? stock::writer ( ).add ( action ).add ( " runs on " ).add ( keys ).get ( ) : stock::writer ( ).add ( action ).add ( " has no shortcut" ).get ( ) );

	return true;

}

stock::text workshop::keying_alias ( const char* chord ) {

	const char* from [ KEYING_ALIASES ] = { "Shift+=", "Numpad +", "Numpad -", "Numpad 0" };
	const char* to [ KEYING_ALIASES ] = { "=", "=", "-", "0" };
	stock::text made ( chord ? chord : "" );

	for ( int32_t i = 0; i < KEYING_ALIASES; i++ ) {

		int32_t at = made.find ( from [ i ] );

		if ( at < 0 )
			continue;

		int32_t after = at + stock::length ( from [ i ] );

		made = stock::writer ( ).add ( made.part ( 0, at ) ).add ( to [ i ] ).add ( made.part ( after, made.size ( ) - after ) ).take ( );

	}

	return made;

}

bool workshop::keying_chord_fine ( const char* keys ) {

	const char* parts [ 3 ] = { "Ctrl+", "Shift+", "Alt+" };
	int32_t at = 0;

	if ( !keys || !keys [ 0 ] )
		return false;

	for ( const char* part : parts )
		if ( stock::starts ( keys + at, part ) )
			at += stock::length ( part );

	if ( !keys [ at ] )
		return false;

	for ( int32_t i = at; keys [ i ]; i++ )
		if ( keys [ i ] == '+' || keys [ i ] == ' ' || keys [ i ] == '"' )
			return false;

	return true;

}

bool workshop::keying_set ( action_registry& registry, const char* action, const char* keys, stock::text& why ) {

	action_definition* found = nullptr;

	for ( action_definition& one : registry.actions )
		if ( action && one.name == action )
			found = &one;

	if ( !found ) {

		why = stock::writer ( ).add ( "there is no action named " ).add ( action ? action : "" ).take ( );

		return false;

	}

	if ( !keys || !keys [ 0 ] ) {

		found->shortcut = stock::text ( );

		return true;

	}

	if ( !keying_chord_fine ( keys ) ) {

		why = stock::text ( "keys are written as Ctrl+, Shift+ and Alt+ in that order, then one key, such as Ctrl+Shift+U" );

		return false;

	}

	for ( const action_definition& one : registry.actions ) {

		if ( &one != found && one.shortcut == keys ) {

			why = stock::writer ( ).add ( keys ).add ( " already runs " ).add ( one.name ).take ( );

			return false;

		}

	}

	found->shortcut = stock::text ( keys );

	return true;

}

bool workshop::keying_save ( const action_registry& registry, const stock::text& path, stock::text& why ) {

	stock::lines_writer out;
	stock::text folder = stock::path_parent ( path );

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "shortcuts" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( const action_definition& one : registry.actions ) {

		if ( one.shortcut == one.standard )
			continue;

		stock::lines_word ( out, "shortcut" );
		stock::lines_word ( out, one.name.get ( ) );
		stock::lines_text ( out, one.shortcut.get ( ), one.shortcut.size ( ) );
		stock::lines_end ( out );

	}

	if ( !os::file_is_folder ( folder ) && os::folder_create ( folder ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot make " ).add ( folder ).take ( );

		return false;

	}

	if ( os::file_replace ( path, out.out.get ( ), out.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	return true;

}

int32_t workshop::keying_load ( action_registry& registry, const stock::text& path ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;
	stock::list < stock::text > actions;
	stock::list < stock::text > chords;
	stock::text why;
	int32_t applied = 0;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return 0;

	if ( !stock::lines_heads ( document, "shortcuts" ) )
		return 0;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
		const stock::lines_token* keys = stock::lines_token_at ( document, line, 2 );

		if ( !stock::lines_word_is ( document, line, 0, "shortcut" ) || !name || name->kind != stock::lines_kind::WORD || !keys || keys->kind != stock::lines_kind::TEXT )
			continue;

		stock::text action ( stock::lines_letters ( document, name ), name->text_size );
		stock::text chord ( stock::lines_letters ( document, keys ), keys->text_size );

		if ( !actions_find ( registry, action.get ( ) ) || ( !chord.empty ( ) && !keying_chord_fine ( chord.get ( ) ) ) )
			continue;

		keying_set ( registry, action.get ( ), nullptr, why );
		actions.push ( action );
		chords.push ( chord );

	}

	for ( int32_t i = 0; i < actions.count ( ); i++ ) {

		if ( keying_set ( registry, actions [ i ].get ( ), chords [ i ].get ( ), why ) )
			applied++;
		else
			keying_reset ( registry, actions [ i ].get ( ), why );

	}

	return applied;

}

bool workshop::keying_file ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, KEYING_FILE );

	return true;

}