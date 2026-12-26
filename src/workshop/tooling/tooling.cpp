#include "workshop/tooling/tooling.h"
#include "workshop/arranging/arranging.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "ship/manifest/manifest.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::tooling_register ( action_registry& registry ) {

	const argument_row line = { .name = "line", .tip = "The action, with what it is given when it needs that, such as object_make kind=cube", .required = true };
	const action_row rows [ ] = {
		{
			.name = "toolbar_add",
			.title = "Add to tool bar",
			.description = "Puts a button for an action on the tool bar, or changes the side, the place and the look of the one that is there.",
			.keywords = "toolbar button customize choose",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_add,
			.arguments = {
				line,
				{ .name = "side", .kind = argument_kind::CHOICE, .tip = "Before the play buttons or after them", .fallback = "left", .choices = "left right" },
				{ .name = "words", .kind = argument_kind::CHOICE, .tip = "Whether its name shows beside its picture; one without a picture always shows it", .fallback = "off", .choices = "on off" },
				{ .name = "at", .kind = argument_kind::WHOLE, .tip = "Its place among all buttons, from 0; the end when left out", .least = 0.0, .most = TOOLING_MOST }
			}
		},
		{
			.name = "toolbar_remove",
			.title = "Take off tool bar",
			.description = "Takes a button off the tool bar.",
			.keywords = "toolbar button customize hide",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_remove,
			.arguments = { line }
		},
		{
			.name = "toolbar_move",
			.title = "Move tool bar button",
			.description = "Moves a button of the tool bar to the left or right, past the play buttons too.",
			.keywords = "toolbar button order arrange",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_move,
			.arguments = {
				line,
				{ .name = "way", .kind = argument_kind::CHOICE, .tip = "Which way", .fallback = "right", .choices = "left right" }
			}
		},
		{
			.name = "toolbar_use",
			.title = "Use tool bar",
			.description = "Shows the buttons of a saved tool bar.",
			.keywords = "toolbar arrangement switch",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_use,
			.arguments = { { .name = "name", .tip = "The name it was saved under", .required = true } }
		},
		{
			.name = "toolbar_save",
			.title = "Save tool bar",
			.description = "Saves the buttons of the tool bar under a name, for every project on this computer.",
			.keywords = "toolbar arrangement keep",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_keep,
			.arguments = { { .name = "name", .tip = "Its name", .required = true } }
		},
		{
			.name = "toolbar_reset",
			.title = "Reset tool bar",
			.description = "Puts the tool bar's first buttons back.",
			.keywords = "toolbar standard default",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = tooling_reset
		}
	};

	actions_rows ( registry, rows );

}

void workshop::tooling_standard ( tool_bar& out ) {

	out = tool_bar ( );
	out.buttons.push ( { stock::text ( "entity_create" ), false, true } );
	out.buttons.push ( { stock::text ( "edit_undo" ), false, false } );
	out.buttons.push ( { stock::text ( "edit_redo" ), false, false } );
	out.buttons.push ( { stock::text ( "game_build" ), true, true } );
	out.buttons.push ( { stock::text ( "game_ship" ), true, true } );

}

stock::text workshop::tooling_action ( const stock::text& line ) {

	int32_t end = line.find ( " " );

	return end < 0 ? line : line.part ( 0, end );

}

stock::text workshop::tooling_choice ( const stock::text& line ) {

	int32_t from = line.find ( "=" );
	int32_t end = from + 1;

	if ( from < 0 )
		return stock::text ( );

	while ( end < line.size ( ) && line [ end ] != ' ' )
		end++;

	return line.part ( from + 1, end - from - 1 );

}

int32_t workshop::tooling_find ( const tool_bar& in, const char* line ) {

	for ( int32_t i = 0; i < in.buttons.count ( ); i++ )
		if ( in.buttons [ i ].line == line )
			return i;

	return -1;

}

bool workshop::tooling_runs ( const action_definition& one, const stock::text& line, stock::text& why ) {

	for ( const action_argument& argument : one.arguments ) {

		stock::text given = stock::writer ( ).letter ( ' ' ).add ( argument.name ).letter ( '=' ).take ( );

		if ( !argument.required || line.find ( given.get ( ) ) >= 0 || ( argument.kind == argument_kind::ENTITY && argument.name == "id" ) )
			continue;

		why = stock::writer ( ).add ( one.name ).add ( " needs " ).add ( argument.name ).add ( "; write it into line" ).take ( );

		return false;

	}

	return true;

}

bool workshop::tooling_has ( action_context& at, action_result& out ) {

	if ( at.bar )
		return true;

	out.message = stock::text ( "only the editor's window has a tool bar" );

	return false;

}

bool workshop::tooling_file ( const action_context& at, const char* name, stock::text& path, stock::text& why ) {

	if ( !name || !ship::manifest_file_name ( stock::text ( name ) ) ) {

		why = stock::text ( "a tool bar's name must be a plain file name" );

		return false;

	}

	if ( at.bars.empty ( ) ) {

		why = stock::text ( "there is no folder to keep tool bars in" );

		return false;

	}

	path = stock::path_join ( at.bars, stock::writer ( ).add ( name ).add ( TOOLING_EXTENSION ).take ( ) );

	return true;

}

bool workshop::tooling_load ( const stock::text& path, tool_bar& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::lines_document found;
	tool_bar made;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no tool bar " ).add ( stock::path_stem ( path ) ).take ( );

		return false;

	}

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), found ) || !stock::lines_heads ( found, "toolbar" ) || stock::lines_version ( found ) != TOOLING_FILE_VERSION ) {

		why = stock::writer ( ).add ( path ).add ( " is not a tool bar this editor can read" ).take ( );

		return false;

	}

	for ( int32_t i = 1; i < stock::lines_count ( found ) && made.buttons.count ( ) < TOOLING_MOST; i++ ) {

		tool_button one;

		if ( stock::lines_word_is ( found, i, 0, "name" ) ) {

			stock::lines_words ( found, i, 1, made.name );

			continue;

		}

		one.right = stock::lines_word_is ( found, i, 0, "right" );
		one.words = stock::lines_word_is ( found, i, 1, "words" );

		if ( ( one.right || stock::lines_word_is ( found, i, 0, "left" ) ) && stock::lines_words ( found, i, 2, one.line ) && !one.line.empty ( ) && tooling_find ( made, one.line.get ( ) ) < 0 )
			made.buttons.push ( one );

	}

	made.settled = true;
	out = stock::move ( made );

	return true;

}

bool workshop::tooling_save ( const stock::text& path, const tool_bar& bar, stock::text& why ) {

	stock::lines_writer lines;

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "toolbar" );
	stock::lines_integer ( lines, TOOLING_FILE_VERSION );
	stock::lines_end ( lines );
	stock::lines_word ( lines, "name" );
	stock::lines_text ( lines, bar.name.get ( ), bar.name.size ( ) );
	stock::lines_end ( lines );

	for ( const tool_button& one : bar.buttons ) {

		stock::lines_word ( lines, one.right ? "right" : "left" );
		stock::lines_word ( lines, one.words ? "words" : "picture" );
		stock::lines_text ( lines, one.line.get ( ), one.line.size ( ) );
		stock::lines_end ( lines );

	}

	if ( os::folder_ready ( stock::path_parent ( path ) ) && os::file_replace ( path, lines.out.get ( ), lines.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool workshop::tooling_folder ( stock::text& out ) {

	stock::text settings;

	if ( os::folder_settings ( "Lathe", settings ) != os::file_error::NONE )
		return false;

	out = stock::path_join ( settings, TOOLING_FOLDER );

	return true;

}

void workshop::tooling_names ( const stock::text& folder, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( folder.empty ( ) || os::folder_list ( folder, found ) != os::file_error::NONE )
		return;

	os::folder_sort ( found );

	for ( const os::folder_entry& one : found )
		if ( !one.folder && one.name.ends ( TOOLING_EXTENSION ) && !( stock::path_stem ( one.name ) == TOOLING_LAST ) )
			out.push ( stock::path_stem ( one.name ) );

}

bool workshop::tooling_settle ( action_context& at, action_result& out ) {

	stock::text path;

	return at.bars.empty ( ) || ( tooling_file ( at, TOOLING_LAST, path, out.message ) && tooling_save ( path, *at.bar, out.message ) );

}

bool workshop::tooling_add ( action_context& at, const action_values& given, action_result& out ) {

	if ( !tooling_has ( at, out ) )
		return false;

	stock::text line ( given.get ( "line" ) );
	stock::text name = tooling_action ( line );
	const action_definition* one = at.registry ? actions_find ( *at.registry, name.get ( ) ) : nullptr;

	if ( !one ) {

		out.message = stock::writer ( ).add ( "there is no action named " ).add ( name ).take ( );

		return false;

	}

	if ( !tooling_runs ( *one, line, out.message ) )
		return false;

	int32_t before = tooling_find ( *at.bar, line.get ( ) );
	tool_button made;

	if ( before < 0 && at.bar->buttons.count ( ) >= TOOLING_MOST ) {

		out.message = stock::writer ( ).add ( "the tool bar holds " ).number ( TOOLING_MOST ).add ( " buttons at most" ).take ( );

		return false;

	}

	made.line = line;
	made.right = stock::equal ( given.get ( "side" ), "right" );
	made.words = stock::equal ( given.get ( "words" ), "on" );

	int32_t place = before;

	if ( before >= 0 )
		at.bar->buttons.remove ( before );

	if ( given.has ( "at" ) || before < 0 )
		place = given.has ( "at" ) ? static_cast < int32_t > ( arranging_number ( given.get ( "at" ) ) ) : at.bar->buttons.count ( );

	at.bar->buttons.insert ( stock::clamp ( place, 0, at.bar->buttons.count ( ) ), made );
	out.message = stock::writer ( ).add ( one->title ).add ( " is on the tool bar" ).take ( );

	return tooling_settle ( at, out );

}

bool workshop::tooling_remove ( action_context& at, const action_values& given, action_result& out ) {

	if ( !tooling_has ( at, out ) )
		return false;

	int32_t found = tooling_find ( *at.bar, given.get ( "line" ) );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( given.get ( "line" ) ).add ( " is not on the tool bar" ).take ( );

		return false;

	}

	at.bar->buttons.remove ( found );
	out.message = stock::writer ( ).add ( given.get ( "line" ) ).add ( " is off the tool bar" ).take ( );

	return tooling_settle ( at, out );

}

bool workshop::tooling_move ( action_context& at, const action_values& given, action_result& out ) {

	if ( !tooling_has ( at, out ) )
		return false;

	stock::list < tool_button >& buttons = at.bar->buttons;
	int32_t found = tooling_find ( *at.bar, given.get ( "line" ) );
	int32_t way = stock::equal ( given.get ( "way" ), "left" ) ? -1 : 1;

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( given.get ( "line" ) ).add ( " is not on the tool bar" ).take ( );

		return false;

	}

	int32_t other = found + way;

	while ( other >= 0 && other < buttons.count ( ) && buttons [ other ].right != buttons [ found ].right )
		other += way;

	if ( other >= 0 && other < buttons.count ( ) ) {

		stock::swap ( buttons [ found ], buttons [ other ] );

	} else if ( buttons [ found ].right == ( way < 0 ) ) {

		tool_button moved = buttons [ found ];

		moved.right = way > 0;
		buttons.remove ( found );
		buttons.insert ( way > 0 ? 0 : buttons.count ( ), moved );

	} else {

		out.message = stock::text ( "it is already at the end" );

		return false;

	}

	out.message = stock::text ( way < 0 ? "moved to the left" : "moved to the right" );

	return tooling_settle ( at, out );

}

bool workshop::tooling_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	tool_bar made;

	if ( !tooling_has ( at, out ) || !tooling_file ( at, given.get ( "name" ), path, out.message ) || !tooling_load ( path, made, out.message ) )
		return false;

	made.name = stock::text ( given.get ( "name" ) );
	*at.bar = stock::move ( made );
	out.message = stock::writer ( ).add ( "using the tool bar " ).add ( at.bar->name ).take ( );

	return tooling_settle ( at, out );

}

bool workshop::tooling_keep ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;

	if ( !tooling_has ( at, out ) || !tooling_file ( at, given.get ( "name" ), path, out.message ) )
		return false;

	if ( stock::equal_folded ( given.get ( "name" ), TOOLING_LAST ) ) {

		out.message = stock::text ( "the window keeps its own tool bar under that name; save under another" );

		return false;

	}

	tool_bar kept = *at.bar;

	kept.name = stock::text ( given.get ( "name" ) );

	if ( !tooling_save ( path, kept, out.message ) )
		return false;

	at.bar->name = kept.name;
	out.value = path;
	out.message = stock::writer ( ).add ( "saved the tool bar " ).add ( kept.name ).take ( );

	return tooling_settle ( at, out );

}

bool workshop::tooling_reset ( action_context& at, const action_values&, action_result& out ) {

	if ( !tooling_has ( at, out ) )
		return false;

	tooling_standard ( *at.bar );
	out.message = stock::text ( "the tool bar has its first buttons again" );

	return tooling_settle ( at, out );

}