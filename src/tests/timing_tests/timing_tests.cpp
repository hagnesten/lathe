#include "tests/timing_tests/timing_tests.h"
#include "play/session/session.h"
#include "workshop/project/project.h"
#include "workshop/configuring/configuring.h"
#include "ship/manifest/manifest.h"
#include "world/resources/resources.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "play/drawing/drawing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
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
	fast.moments.on = false;
	fast.moments.most = 24;
	fast.keep = 2.5;
	play::timing_write ( fast, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, read, why ), "a changed rate is written as one simulation line and read back" );
	report.expect ( read.rate == 128 && read.catch_up == 8 && read.speed == 0.5 && !read.moments.on && read.moments.most == 24 && read.keep == 2.5, "with every setting as it was" );

	const char* refused [ 12 ] = { "simulation keep -1", "simulation keep 90000", "simulation sub_tick 2", "simulation changes 0", "simulation changes 33", "simulation rate 0", "simulation rate 5000", "simulation rate 60.5", "simulation catch_up 0", "simulation speed 0", "simulation tempo 3", "simulation rate" };
	int32_t accepted = 0;

	for ( const char* line : refused ) {

		stock::lines_document one;
		play::timing kept;

		if ( stock::lines_read ( line, stock::length ( line ), one ) && play::timing_read ( one, 0, kept, why ) )
			accepted++;

	}

	report.same ( accepted, 0, "rates outside 1 to 1000, change limits outside 1 to 32, broken numbers, unknown settings and missing values are refused" );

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

void tests::timing_count_runs ( world::system_context& context ) {

	int32_t* runs = static_cast < int32_t* > ( context.record->given );

	( *runs )++;

}

void tests::timing_systems_run_at_their_own_rate ( check& report ) {

	world::system_record every_third;
	world::system_record late;
	world::system_record drawn;
	world::system_record stopped;

	every_third.every = 3;
	late.every = 3;
	late.offset = 1;
	drawn.every = 3;
	drawn.when = world::phase::DRAW;
	stopped.off = true;
	stopped.when = world::phase::DRAW;

	report.expect ( !world::schedule_runs_now ( every_third, 1, false ) && !world::schedule_runs_now ( every_third, 2, false ) && world::schedule_runs_now ( every_third, 3, false ) && world::schedule_runs_now ( every_third, 6, false ), "once every 3 ticks runs on ticks 3, 6, 9" );
	report.expect ( world::schedule_runs_now ( late, 1, false ) && world::schedule_runs_now ( late, 4, false ) && !world::schedule_runs_now ( late, 3, false ), "an offset of 1 moves it to ticks 1, 4, 7, so slow systems can share the load" );
	report.expect ( world::schedule_runs_now ( drawn, 2, false ), "drawing runs every frame whatever its rate" );
	report.expect ( !world::schedule_runs_now ( stopped, 3, false ), "a system that is off never runs, drawing or not" );

	world::world game;
	world::schedule plan;
	world::system_record counted;
	int32_t runs = 0;
	lathe::tick clock;

	world::world_start ( game );
	counted.name = stock::text ( "count" );
	counted.run = timing_count_runs;
	counted.given = &runs;
	counted.every = 4;
	world::schedule_add ( plan, counted );

	for ( int32_t t = 1; t <= 12; t++ ) {

		clock.number = t;
		stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &clock, sizeof ( lathe::tick ) );
		world::schedule_tick ( plan, game, nullptr );

	}

	report.same ( runs, 3, "a system set to every 4 ticks runs 3 times in 12 ticks" );

	plan.systems [ 0 ].off = true;
	clock.number = 16;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &clock, sizeof ( lathe::tick ) );
	world::schedule_tick ( plan, game, nullptr );
	report.same ( runs, 3, "and not at all once it is off" );

}

void tests::timing_toggle_pause ( world::system_context& context ) {

	timing_pauser* kept = static_cast < timing_pauser* > ( context.record->given );
	int64_t now = world::schedule_tick_number ( *context.in );
	lathe::flow told;

	kept->runs++;

	if ( now != kept->from && now != kept->to )
		return;

	told.paused = now == kept->from;
	stock::bytes_copy ( world::resource_add ( *context.in, context.in->types.flow ), &told, sizeof ( lathe::flow ) );

}

void tests::timing_games_pause_and_slow_themselves ( check& report ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	lathe::position at;
	lathe::rigid_body_3d body;
	lathe::collider_3d shape;
	lathe::flow told;
	timing_pauser menu;
	world::system_record pauser;
	stock::text why;
	world::system_record counted;
	int32_t runs = 0;

	world::world_start ( authored );

	world::entity ball = world::world_create ( authored );

	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.position ), &at, sizeof ( lathe::position ) );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.rigid_body_3d ), &body, sizeof ( lathe::rigid_body_3d ) );
	stock::bytes_copy ( world::world_add ( authored, ball, authored.types.collider_3d ), &shape, sizeof ( lathe::collider_3d ) );

	if ( !report.expect ( play::play_start ( play, authored, none ), "the game starts" ) )
		return;

	menu.from = 10;
	menu.to = 40;
	pauser.name = stock::text ( "menu" );
	pauser.run = timing_toggle_pause;
	pauser.given = &menu;
	pauser.always = true;
	counted.name = stock::text ( "count" );
	counted.run = timing_count_runs;
	counted.given = &runs;
	world::schedule_add ( play.plan, pauser );
	world::schedule_add ( play.plan, counted );

	for ( int32_t i = 0; i < 10; i++ )
		play::play_tick ( play, nullptr );

	world::cells_read ( *play.in, ball, play.in->types.position, at );

	double fallen = at.value.y;

	report.expect ( fallen < 0.0 && runs == 10, "a game that pauses itself still finishes the tick it did so in" );

	for ( int32_t i = 0; i < 30; i++ )
		play::play_tick ( play, nullptr );

	world::cells_read ( *play.in, ball, play.in->types.position, at );
	report.expect ( at.value.y == fallen && runs == 10, "while it is paused physics and other systems stand still" );
	report.expect ( menu.runs == 40 && play.ticks == 40, "but a system marked always goes on, and its ticks are counted, so a replay holds the pause too" );

	for ( int32_t i = 0; i < 5; i++ )
		play::play_tick ( play, nullptr );

	world::cells_read ( *play.in, ball, play.in->types.position, at );
	report.expect ( at.value.y < fallen && runs == 15, "that system can let the game go on" );

	uint64_t before = world::snapshot_hash ( *play.in );

	report.expect ( play::play_rewind ( play, 20, why ) && play::play_rewind ( play, 45, why ) && world::snapshot_hash ( *play.in ) == before, "and going back into the pause and forward again gives the same world" );

	play::timing slower;
	play::timing half;

	slower.speed = 0.25;
	half.speed = 0.5;
	told.speed = 0.25f;
	stock::bytes_copy ( world::resource_add ( *play.in, play.in->types.flow ), &told, sizeof ( lathe::flow ) );
	report.same ( play::timing_interval_now ( play.time, play.in ), play::timing_interval ( slower ), "at a quarter of the speed a tick takes four times as long" );
	play.time.speed = 2.0;
	report.same ( play::timing_interval_now ( play.time, play.in ), play::timing_interval ( half ), "on top of the project's own speed" );
	told.speed = 0.0f;
	stock::bytes_copy ( world::resource_add ( *play.in, play.in->types.flow ), &told, sizeof ( lathe::flow ) );
	report.same ( play::timing_interval_now ( play.time, play.in ), play::timing_interval ( play.time ), "a speed of 0 or less is no speed, so the project's counts" );
	told.speed = 0.25f;
	told.paused = 1;
	stock::bytes_copy ( world::resource_add ( *play.in, play.in->types.flow ), &told, sizeof ( lathe::flow ) );
	report.same ( play::timing_interval_now ( play.time, play.in ), play::timing_interval ( play.time ), "and a menu answers at full speed even when the game was slow" );
	play::play_stop ( play );

}

void tests::timing_system_rules_are_kept_and_applied ( check& report ) {

	play::timing time;
	stock::text why;

	report.expect ( play::timing_rule_set ( time, stock::text ( "lathe_navigation" ), 6, 2, false, why ) && play::timing_rule_set ( time, stock::text ( "game::think" ), 1, 0, true, why ), "rules are set by system name" );
	report.expect ( !play::timing_rule_set ( time, stock::text ( "x" ), 0, 0, false, why ) && !play::timing_rule_set ( time, stock::text ( "x" ), 3, 3, false, why ) && !play::timing_rule_set ( time, stock::text ( ), 2, 0, false, why ), "every below 1, an offset past every and a missing name are refused" );

	stock::lines_writer written;
	stock::lines_document document;
	play::timing read;
	int32_t lines_read = 0;

	play::timing_write ( time, written );

	if ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) )
		for ( int32_t line = 0; line < stock::lines_count ( document ); line++ )
			if ( stock::lines_word_is ( document, line, 0, "system" ) && play::timing_rule_read ( document, line, read, why ) )
				lines_read++;

	const play::system_rule* navigation = play::timing_rule_find ( read, stock::text ( "lathe_navigation" ) );
	const play::system_rule* thinking = play::timing_rule_find ( read, stock::text ( "game::think" ) );

	report.expect ( lines_read == 2 && navigation && navigation->every == 6 && navigation->offset == 2 && thinking && thinking->off, "both rules are written as system lines and read back, names with :: included" );

	report.expect ( play::timing_rule_set ( time, stock::text ( "lathe_navigation" ), 1, 0, false, why ) && !play::timing_rule_find ( time, stock::text ( "lathe_navigation" ) ), "setting a system back to every tick drops its rule" );

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;

	world::world_start ( authored );
	world::world_create ( authored );
	play::timing_rule_set ( play.time, stock::text ( "lathe_navigation" ), 1, 0, true, why );
	play::timing_rule_set ( play.time, stock::text ( "lathe_physics" ), 2, 0, false, why );

	if ( !report.expect ( play::play_start ( play, authored, none ), "play starts with the rules" ) )
		return;

	int32_t walking = world::schedule_find ( play.plan, "lathe_navigation" );
	int32_t drawing = world::schedule_find ( play.plan, DRAWING_SYSTEM );

	report.expect ( walking >= 0 && play.plan.systems [ walking ].off, "play turns the engine's navigation off as the project says" );
	report.expect ( drawing >= 0 && !play.plan.systems [ drawing ].off && play.plan.systems [ drawing ].every == 1, "and leaves systems without a rule as they are" );

	world::schedule known;

	world::schedule game;
	world::system_record quick;

	quick.name = stock::text ( "walk" );
	quick.ahead = true;
	game.systems.push ( quick );
	play::play_systems_known ( authored, &game, known );

	int32_t walk = world::schedule_find ( known, "walk" );

	report.expect ( walk >= 0 && known.systems [ walk ].ahead, "a system of the game that runs ahead is known to" );
	report.expect ( world::schedule_find ( known, "lathe_navigation" ) >= 0 && world::schedule_find ( known, DRAWING_SYSTEM ) >= 0, "the engine's systems are known before play, so the Settings view can list them" );

}

void tests::timing_system_set_writes_the_project ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "timing", root ) == os::file_error::NONE, "a folder for the project is made" ) )
		return;

	stock::text file = stock::path_join ( root, stock::text ( "Kite.project" ) );
	workshop::project game;
	stock::lines_writer written;

	game.file = file;
	game.name = stock::text ( "Kite" );
	game.scene = stock::text ( "Kite.scene" );
	game.module = stock::text ( "module" );
	workshop::project_write ( game, written );
	os::file_save ( file, written.out.get ( ), written.out.size ( ) );

	workshop::action_context at;
	workshop::action_values given;
	workshop::action_result out;

	at.game = &game;
	given.names.push ( stock::text ( "name" ) );
	given.values.push ( stock::text ( "lathe_navigation" ) );
	given.names.push ( stock::text ( "every" ) );
	given.values.push ( stock::text ( "6" ) );
	given.names.push ( stock::text ( "on" ) );
	given.values.push ( stock::text ( "on" ) );

	report.expect ( workshop::configuring_system ( at, given, out ) && play::timing_rule_find ( game.time, stock::text ( "lathe_navigation" ) ) && out.message == "lathe_navigation runs once every 6 ticks", "system_set writes the rule into the project file" );

	workshop::project back;
	stock::text why;
	const play::system_rule* rule = workshop::project_open ( file, back, why ) ? play::timing_rule_find ( back.time, stock::text ( "lathe_navigation" ) ) : nullptr;

	report.expect ( rule && rule->every == 6 && !rule->off, "and the project reads it back" );
	os::folder_remove_tree ( root );

}

uint64_t tests::timing_play_seed ( int64_t seed, uint64_t authored_seed ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	lathe::random_settings settings;

	world::world_start ( authored );
	settings.seed = authored_seed;

	if ( authored_seed != 0 )
		stock::bytes_copy ( world::resource_add ( authored, authored.types.random_settings ), &settings, sizeof ( lathe::random_settings ) );

	play.time.seed = seed;

	if ( !play::play_start ( play, authored, none ) )
		return 0;

	const uint8_t* cell = world::resource_read ( *play.in, play.in->types.random_settings );

	if ( !cell )
		return 0;

	stock::bytes_copy ( &settings, cell, sizeof ( lathe::random_settings ) );

	return settings.seed;

}

void tests::timing_seed_is_kept_and_reaches_the_game ( check& report ) {

	play::timing set;
	play::timing back;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	report.expect ( play::timing_set ( set, stock::text ( "seed" ), stock::text ( "9000000000" ), why ) && set.seed == 9000000000, "the seed is set by name, past 32 bits too" );
	play::timing_write ( set, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, back, why ) && back.seed == 9000000000, "and is kept in the file" );
	report.expect ( !play::timing_set ( set, stock::text ( "seed" ), stock::text ( "0" ), why ) && !play::timing_set ( set, stock::text ( "seed" ), stock::text ( "-4" ), why ) && !play::timing_set ( set, stock::text ( "seed" ), stock::text ( "dice" ), why ) && set.seed == 9000000000, "zero, a negative number and another word are refused, and nothing changes" );
	report.expect ( play::timing_set ( set, stock::text ( "seed" ), stock::text ( "new" ), why ) && set.seed == TIMING_SEED_NEW, "new is taken" );

	report.expect ( timing_play_seed ( TIMING_SEED, 0 ) == 0, "a game with the default seed gets no resource, so its state hashes as before" );
	report.expect ( timing_play_seed ( 77, 0 ) == 77, "play starts with the project's seed" );
	report.expect ( timing_play_seed ( 77, 5 ) == 5, "a world that brings its own seed keeps it" );

	uint64_t first = timing_play_seed ( TIMING_SEED_NEW, 0 );
	uint64_t second = timing_play_seed ( TIMING_SEED_NEW, 0 );

	report.expect ( first != 0 && second != 0 && first != second, "and with new, two starts draw two seeds" );

}

int32_t tests::timing_play_joints ( int32_t joints, int32_t authored_joints ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	lathe::pace_budget budget;

	world::world_start ( authored );
	budget.joints = authored_joints;

	if ( authored_joints != 0 )
		stock::bytes_copy ( world::resource_add ( authored, authored.types.pace_budget ), &budget, sizeof ( lathe::pace_budget ) );

	play.time.posed_joints = joints;

	if ( !play::play_start ( play, authored, none ) || !world::cells_resource ( *play.in, play.in->types.pace_budget, budget ) )
		return -1;

	return budget.joints;

}

void tests::timing_posed_joints_are_kept_and_reach_the_game ( check& report ) {

	play::timing set;
	play::timing back;
	stock::lines_writer written;
	stock::lines_document document;
	stock::text why;

	report.expect ( play::timing_set ( set, stock::text ( "posed_joints" ), stock::text ( "3000" ), why ) && set.posed_joints == 3000, "the most joints posed in a tick is set by name" );
	play::timing_write ( set, written );
	report.expect ( stock::lines_read ( written.out.get ( ), written.out.size ( ), document ) && play::timing_read ( document, 0, back, why ) && back.posed_joints == 3000, "and is kept in the file" );
	report.expect ( !play::timing_set ( set, stock::text ( "posed_joints" ), stock::text ( "-1" ), why ) && !play::timing_set ( set, stock::text ( "posed_joints" ), stock::text ( "4294967297" ), why ) && !play::timing_set ( set, stock::text ( "posed_joints" ), stock::text ( "many" ), why ) && set.posed_joints == 3000, "a negative number, one past the most and a word are refused, and nothing changes" );
	report.expect ( timing_play_joints ( 0, 0 ) == -1, "a game without a limit gets no resource, so its state hashes as before" );
	report.expect ( timing_play_joints ( 3000, 0 ) == 3000, "play starts with the project's limit" );
	report.expect ( timing_play_joints ( 3000, 500 ) == 500, "and a world that brings its own keeps it" );

}

void tests::timing_tests ( suite& into ) {

	into.add ( "timing_settings_read_write_and_refuse", timing_settings_read_write_and_refuse );
	into.add ( "timing_paces_ticks_by_rate_and_speed", timing_paces_ticks_by_rate_and_speed );
	into.add ( "timing_projects_and_games_keep_their_rate", timing_projects_and_games_keep_their_rate );
	into.add ( "timing_play_runs_at_the_project_rate", timing_play_runs_at_the_project_rate );
	into.add ( "timing_systems_run_at_their_own_rate", timing_systems_run_at_their_own_rate );
	into.add ( "timing_games_pause_and_slow_themselves", timing_games_pause_and_slow_themselves );
	into.add ( "timing_system_rules_are_kept_and_applied", timing_system_rules_are_kept_and_applied );
	into.add ( "timing_system_set_writes_the_project", timing_system_set_writes_the_project );
	into.add ( "timing_seed_is_kept_and_reaches_the_game", timing_seed_is_kept_and_reaches_the_game );
	into.add ( "timing_posed_joints_are_kept_and_reach_the_game", timing_posed_joints_are_kept_and_reach_the_game );

}