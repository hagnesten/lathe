#include "tests/telling_tests/telling_tests.h"
#include "play/logging/logging.h"
#include "play/session/session.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

void tests::telling_say ( play::telling_state& into, const world::system_context& from, const char* system, int32_t block, const char* words, const lathe::report_value* given, int32_t count ) {

	code::module_report one;

	one.words = words;
	one.given = given;
	one.count = count;
	one.system = system;
	one.from = &from;
	one.block = block;
	play::telling_hear ( &into, one );

}

void tests::telling_count_aloud ( world::system_context& context ) {

	play::telling_state& into = *static_cast < play::telling_state* > ( context.record->given );
	const lathe::report_value now [ 1 ] = { lathe::report_value ( world::schedule_tick_number ( *context.in ) ) };

	telling_say ( into, context, "count", 0, "at {}", now, 1 );

}

void tests::telling_fills_in_its_values ( check& report ) {

	world::world game;
	stock::writer out;
	lathe::vector3 place;

	world::world_start ( game );
	place.x = 1.5f;
	place.y = -2.0f;

	const lathe::report_value coins [ 2 ] = { lathe::report_value ( 3 ), lathe::report_value ( "ten" ) };

	play::telling_write ( game, "picked up {} of {}", coins, 2, out );
	report.expect ( stock::text ( out.get ( ) ) == "picked up 3 of ten", "each pair of braces takes the next value" );
	out.clear ( );
	play::telling_write ( game, "health", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "health 3", "a value with no braces follows the words" );
	out.clear ( );
	play::telling_write ( game, "{} and {}", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "3 and {}", "braces with no value stay as they are" );
	out.clear ( );
	play::telling_write ( game, "{{{}}}", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "{3}", "doubled braces are written once" );
	out.clear ( );

	const lathe::report_value several [ 5 ] = { lathe::report_value ( true ), lathe::report_value ( 0.1f ), lathe::report_value ( 18446744073709551615ull ), lathe::report_value ( place ), lathe::report_value ( lathe::entity ( ) ) };

	play::telling_write ( game, "{} {} {} {} {}", several, 5, out );
	report.expect ( stock::text ( out.get ( ) ) == "true 0.1 18446744073709551615 (1.500, -2.000, 0.000) no entity", "every kind of value is written as a reader expects it" );
	out.clear ( );

	world::entity door = world::world_create ( game );
	const lathe::report_value unnamed [ 1 ] = { lathe::report_value ( world::cells_entity ( door ) ) };

	play::telling_write ( game, "{}", unnamed, 1, out );
	report.expect ( stock::text ( out.get ( ) ).starts ( "entity " ), "an entity with no name is written by its number" );

}

void tests::telling_reads_the_same_whatever_ran_first ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context first;
	world::system_context second;
	lathe::tick now;

	world::world_start ( game );
	now.number = 1;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &now, sizeof ( lathe::tick ) );
	record.when = world::phase::TICK;
	first.in = &game;
	first.record = &record;
	first.position = 1;
	second = first;
	second.position = 2;
	telling_say ( kept, second, "second", 0, "e", nullptr, 0 );
	telling_say ( kept, first, "first", 2, "d", nullptr, 0 );
	telling_say ( kept, first, "first", 0, "a", nullptr, 0 );
	telling_say ( kept, first, "first", 1, "c", nullptr, 0 );
	telling_say ( kept, first, "first", 0, "b", nullptr, 0 );
	play::telling_ran ( kept, game );

	stock::writer order;

	for ( const play::telling_line& one : kept.lines )
		order.add ( one.words );

	report.expect ( stock::text ( order.get ( ) ) == "abcde", "lines stand by system and block, not by which core was first" );

}

void tests::telling_tells_each_tick_once ( check& report ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	world::system_record aloud;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_start ( play, authored, none ), "the game starts" ) )
		return;

	aloud.name = stock::text ( "count" );
	aloud.run = telling_count_aloud;
	aloud.given = &play.telling;
	world::schedule_add ( play.plan, aloud );

	for ( int32_t i = 0; i < 40; i++ )
		play::play_tick ( play, nullptr );

	report.expect ( play.telling.lines.count ( ) == 40 && play.telling.lines.back ( ).words == "at 40", "every tick is told as it runs" );
	report.expect ( play::play_rewind ( play, 10, why ) && play::play_rewind ( play, 35, why ) && play.telling.lines.count ( ) == 40, "ticks run again on the way to another one are not told again" );
	play::play_tick ( play, nullptr );
	report.expect ( play.telling.lines.count ( ) == 36 && play.telling.lines.back ( ).words == "at 36", "going on from an earlier tick lets go of what came after it, and tells the new ticks" );
	report.expect ( play.telling.lines.back ( ).serial == 41, "with numbers no earlier line had, so a file gets them too" );

}

void tests::telling_leaves_out_what_runs_ahead ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context from;
	lathe::tick now;

	world::world_start ( game );
	now.number = 5;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &now, sizeof ( lathe::tick ) );
	record.when = world::phase::TICK;
	from.in = &game;
	from.record = &record;
	kept.quiet = true;
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	kept.quiet = false;
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 0, "a tick answered before its time says nothing" );
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	play::telling_ran ( kept, game );
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 1, "the tick itself says it once, also when the server has it run again" );
	record.when = world::phase::FRAME;
	telling_say ( kept, from, "draw", 0, "seen", nullptr, 0 );
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 2, "a frame system is always heard" );

}

void tests::telling_lets_go_of_the_oldest_lines ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context from;

	world::world_start ( game );
	record.when = world::phase::FRAME;
	from.in = &game;
	from.record = &record;

	for ( int32_t i = 0; i < TELLING_LINES_MOST + 10; i++ ) {

		const lathe::report_value at [ 1 ] = { lathe::report_value ( i ) };

		telling_say ( kept, from, "loud", 0, "{}", at, 1 );

		if ( i % 1000 == 0 )
			play::telling_settle ( kept );

	}

	play::telling_settle ( kept );
	report.expect ( kept.lines.count ( ) <= TELLING_LINES_MOST && kept.dropped > 0 && kept.lines.count ( ) + kept.dropped == TELLING_LINES_MOST + 10, "a game that says too much keeps a bounded log and counts what it let go of" );
	report.expect ( kept.lines.back ( ).words == stock::writer ( ).number ( TELLING_LINES_MOST + 9 ).take ( ), "and the newest line is still there" );

}

void tests::telling_writes_lines_and_records ( check& report ) {

	play::telling_state kept;
	play::telling_line one;
	stock::writer out;

	one.serial = 1;
	one.tick = 7;
	one.system = stock::text ( "game::doors" );
	one.words = stock::text ( "opened \"north\"" );
	one.level = lathe::report_level::DETAIL;
	kept.lines.push ( one );
	one.serial = 2;
	one.level = lathe::report_level::WARNING;
	kept.lines.push ( one );
	play::logging_since ( kept, 0, lathe::report_level::NOTE, false, out );
	report.expect ( stock::text ( out.get ( ) ) == "tick 7, game::doors, warning: opened \"north\"\n", "a server prints what matters as plain lines" );
	out.clear ( );
	play::logging_since ( kept, 1, lathe::report_level::DETAIL, true, out );
	report.expect ( stock::text ( out.get ( ) ) == "{\"tick\":7,\"level\":\"warning\",\"system\":\"game::doors\",\"words\":\"opened \\\"north\\\"\"}\n", "a file of records holds one JSON object a line, and only those not written yet" );

}

void tests::telling_tests ( suite& into ) {

	into.add ( "telling_fills_in_its_values", telling_fills_in_its_values );
	into.add ( "telling_reads_the_same_whatever_ran_first", telling_reads_the_same_whatever_ran_first );
	into.add ( "telling_tells_each_tick_once", telling_tells_each_tick_once );
	into.add ( "telling_leaves_out_what_runs_ahead", telling_leaves_out_what_runs_ahead );
	into.add ( "telling_lets_go_of_the_oldest_lines", telling_lets_go_of_the_oldest_lines );
	into.add ( "telling_writes_lines_and_records", telling_writes_lines_and_records );

}