#include "workshop/interfacing/interfacing.h"
#include "workshop/playing/playing.h"
#include "play/session/session.h"
#include "gui/languages/strings/strings.h"
#include "stock/strings/writer/writer.h"

void workshop::interfacing_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "game_language",
		.title = "Game language",
		.description = "Switches the language the game's interface speaks to one of its string tables, while it plays or not; the project's language setting is the one it starts in.",
		.menu = "Play/Language",
		.keywords = "language locale translation strings localization interface",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = interfacing_language,
		.arguments = { { .name = "language", .tip = "A language the game has a string table for, by its code, such as fr or pt-BR; en-XA shows every text longer and accented, ar-XB right to left", .required = true } }
	} );

}

bool workshop::interfacing_language ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "language" );

	if ( !at.play ) {

		out.message = stock::text ( "there is no game here" );

		return false;

	}

	if ( at.game )
		playing_dress ( at.play->stage, at.game );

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

	out.message = stock::writer ( ).add ( "the game speaks " ).add ( table.name ).add ( " (" ).add ( table.code ).add ( ")" ).take ( );

	return true;

}