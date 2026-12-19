#include "tests/timing_tests/timing_tests.h"
#include "play/session/session.h"
#include "workshop/project/project.h"
#include "workshop/configuring/configuring.h"
#include "ship/manifest/manifest.h"
#include "world/resources/resources.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

double tests::timing_fall ( int32_t rate, int64_t& ticks, int32_t& seen_rate, double& seen_step ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	lathe::position at;
	lathe::rigid_body_3d body;
	lathe::collider_3d shape;
	lathe::tick clock;

	world::world_start ( authored );

	world::entity ball = world::world_create ( authored );

	at.value.y = 10.0;
	shape.shape = lathe::COLLIDER_SPHERE;
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.position ), &at, sizeof ( lathe::position ) );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.rigid_body_3d ), &body, sizeof ( lathe::rigid_body_3d ) );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.collider_3d ), &shape, sizeof ( lathe::collider_3d ) );
	play.time.rate = rate;

	if ( !play::play_start ( play, authored, none ) )
		return 0.0;

	for ( int32_t i = 0; i < rate; i++ )
		play::play_tick ( play, nullptr );

	const uint8_t* place = world::world_read ( *play.in, ball, play.in->types.position );
	const uint8_t* told = world::resource_read ( *play.in, play.in->types.tick );

	if ( !place || !told )
		return 0.0;

	stock::bytes_copy ( &at, place, sizeof ( lathe::position ) );
	stock::bytes_copy ( &clock, told, sizeof ( lathe::tick ) );
	ticks = play.ticks;
	seen_rate = clock.rate;
	seen_step = clock.step;

	return at.value.y;

}

void tests::timing_settings_read_write_and_refuse ( check& report ) {

	play::timing plain;
	play::timing fast;
	play::timing read;
	stock::lines_writer written;
	stock::lines_writer empty;
	stock::lines_document document;
	stock::text why;

	play::timing_write ( plain, empty );
	report.expect ( empty.out.size ( ) == 0, "the default 60 ticks a second writes nothing, so older files stay as they were" );

	fast.rate = 128;
	fast.catch_up = 8;
	fast.speed = 0.5;
	play::timing_write ( fast, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, read, why ), "a changed rate is written as one simulation line and read back" );
	report.expect ( read.rate == 128 && read.catch_up == 8 && read.speed == 0.5, "with every setting as it was" );

	const char* refused [ 7 ] = { "simulation rate 0", "simulation rate 5000", "simulation rate 60.5", "simulation catch_up 0", "simulation speed 0", "simulation tempo 3", "simulation rate" };
	int32_t accepted = 0;

	for ( const char* line : refused ) {

		stock::lines_document one;
		play::timing kept;

		if ( stock::lines_read ( line, stock::length ( line ), one ) && play::timing_read ( one, 0, kept, why ) )
			accepted++;

	}

	report.same ( accepted, 0, "rates outside 1 to 1000, broken numbers, unknown settings and missing values are refused" );

	play::timing set;

	report.expect ( play::timing_set ( set, stock::text ( "tick_rate" ), stock::text ( "64" ), why ) && set.rate == 64, "the tick rate is set by name" );
	report.expect ( !play::timing_set ( set, stock::text ( "tick_rate" ), stock::text ( "0" ), why ) && set.rate == 64 && why.find ( "1 to 1000" ) >= 0, "a rate out of range is refused with the range, and nothing changes" );
	report.expect ( !play::timing_set ( set, stock::text ( "catch_up" ), stock::text ( "many" ), why ) && set.catch_up == TIMING_CATCH_UP, "a word where a number belongs is refused" );
	report.expect ( play::timing_set ( set, stock::text ( "speed" ), stock::text ( "0.25" ), why ) && set.speed == 0.25, "the speed takes a fraction" );
	report.expect ( play::timing_set ( set, stock::text ( "smooth" ), stock::text ( "off" ), why ) && !set.smooth && !play::timing_set ( set, stock::text ( "smooth" ), stock::text ( "maybe" ), why ), "smooth drawing turns on and off, nothing else" );

	stock::lines_writer rough;
	stock::lines_document rough_read;
	play::timing back;

	play::timing_write ( set, rough );
	report.expect ( stock::lines_read ( rough.out.get ( ), rough.out.size ( ), rough_read ) && play::timing_read ( rough_read, 0, back, why ) && !back.smooth, "and off is kept in the file" );

}

void tests::timing_paces_ticks_by_rate_and_speed ( check& report ) {

	play::timing at;

	report.same ( play::timing_interval ( at ), 16666667, "60 ticks a second are 16.67 ms apart" );

	at.rate = 64;
	report.same ( play::timing_interval ( at ), 15625000, "64 ticks a second are 15.625 ms apart" );
	report.expect ( play::timing_step ( at ) == 1.0 / 64.0, "and each tick steps 1/64 of a second" );

	at.rate = 60;
	at.speed = 0.5;
	report.same ( play::timing_interval ( at ), 33333333, "at half speed the ticks come half as often" );
	report.expect ( play::timing_step ( at ) == 1.0 / 60.0, "but each still steps the same, so slow motion plays the same game" );

	at.speed = 2.0;
	report.same ( play::timing_interval ( at ), 8333333, "and at double speed twice as often" );

}

void tests::timing_projects_and_games_keep_their_rate ( check& report ) {

	workshop::project game;
	workshop::project read;
	stock::lines_writer plain;
	stock::lines_writer changed;
	stock::text why;

	game.name = stock::text ( "Kite" );
	game.scene = stock::text ( "Kite.scene" );
	game.module = stock::text ( "../module" );
	workshop::project_write ( game, plain );
	report.expect ( plain.out.get ( ) && stock::text ( plain.out.get ( ), plain.out.size ( ) ).find ( "simulation" ) < 0, "a project at the default rate has no simulation line" );

	report.expect ( workshop::configuring_change ( game, stock::text ( "tick_rate" ), stock::text ( "128" ), why ) && game.time.rate == 128, "project_set tick_rate changes the project's rate" );
	report.expect ( !workshop::configuring_change ( game, stock::text ( "tick_rate" ), stock::text ( "2000" ), why ) && game.time.rate == 128, "and refuses one out of range" );

	workshop::project_write ( game, changed );
	report.expect ( workshop::project_read ( changed.out.get ( ), changed.out.size ( ), read, why ) && read.time.rate == 128, "the .project file keeps the rate" );

	ship::game_manifest shipped;
	ship::game_manifest back;
	stock::lines_writer manifest;

	shipped.name = stock::text ( "Kite" );
	shipped.scene = stock::text ( "Kite.scene" );
	shipped.module = stock::text ( "game" );
	shipped.time = read.time;
	ship::manifest_write ( shipped, manifest );
	report.expect ( ship::manifest_read ( manifest.out.get ( ), manifest.out.size ( ), back, why ) && back.time.rate == 128, "a shipped game's manifest carries it, so the game runs at the rate it was made for" );

}

void tests::timing_play_runs_at_the_project_rate ( check& report ) {

	int64_t slow_ticks = 0;
	int64_t fast_ticks = 0;
	int32_t slow_rate = 0;
	int32_t fast_rate = 0;
	double slow_step = 0.0;
	double fast_step = 0.0;
	double slow = timing_fall ( 30, slow_ticks, slow_rate, slow_step );
	double fast = timing_fall ( 120, fast_ticks, fast_rate, fast_step );
	double wanted = 10.0 - 0.5 * 9.81;

	report.expect ( slow_ticks == 30 && slow_rate == 30 && slow_step == 1.0 / 30.0, "at 30 ticks a second, one second is 30 ticks of 1/30, and the tick resource says so" );
	report.expect ( fast_ticks == 120 && fast_rate == 120 && fast_step == 1.0 / 120.0, "at 120, it is 120 ticks of 1/120" );
	report.close ( slow, wanted, 0.25, "a ball dropped for one second at 30 ticks a second falls about 4.9 meters" );
	report.close ( fast, wanted, 0.25, "and the same at 120" );
	report.close ( slow, fast, 0.2, "so physics keeps real time whatever the rate" );

}

void tests::timing_tests ( suite& into ) {

	into.add ( "timing_settings_read_write_and_refuse", timing_settings_read_write_and_refuse );
	into.add ( "timing_paces_ticks_by_rate_and_speed", timing_paces_ticks_by_rate_and_speed );
	into.add ( "timing_projects_and_games_keep_their_rate", timing_projects_and_games_keep_their_rate );
	into.add ( "timing_play_runs_at_the_project_rate", timing_play_runs_at_the_project_rate );

}