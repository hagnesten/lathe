#include "workshop/logbook/logbook.h"
#include "play/logging/logging.h"
#include "stock/strings/writer/writer.h"
#include "workshop/playing/playing.h"

void workshop::logbook_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "play_log",
			.title = "Read the log",
			.shape = gui::glyph::LIST,
			.description = "Returns the newest lines the game wrote to its log, with the tick, the system and the level of each. The log stays after the game stops, until it is played again.",
			.menu = "Play/Log/Read the log",
			.keywords = "log print message warning error debug console",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = logbook_read,
			.arguments = {
				{ .name = "level", .kind = argument_kind::CHOICE, .tip = "The least level to return", .fallback = "detail", .choices = "detail note warning error" },
				{ .name = "search", .tip = "Only lines whose words or system hold this" },
				{ .name = "side", .tip = "Whose log to read in a networked game: server, player 1, player 2 and so on" },
				{ .name = "last", .kind = argument_kind::WHOLE, .tip = "How many lines to return at most, counted from the newest", .fallback = LOGBOOK_LINES_USUAL, .least = 1.0, .most = LOGBOOK_LINES_MOST }
			}
		},
		{
			.name = "play_log_clear",
			.title = "Clear the log",
			.shape = gui::glyph::REMOVE,
			.description = "Empties the game's log.",
			.menu = "Play/Log/Clear the log",
			.keywords = "log empty console",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = logbook_clear
		},
		{
			.name = "play_log_pause",
			.title = "Pause on errors",
			.shape = gui::glyph::PAUSE,
			.description = "Pauses the game after a tick that wrote an error to the log or failed a check, with the world as that tick left it.",
			.menu = "Play/Log/Pause on errors",
			.keywords = "log error check assert break stop pause",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = logbook_pause,
			.arguments = { { .name = "on", .kind = argument_kind::CHOICE, .tip = "on or off; switches it over when left out", .choices = "on off" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::logbook_read ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > sides;
	stock::list < int32_t > found;
	stock::text side ( given.get ( "side" ) );
	stock::text level ( given.get ( "level" ) );
	stock::text words ( given.get ( "search" ) );
	int32_t from = side.empty ( ) ? 0 : -1;
	int32_t least = 0;
	int64_t most = playing_whole ( given.get ( "last" ) );
	stock::writer said;

	logbook_sides ( at.network, sides );

	for ( int32_t i = 0; i < sides.count ( ); i++ )
		if ( stock::equal_folded ( sides [ i ].get ( ), side.get ( ) ) )
			from = i;

	if ( from < 0 ) {

		out.message = stock::writer ( ).add ( "there is no log of " ).add ( side ).take ( );

		return false;

	}

	while ( least < TELLING_LEVELS - 1 && level != play::telling_level_name ( static_cast < lathe::report_level > ( least ) ) )
		least++;

	const stock::list < play::telling_line >& lines = logbook_lines ( *at.play, at.network, from );

	for ( int32_t i = lines.count ( ) - 1; i >= 0 && found.count ( ) < most; i-- )
		if ( static_cast < int32_t > ( lines [ i ].level ) >= least && logbook_holds ( lines [ i ], words ) )
			found.push ( i );

	for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
		play::logging_line ( lines [ found [ i ] ], said );

	out.message = found.empty ( ) ? stock::text ( lines.empty ( ) ? "the game has written nothing to its log" : "no line of the log matches" ) : stock::text ( said.get ( ), said.size ( ) - 1 );

	return true;

}

bool workshop::logbook_clear ( action_context& at, const action_values& given, action_result& out ) {

	play::telling_clear ( at.play->telling );

	if ( at.network && at.network->running ) {

		play::telling_clear ( at.network->served->play.telling );

		for ( match::joined* guest : at.network->guests )
			play::telling_clear ( guest->play->telling );

	} else if ( at.network ) {

		at.network->told.clear ( );

	}

	out.message = stock::text ( "the log is empty" );

	return true;

}

bool workshop::logbook_pause ( action_context& at, const action_values& given, action_result& out ) {

	stock::text wanted ( given.get ( "on" ) );

	*at.log_pausing = wanted.empty ( ) ? !*at.log_pausing : wanted == "on";
	out.message = stock::text ( *at.log_pausing ? "the game pauses after a tick with an error" : "the game goes on after errors" );

	return true;

}

const play::telling_line* workshop::logbook_wrong_since ( const play::telling_state& told, int64_t serial ) {

	if ( told.wrong <= serial )
		return nullptr;

	for ( const play::telling_line& one : told.lines )
		if ( one.serial > serial && one.level == lathe::report_level::FAULT )
			return &one;

	return nullptr;

}

void workshop::logbook_sides ( const network_play* network, stock::list < stock::text >& out ) {

	if ( network && network->running ) {

		out.push ( stock::text ( "Server" ) );

		for ( int32_t i = 0; i < network->guests.count ( ); i++ )
			out.push ( stock::writer ( ).add ( "Player " ).number ( i + 1 ).take ( ) );

	} else if ( network && !network->told.empty ( ) ) {

		for ( const network_log& one : network->told )
			out.push ( one.name );

	} else {

		out.push ( stock::text ( "Game" ) );

	}

}

const stock::list < play::telling_line >& workshop::logbook_lines ( play::play_state& play, network_play* network, int32_t side ) {

	play::telling_state* from = &play.telling;

	if ( network && !network->running && side >= 0 && side < network->told.count ( ) )
		return network->told [ side ].lines;

	if ( network && network->running )
		from = side > 0 && side <= network->guests.count ( ) ? &network->guests [ side - 1 ]->play->telling : &network->served->play.telling;

	play::telling_settle ( *from );

	return from->lines;

}

bool workshop::logbook_holds ( const play::telling_line& one, const stock::text& words ) {

	return words.empty ( ) || stock::contains_folded ( one.words.get ( ), words.get ( ) ) || stock::contains_folded ( one.system.get ( ), words.get ( ) );

}