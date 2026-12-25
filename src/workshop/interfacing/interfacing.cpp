#include "workshop/interfacing/interfacing.h"
#include "workshop/playing/playing.h"
#include "play/captioning/captioning.h"
#include "play/session/session.h"
#include "gui/game/stage/stage.h"
#include "gui/languages/strings/strings.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::vision_look workshop::interfacing_visions [ INTERFACING_VISIONS ] = {
	{ "Full color vision", "full", graphics::vision_kind::FULL, false },
	{ "Seen with weak red", "red", graphics::vision_kind::RED_WEAK, true },
	{ "Seen with weak green", "green", graphics::vision_kind::GREEN_WEAK, true },
	{ "Seen with weak blue", "blue", graphics::vision_kind::BLUE_WEAK, true },
	{ "Filter for weak red", "red", graphics::vision_kind::RED_WEAK, false },
	{ "Filter for weak green", "green", graphics::vision_kind::GREEN_WEAK, false },
	{ "Filter for weak blue", "blue", graphics::vision_kind::BLUE_WEAK, false }
};

void workshop::interfacing_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "game_language",
		.title = "Game language",
		.description = "Switches the language the game's interface speaks to one of its string tables, while it plays or not; the project's language setting is the one it starts in.",
		.menu = "Play/Preview/Language",
		.keywords = "language locale translation strings localization interface",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = interfacing_language,
		.arguments = { { .name = "language", .tip = "A language the game has a string table for, by its code, such as fr or pt-BR; en-XA shows every text longer and accented, ar-XB right to left", .required = true } }
	} );

	actions_row ( registry, {
		.name = "game_text_size",
		.title = "Game text size",
		.description = "Shows the game's interface with larger or smaller words, as a player who sets the text size gets it, while it plays or not. Nothing is saved with the project.",
		.menu = "Play/Preview/Text size",
		.keywords = "text size scale font large accessibility interface",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = interfacing_text_size,
		.arguments = { { .name = "times", .kind = argument_kind::NUMBER, .tip = "How many times as large as the style sheet has it", .fallback = "1", .least = STAGE_WORDS_LEAST, .most = STAGE_WORDS_MOST } }
	} );

	actions_row ( registry, {
		.name = "game_color_vision",
		.title = "Game color vision",
		.description = "Shows the game as a player with weak color vision sees it, or with the filter that helps such a player tell colors apart. Nothing is saved with the project.",
		.menu = "Play/Preview/Color vision",
		.keywords = "color blind vision filter protanopia deuteranopia tritanopia accessibility",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = interfacing_color_vision,
		.arguments = {
			{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "The color that is weak; full is full color vision", .required = true, .choices = "full red green blue" },
			{ .name = "show", .kind = argument_kind::CHOICE, .tip = "seen is what the player sees without help, filter is the picture with the colors shifted", .fallback = "filter", .choices = "filter seen" },
			{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How strongly, from 0 to 1", .fallback = "1", .least = 0.0, .most = 1.0 }
		}
	} );

	actions_row ( registry, {
		.name = "game_captions",
		.title = "Game captions",
		.description = "Picks which captions the game shows, as a player's setting does, while it plays or not. With a text it also shows that one now, to see how it looks. Nothing is saved with the project.",
		.menu = "Play/Preview/Captions",
		.keywords = "captions subtitles speech sound deaf hearing accessibility",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = interfacing_captions,
		.arguments = {
			{ .name = "shown", .kind = argument_kind::CHOICE, .tip = "speech is only what is spoken, all is other sounds too", .required = true, .choices = "off speech all" },
			{ .name = "text", .tip = "A text of the string tables to show now, by its name" },
			{ .name = "speaker", .tip = "Who says it, by the name of a text; without one it is shown as a sound" }
		}
	} );

}

int32_t workshop::interfacing_vision_of ( const graphics::vision_filter& filter ) {

	for ( int32_t i = 1; i < INTERFACING_VISIONS; i++ )
		if ( graphics::vision_wanted ( filter ) && interfacing_visions [ i ].which == filter.kind && interfacing_visions [ i ].seen == filter.seen )
			return i;

	return 0;

}

bool workshop::interfacing_captions ( action_context& at, const action_values& given, action_result& out ) {

	const char* const names [ 3 ] = { "off", "speech", "all" };
	const char* wanted = given.get ( "shown" );
	const char* words = given.get ( "text" );
	const char* speaker = given.get ( "speaker" );

	if ( !at.play ) {

		out.message = stock::text ( "there is no game here" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ )
		if ( stock::equal ( wanted, names [ i ] ) )
			at.play->stage.captions = static_cast < lathe::ui_captions > ( i );

	if ( words && words [ 0 ] ) {

		sound::caption_line line;

		line.key = stock::text ( words );
		line.speaker = stock::text ( speaker ? speaker : "" );
		line.spoken = speaker && speaker [ 0 ];
		play::captioning_say ( at.play->hearing.captions, line );

	}

	out.message = stock::writer ( ).add ( "the game's captions: " ).add ( wanted ).take ( );

	return true;

}

bool workshop::interfacing_color_vision ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.play ) {

		out.message = stock::text ( "there is no game here" );

		return false;

	}

	graphics::vision_filter& filter = at.play->stage.vision;
	const char* strength = given.get ( "strength" );
	double strong = 1.0;

	if ( strength )
		stock::scan_real ( strength, stock::length ( strength ), strong );

	filter = graphics::vision_filter ( );
	filter.strength = static_cast < float > ( strong );

	for ( const vision_look& one : interfacing_visions )
		if ( stock::equal ( given.get ( "kind" ), one.kind ) )
			filter.kind = one.which;

	filter.seen = filter.kind != graphics::vision_kind::FULL && stock::equal ( given.get ( "show" ), "seen" );
	out.message = stock::writer ( ).add ( "the game is shown: " ).add ( interfacing_visions [ interfacing_vision_of ( filter ) ].title ).take ( );

	return true;

}

bool workshop::interfacing_text_size ( action_context& at, const action_values& given, action_result& out ) {

	double times = 1.0;
	const char* wanted = given.get ( "times" );

	if ( !at.play ) {

		out.message = stock::text ( "there is no game here" );

		return false;

	}

	if ( wanted )
		stock::scan_real ( wanted, stock::length ( wanted ), times );

	float size = static_cast < float > ( times );

	gui::stage_set ( at.play->stage, lathe::ui_property::TEXT_SIZE, &size, 1 );
	out.message = stock::writer ( ).add ( "the game's text is " ).fixed ( times * 100.0, 0 ).add ( " percent of its size" ).take ( );

	return true;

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