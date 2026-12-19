#include "workshop/interfacing/interfacing.h"
#include "play/session/session.h"
#include "gui/languages/strings/strings.h"
#include "stock/strings/writer/writer.h"

void workshop::interfacing_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument language = actions_argument ( "language", argument_kind::TEXT, "A language the game has a string table for, by its code, such as fr or pt-BR", true, nullptr );

	made.journaled = false;
	made.needs = ACTION_NEEDS_PROJECT;
	made.arguments.push ( language );
	made.name = stock::text ( "game_language" );
	made.title = stock::text ( "Game language" );
	made.description = stock::text ( "Switches the language the game's interface speaks to one of its string tables, while it plays or not; the project's language setting is the one it starts in." );
	made.menu = stock::text ( "Play/Language" );
	made.keywords = stock::text ( "language locale translation strings localization interface" );
	made.run = interfacing_language;
	actions_register ( registry, made, why );

}

bool workshop::interfacing_language ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "language" );

	if ( !at.play ) {

		out.message = stock::text ( "there is no game here" );

		return false;

	}

	gui::language_set& set = at.play->stage.languages;

	if ( !wanted || !gui::strings_pick ( set, wanted ) ) {

		stock::writer said;

		said.add ( "the game has no string table for " ).add ( wanted ? wanted : "that language" );

		if ( set.tables.empty ( ) ) {

			said.add ( "; it has none, and the project's strings setting names the folder that holds them" );

		} else {

			said.add ( "; it has " );

			for ( int32_t i = 0; i < set.tables.count ( ); i++ )
				said.add ( i > 0 ? ", " : "" ).add ( set.tables [ i ].code );

		}

		out.message = stock::text ( said.get ( ) );

		return false;

	}

	const gui::language_table& table = set.tables [ set.current ];

	out.message = stock::text ( stock::writer ( ).add ( "the game speaks " ).add ( table.name ).add ( " (" ).add ( table.code ).add ( ")" ).get ( ) );

	return true;

}