#include "workshop/keying/keying.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::keying_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > set;
	action_definition made;

	set.push ( actions_argument ( "action", argument_kind::TEXT, "The action's name, such as edit_undo", true, nullptr ) );
	set.push ( actions_argument ( "keys", argument_kind::TEXT, "The keys, such as Ctrl+Shift+U; none takes the shortcut away", false, "" ) );
	made.journaled = false;
	made.name = stock::text ( "shortcut_set" );
	made.title = stock::text ( "Set shortcut" );
	made.description = stock::text ( "Gives an action the keys that run it, or takes them away; keys another action has are refused. The editor keeps them for next time." );
	made.menu = stock::text ( "Edit/Set shortcut" );
	made.keywords = stock::text ( "keys keyboard bind chord hotkey" );
	made.arguments = set;
	made.run = keying_run;
	actions_register ( registry, made, why );

	stock::list < action_argument > reset;
	action_definition back;

	reset.push ( actions_argument ( "action", argument_kind::TEXT, "The action's name; every action when left out", false, "" ) );
	back.journaled = false;
	back.name = stock::text ( "shortcut_reset" );
	back.title = stock::text ( "Reset shortcuts" );
	back.description = stock::text ( "Gives an action its own shortcut back, or every action when none is named. The editor keeps them for next time." );
	back.menu = stock::text ( "Edit/Reset shortcuts" );
	back.keywords = stock::text ( "keys keyboard default restore" );
	back.arguments = reset;
	back.run = keying_reset_run;
	actions_register ( registry, back, why );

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

		why = stock::text ( stock::writer ( ).add ( "there is no action named " ).add ( action ).get ( ) );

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

		made = stock::text ( stock::writer ( ).add ( made.part ( 0, at ) ).add ( to [ i ] ).add ( made.part ( after, made.size ( ) - after ) ).get ( ) );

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

		why = stock::text ( stock::writer ( ).add ( "there is no action named " ).add ( action ? action : "" ).get ( ) );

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

			why = stock::text ( stock::writer ( ).add ( keys ).add ( " already runs " ).add ( one.name ).get ( ) );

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

		why = stock::text ( stock::writer ( ).add ( "cannot make " ).add ( folder ).get ( ) );

		return false;

	}

	if ( os::file_replace ( path, out.out.get ( ), out.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

int32_t workshop::keying_load ( action_registry& registry, const stock::text& path ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;
	int32_t applied = 0;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return 0;

	if ( stock::lines_count ( document ) < 1 || !stock::lines_word_is ( document, 0, 0, "lathe" ) || !stock::lines_word_is ( document, 0, 1, "shortcuts" ) )
		return 0;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* name = stock::lines_token_at ( document, line, 1 );
		const stock::lines_token* keys = stock::lines_token_at ( document, line, 2 );

		if ( !stock::lines_word_is ( document, line, 0, "shortcut" ) || !name || name->kind != stock::lines_kind::WORD || !keys || keys->kind != stock::lines_kind::TEXT )
			continue;

		stock::text action ( stock::lines_letters ( document, name ), name->text_size );
		stock::text chord ( stock::lines_letters ( document, keys ), keys->text_size );
		stock::text why;

		if ( keying_set ( registry, action.get ( ), chord.get ( ), why ) )
			applied++;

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