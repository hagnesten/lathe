#include "workshop/commanding/commanding.h"
#include "stock/strings/writer/writer.h"
#include "workshop/networking/networking.h"

void workshop::commanding_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "play_type",
			.title = "Type a command",
			.shape = gui::glyph::CODE,
			.description = "Types a line into the game that plays: a command its code offers, with its values, or a setting to read or change. Going back past it and forward again types it again.",
			.menu = "Play/Log/Type a command",
			.keywords = "console command cheat variable setting debug line",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = commanding_type,
			.arguments = { { .name = "line", .tip = "The line, such as weather.wind 4", .required = true } }
		},
		{
			.name = "play_commands",
			.title = "List the game's commands",
			.shape = gui::glyph::LIST,
			.description = "Returns the commands and settings the game that plays offers, with what each does and the value each setting has.",
			.menu = "Play/Log/List the game's commands",
			.keywords = "console command variable setting help",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = commanding_list,
			.arguments = { { .name = "search", .tip = "Only those whose name holds this" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::commanding_type ( action_context& at, const action_values& given, action_result& out ) {

	play::typing_answer answer;

	if ( at.network && at.network->running ) {

		out.message = stock::text ( "with several players each world follows the server, so nothing can be typed into one" );

		return false;

	}

	play::typing_run ( *at.play, stock::text ( given.get ( "line" ) ), answer );
	out.message = answer.words;

	return answer.fine;

}

bool workshop::commanding_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < play::typing_entry > found;
	stock::writer lines;

	play::typing_offers ( *at.play->in, stock::text ( given.get ( "search" ) ), found );

	for ( const play::typing_entry& one : found ) {

		if ( lines.size ( ) > 0 )
			lines.letter ( '\n' );

		lines.add ( one.name );

		if ( !one.command )
			lines.add ( " is " ).add ( one.value );

		if ( !one.tip.empty ( ) )
			lines.add ( ": " ).add ( one.tip );

	}

	out.message = lines.size ( ) > 0 ? lines.take ( ) : stock::text ( "the game offers no commands or settings with that name" );

	return true;

}