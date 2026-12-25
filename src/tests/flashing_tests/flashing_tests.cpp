#include "tests/flashing_tests/flashing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/session/session.h"
#include "stock/strings/writer/writer.h"
#include "workshop/flashing/flashing.h"
#include "workshop/journal/journal.h"

void tests::flashing_checks_a_playing_game ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::play_state play;
	stock::list < code::module_entry > modules;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.play = &play;
	at.modules = &modules;
	report.expect ( !workshop::actions_command ( registry, at, "play_flashes ticks=2" ).fine, "it needs the game to play" );

	uint64_t box = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, box, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, box, "scale.value", "1 1 1" );
	workshop::journal_set ( bench.doc, box, "shape_2d.color", "1 1 1 1" );
	workshop::actions_command ( registry, at, "play_start paused=true" );

	workshop::action_result said = workshop::actions_command ( registry, at, "play_flashes ticks=4 every=2 draw=processor" );

	report.expect ( said.fine && said.message.starts ( "looked at 3 frames of" ) && said.message.ends ( "no harmful flashes or stripes" ) && said.value.empty ( ), said.message.get ( ) );
	report.expect ( play.ticks == 4, "the game was played on" );
	workshop::actions_command ( registry, at, "play_stop" );

	for ( int32_t i = 0; i < FLASHING_TESTS_BARS; i++ ) {

		uint64_t bar = workshop::journal_create ( bench.doc );
		stock::writer place;

		place.number ( i * 2 - FLASHING_TESTS_BARS + 1 ).add ( " 0 0" );
		workshop::journal_set ( bench.doc, bar, "position.value", place.get ( ) );
		workshop::journal_set ( bench.doc, bar, "scale.value", "1 40 1" );
		workshop::journal_set ( bench.doc, bar, "shape_2d.color", "1 1 1 1" );

	}

	workshop::actions_command ( registry, at, "play_start paused=true" );
	said = workshop::actions_command ( registry, at, "play_flashes ticks=1 draw=processor" );
	report.expect ( said.fine && said.message.ends ( "1 thing that can harm" ) && said.value.find ( "strong even stripes over" ) > 0, stock::writer ( ).add ( said.message ).add ( " " ).add ( said.value ).get ( ) );
	workshop::actions_command ( registry, at, "play_stop" );

}

void tests::flashing_says_when_and_where ( check& report ) {

	workshop::flashing_run run;
	image::flash_found light;
	image::flash_found red;

	light.from = 1.0;
	light.to = 2.5;
	red.kind = image::flash_kind::RED;
	red.from = 4.0;
	red.to = 5.0;
	red.column = FLASHES_ACROSS - FLASHES_FIELD_ACROSS;
	red.row = FLASHES_DOWN - FLASHES_FIELD_DOWN;
	run.watch.found.push ( light );
	run.watch.found.push ( red );
	run.striped.push ( workshop::striped_time { 0.0, 3.0, 0.5f } );
	report.same ( workshop::flashing_lines ( run ), "1.0 to 2.5 s: light flashes more than three times a second at the top left\n4.0 to 5.0 s: red flashes more than three times a second at the bottom right\n0.0 to 3.0 s: strong even stripes over 50 percent of the screen\n", "each finding says when, what and where" );

}

void tests::flashing_tests ( suite& into ) {

	into.add ( "flashing_checks_a_playing_game", flashing_checks_a_playing_game );
	into.add ( "flashing_says_when_and_where", flashing_says_when_and_where );

}