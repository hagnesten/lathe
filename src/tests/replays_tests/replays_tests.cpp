#include "tests/replays_tests/replays_tests.h"
#include "world/resources/resources.h"
#include "world/commands/commands.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

void tests::replays_drive ( world::system_context& context ) {

	replays_driver* driver = static_cast < replays_driver* > ( context.record->given );
	const uint8_t* input = world::resource_read ( *context.in, driver->input );
	float push = 0.0f;
	int32_t buttons = 0;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( input ) {

		stock::bytes_copy ( &push, input, 4 );
		stock::bytes_copy ( &buttons, input + 4, 4 );

	}

	if ( driver->break_at >= 0 && driver->runs >= driver->break_at )
		push += 0.001f;

	while ( world::query_next ( *context.in, driver->rows, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float amount = 0.0f;

			stock::bytes_copy ( &amount, chunk.arrays [ 0 ] + r * 12 + 4, 4 );
			amount = amount * 0.9f + push;
			stock::bytes_copy ( chunk.arrays [ 0 ] + r * 12 + 4, &amount, 4 );

		}

	}

	world::query_finish ( *context.in, driver->rows );

	if ( buttons & 1 )
		world::commands_create ( *context.commands, &driver->health, 1 );

	if ( buttons & 2 )
		world::commands_create ( *context.commands, &driver->spot, 1 );

	driver->runs++;

}

void tests::replays_prepare ( world::world& game, replays_setup& setup, bool populate ) {

	world::type_record input;
	stock::text why;
	world::system_record drive;

	world::world_start ( game );
	setup.types = world_test_register ( game );
	input.name = stock::text ( "pad_input" );
	input.role = world::type_role::RESOURCE;
	input.size = 8;
	input.align = 4;
	input.fields.push ( world::field_make ( "push", world::field_kind::FLOAT32, 0 ) );
	input.fields.push ( world::field_make ( "buttons", world::field_kind::INT32, 4 ) );
	world::types_add ( game.types, input, setup.input, why );
	setup.driver.input = setup.input;
	setup.driver.health = setup.types.health;
	setup.driver.spot = setup.types.spot;
	world::query_add ( setup.driver.rows, setup.types.health, world::query_access::WRITE );
	drive.name = stock::text ( "drive" );
	drive.when = world::phase::TICK;
	drive.run = replays_drive;
	drive.given = &setup.driver;
	drive.writes.push ( setup.types.health );
	drive.reads.push ( setup.input );
	world::schedule_add ( setup.plan, drive );

	if ( !populate )
		return;

	for ( int32_t i = 0; i < 400; i++ )
		world::world_create_with ( game, &setup.types.health, 1 );

}

void tests::replays_record ( world::world_replay& tape, int32_t ticks ) {

	world::world game;
	replays_setup setup;
	stock::random_state random = stock::random_seeded ( 314 );

	replays_prepare ( game, setup, true );
	world::replay_begin ( tape, game, setup.input );

	for ( int32_t t = 0; t < ticks; t++ ) {

		uint8_t input [ 8 ] = { };
		float push = stock::random_between ( random, -1.0f, 1.0f );
		int32_t buttons = static_cast < int32_t > ( stock::random_below ( random, 4 ) );

		stock::bytes_copy ( input, &push, 4 );
		stock::bytes_copy ( input + 4, &buttons, 4 );
		world::replay_tick ( tape, game, setup.plan, nullptr, input );

	}

}

void tests::replays_play_back_to_the_same_hashes ( check& report ) {

	world::world_replay tape;
	world::world_replay loaded;
	stock::list < uint8_t > bytes;

	replays_record ( tape, 120 );
	report.same ( world::replay_ticks ( tape ), 120, "a hundred and twenty ticks are recorded with their hashes" );
	world::replay_save ( tape, bytes );
	report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ), loaded ) && loaded.hashes.count ( ) == 120 && loaded.input_name == "pad_input", "the replay survives a trip through bytes" );

	world::world alone;
	replays_setup setup;

	replays_prepare ( alone, setup, false );

	world::replay_check result = world::replay_play ( loaded, alone, setup.plan, nullptr );

	report.expect ( result.fine && result.ticks == 120 && result.first_bad == -1, result.problem.empty ( ) ? "playing it back in a fresh world matches every tick's hash" : result.problem.get ( ) );

	world::world shared;
	replays_setup shared_setup;
	jobs::pool workers;

	replays_prepare ( shared, shared_setup, false );
	workers.start ( 4 );
	result = world::replay_play ( loaded, shared, shared_setup.plan, &workers );
	workers.stop ( );
	report.expect ( result.fine && world::snapshot_hash ( shared ) == world::snapshot_hash ( alone ), "and so does playing it on four workers" );

}

void tests::replays_find_the_first_tick_that_differs ( check& report ) {

	world::world_replay tape;
	world::world changed;
	replays_setup setup;

	replays_record ( tape, 80 );
	replays_prepare ( changed, setup, false );
	setup.driver.break_at = 37;

	world::replay_check result = world::replay_play ( tape, changed, setup.plan, nullptr );

	report.expect ( !result.fine && result.first_bad == 37 && result.wanted != result.got, "a system that changes from tick 37 is caught at tick 37" );

}

void tests::replays_refuse_damaged_files ( check& report ) {

	world::world_replay tape;
	world::world_replay loaded;
	stock::list < uint8_t > bytes;
	bool refused = true;

	replays_record ( tape, 10 );
	world::replay_save ( tape, bytes );

	for ( int32_t cut = 0; cut < bytes.count ( ) && refused; cut++ )
		refused = !world::replay_load ( bytes.data ( ), cut, loaded );

	report.expect ( refused, "a replay cut at any length is refused" );

	world::world bare;
	world::schedule nothing;

	world::world_start ( bare );
	world_test_register ( bare );

	world::replay_check result = world::replay_play ( tape, bare, nothing, nullptr );

	report.expect ( !result.fine && !result.problem.empty ( ), "a world without the replay's input type cannot play it" );

}

void tests::replays_read_files_from_before_worlds_were_kept ( check& report ) {

	world::world_replay tape;
	world::world_replay loaded;
	stock::list < uint8_t > bytes;
	const uint32_t first_version = 1;

	replays_record ( tape, 30 );
	world::replay_save ( tape, bytes );
	stock::bytes_copy ( bytes.data ( ) + 4, &first_version, 4 );

	report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ) - 8, loaded ) && loaded.hashes.count ( ) == 30 && loaded.hashes [ 29 ] == tape.hashes [ 29 ] && loaded.reels.empty ( ), "a file of the first version, which ends after its hashes, still reads" );

}

void tests::replays_tests ( suite& into ) {
	into.add ( "replays_play_back_to_the_same_hashes", replays_play_back_to_the_same_hashes );
	into.add ( "replays_find_the_first_tick_that_differs", replays_find_the_first_tick_that_differs );
	into.add ( "replays_refuse_damaged_files", replays_refuse_damaged_files );
	into.add ( "replays_read_files_from_before_worlds_were_kept", replays_read_files_from_before_worlds_were_kept );

}