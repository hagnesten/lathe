#include "tests/answering_tests/answering_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "play/answering/answering.h"
#include "play/drawing/drawing.h"
#include "input/stamps/stamps.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"
#include "os/files/folders/folders.h"

bool tests::answering_bench::open ( check& report ) {

	const char* text = "lathe actions 1\naction run button 0\nbind run key \"J\"\n";
	stock::list < code::module_entry > none;
	world::system_record system;
	stock::text why;
	lathe::position start;

	if ( !report.expect ( os::folder_temp_make ( "lathe-answering", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	os::folder_create ( stock::path_join ( root, stock::text ( "sounds" ) ) );
	hearing_tone_file ( stock::path_join ( root, stock::text ( "sounds/step.wav" ) ) );
	world::world_start ( authored );
	runner = world::world_create ( authored );
	stock::bytes_copy ( world::world_add ( authored, runner, authored.types.position ), &start, sizeof ( lathe::position ) );
	played.time.rate = 20;

	if ( !report.expect ( play::play_start ( played, authored, none ) && play::play_controls ( played, text, stock::length ( text ), why ), "a game starts at 20 ticks a second" ) )
		return false;

	play::hearing_stop ( played.hearing );
	played.hearing.root = root;
	play::hearing_start ( played.hearing, false );
	system.name = stock::text ( "run" );
	system.run = answering_runs;
	system.given = this;
	system.ahead = true;
	system.reads.push ( played.in->types.input );
	system.writes.push ( played.in->types.position );
	world::schedule_add ( played.plan, system );

	return report.expect ( world::schedule_build ( played.plan ), "with a system that runs ahead" );

}

void tests::answering_bench::close ( ) {

	play::play_stop ( played );
	os::folder_remove_tree ( root );

}

void tests::answering_bench::press ( int64_t at ) {

	input::device_change one;

	one.kind = input::change_kind::KEY;
	one.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );
	one.down = true;
	one.time = ANSWERING_START + at;
	input::stamps_add ( frame.changes, one );
	input::devices_apply ( frame, one, true );

}

void tests::answering_bench::window ( int64_t from, int64_t length ) {

	input::stamps_window ( frame.changes, ANSWERING_START + from, length );

}

double tests::answering_bench::place ( ) const {

	played.in->smooth = &played.smooth;

	double at = play::drawing_place ( *played.in, runner ).position.x;

	played.in->smooth = nullptr;

	return at;

}

void tests::answering_runs ( world::system_context& at ) {

	answering_bench& bench = *static_cast < answering_bench* > ( at.record->given );
	lathe::input given;
	lathe::tick now;
	lathe::position place;

	stock::bytes_copy ( &given, world::resource_read ( *at.in, at.in->types.input ), sizeof ( lathe::input ) );
	stock::bytes_copy ( &now, world::resource_read ( *at.in, at.in->types.tick ), sizeof ( lathe::tick ) );
	stock::bytes_copy ( &place, world::world_read ( *at.in, bench.runner, at.in->types.position ), sizeof ( lathe::position ) );

	for ( lathe::stretch part : lathe::stretches ( given, now.step ) ) {

		if ( ( part.pressed & 1u ) != 0 )
			play::hearing_output_play ( &bench.played.hearing, "step", 1.0f, 1.0f );

		if ( ( part.buttons & 1u ) != 0 )
			place.value.x += ANSWERING_SPEED * part.seconds;

	}

	stock::bytes_copy ( world::world_write ( *at.in, bench.runner, at.in->types.position ), &place, sizeof ( lathe::position ) );

}

void tests::a_press_shows_on_the_next_picture ( check& report ) {

	answering_bench bench;

	if ( !bench.open ( report ) ) {

		bench.close ( );

		return;

	}

	bench.window ( 0, ANSWERING_TICK );
	play::play_tick ( bench.played, &bench.frame );
	input::stamps_prune ( bench.frame.changes, ANSWERING_START + ANSWERING_TICK );
	bench.press ( ANSWERING_TICK + 2000000ll );
	bench.window ( ANSWERING_TICK, 12000000ll );
	play::play_blend ( bench.played, 12000000ll, ANSWERING_TICK );

	bool ahead = play::answering_begin ( bench.played, bench.frame );
	double first = bench.place ( );

	if ( ahead )
		play::answering_end ( bench.played );

	report.expect ( ahead, "a picture between ticks runs the marked system" );
	report.close ( first, 0.08, 1.0e-6, "10 ms after the press the runner is 8 cm along, though the next tick is 38 ms away" );
	bench.window ( ANSWERING_TICK, 32000000ll );
	play::play_blend ( bench.played, 32000000ll, ANSWERING_TICK );
	ahead = play::answering_begin ( bench.played, bench.frame );

	double second = bench.place ( );

	if ( ahead )
		play::answering_end ( bench.played );

	report.close ( second, 0.24, 1.0e-6, "and 30 ms after it, 24 cm" );
	bench.window ( ANSWERING_TICK, ANSWERING_TICK );
	play::play_tick ( bench.played, &bench.frame );
	play::play_blend ( bench.played, 0, ANSWERING_TICK );
	report.close ( bench.place ( ), 0.384, 1.0e-5, "the tick lands where the pictures were heading, 48 ms from the press" );
	bench.close ( );

}

void tests::running_ahead_leaves_the_game_as_it_was ( check& report ) {

	answering_bench bench;
	answering_bench plain;

	if ( !bench.open ( report ) || !plain.open ( report ) ) {

		bench.close ( );
		plain.close ( );

		return;

	}

	int32_t changed = 0;

	bench.press ( ANSWERING_TICK * 3 / 2 );
	plain.press ( ANSWERING_TICK * 3 / 2 );

	for ( int64_t t = 0; t < 5; t++ ) {

		for ( int64_t part = 1; part < 5; part++ ) {

			uint64_t before = world::snapshot_hash ( *bench.played.in );

			bench.window ( t * ANSWERING_TICK, part * ANSWERING_TICK / 5 );

			if ( play::answering_begin ( bench.played, bench.frame ) )
				play::answering_end ( bench.played );

			changed += world::snapshot_hash ( *bench.played.in ) == before ? 0 : 1;

		}

		bench.window ( t * ANSWERING_TICK, ANSWERING_TICK );
		plain.window ( t * ANSWERING_TICK, ANSWERING_TICK );
		play::play_tick ( bench.played, &bench.frame );
		play::play_tick ( plain.played, &plain.frame );

	}

	report.same ( changed, 0, "the world is put back after every picture" );
	report.expect ( world::snapshot_hash ( *bench.played.in ) == world::snapshot_hash ( *plain.played.in ), "and five ticks end in the same bits with and without pictures between them" );
	bench.close ( );
	plain.close ( );

}

void tests::a_sound_played_ahead_plays_once ( check& report ) {

	answering_bench bench;

	if ( !bench.open ( report ) ) {

		bench.close ( );

		return;

	}

	bench.window ( 0, ANSWERING_TICK );
	play::play_tick ( bench.played, &bench.frame );
	bench.press ( ANSWERING_TICK + 10000000ll );

	for ( int64_t part = 1; part < 5; part++ ) {

		bench.window ( ANSWERING_TICK, part * ANSWERING_TICK / 5 );

		if ( play::answering_begin ( bench.played, bench.frame ) )
			play::answering_end ( bench.played );

		report.same ( bench.played.hearing.played, part == 1 ? 0 : 1, part == 1 ? "nothing sounds before the press" : "the press sounds on its first picture and not again" );

	}

	bench.window ( ANSWERING_TICK, ANSWERING_TICK );
	play::play_tick ( bench.played, &bench.frame );
	report.same ( bench.played.hearing.played, 1, "nor when its tick runs" );
	play::hearing_output_play ( &bench.played.hearing, "step", 1.0f, 1.0f );
	report.same ( bench.played.hearing.played, 2, "a sound asked for by a frame system is its own" );
	bench.close ( );

}

void tests::answering_tests ( suite& into ) {

	into.add ( "a_press_shows_on_the_next_picture", a_press_shows_on_the_next_picture );
	into.add ( "running_ahead_leaves_the_game_as_it_was", running_ahead_leaves_the_game_as_it_was );
	into.add ( "a_sound_played_ahead_plays_once", a_sound_played_ahead_plays_once );

}