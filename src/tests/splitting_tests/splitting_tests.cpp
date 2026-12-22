#include "tests/splitting_tests/splitting_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "code/reflect/emit/emit.h"
#include "jobs/crew/crew.h"
#include "play/session/session.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"

constinit tests::splitting_stage tests::splitting_now;

void tests::splitting_move ( lathe::context& at ) {

	lathe::query < lathe::position&, const lathe::scale& > things;
	lathe::random dice;

	things.at = &at;
	dice.at = &at;
	splitting_now.runs.add ( 1 );

	if ( jobs::pool_here ( ) )
		splitting_now.threads.add ( 1 );

	lathe::random_stream own = dice.start ( );

	for ( auto each = things.begin ( ); each != things.end ( ); ++each ) {

		auto [ place, size ] = *each;
		lathe::random_stream drawn = dice.start ( each.id ( ) );

		splitting_now.seen.add ( 1 );
		place.value.x += static_cast < double > ( size.value.x ) + drawn.unit ( );

		if ( splitting_now.alone )
			place.value.y += own.unit ( );

		if ( drawn.below ( 40 ) != 0 )
			continue;

		const int32_t types [ 2 ] = { splitting_now.place, splitting_now.size };
		lathe::entity made = at.calls->create ( &at, types, 2 );
		lathe::position start;

		start.value.x = -place.value.x;
		at.calls->set ( &at, made, splitting_now.place, &start, sizeof ( start ) );

		if ( drawn.below ( 2 ) == 0 )
			at.calls->destroy ( &at, each.id ( ) );

	}

}

int32_t tests::splitting_entry ( lathe::registry* into ) {

	const lathe::access accesses [ 2 ] = { lathe::access::WRITE, lathe::access::READ };
	lathe::system_info info;
	lathe::query_info asked;

	splitting_now.place = into->calls->type_find ( into, "position" );
	splitting_now.size = into->calls->type_find ( into, "scale" );

	const int32_t types [ 2 ] = { splitting_now.place, splitting_now.size };

	asked.types = types;
	asked.accesses = accesses;
	asked.count = 2;
	info.name = "splitting_move";
	info.run = splitting_move;
	info.writes = types;
	info.write_count = 1;
	info.reads = types + 1;
	info.read_count = 1;
	info.queries = &asked;
	info.query_count = 1;
	info.parallel = splitting_now.parallel;

	return into->calls->system_add ( into, &info ) >= 0 ? 0 : 1;

}

tests::splitting_outcome tests::splitting_play ( bool parallel, bool alone, int32_t workers ) {

	splitting_outcome got;
	world::world game;
	world::schedule plan;
	code::module_host host;
	jobs::pool crew;
	stock::text why;

	splitting_now.parallel = parallel;
	splitting_now.alone = alone;
	splitting_now.runs.store ( 0 );
	splitting_now.seen.store ( 0 );
	world::world_start ( game );
	code::module_host_start ( host, game, plan );

	if ( !code::module_register ( host, splitting_entry, why ) )
		return got;

	for ( int32_t i = 0; i < SPLITTING_TESTS_ENTITIES; i++ ) {

		world::entity made = world::world_create ( game );
		lathe::position place;
		lathe::scale size;

		place.value.x = i;
		size.value.x = 0.25f * static_cast < float > ( i % 5 );
		world::cells_put ( game, made, game.types.position, place );
		world::cells_put ( game, made, game.types.scale, size );

	}

	if ( workers > 0 )
		crew.start ( workers );

	for ( int32_t i = 0; i < SPLITTING_TESTS_TICKS; i++ ) {

		uint8_t* cell = world::resource_find ( game, game.types.tick ) ? world::resource_write ( game, game.types.tick ) : world::resource_add ( game, game.types.tick );

		if ( cell )
			reinterpret_cast < lathe::tick* > ( cell )->number = i;

		world::schedule_tick ( plan, game, workers > 0 ? &crew : nullptr );
		got.blocks += host.systems [ 0 ]->split.blocks.count ( );

	}

	if ( workers > 0 )
		crew.stop ( );

	got.hash = world::snapshot_hash ( game );
	got.entities = game.entities.alive;
	got.runs = splitting_now.runs.load ( );
	got.seen = splitting_now.seen.load ( );

	return got;

}

void tests::splitting_gives_the_same_world_on_any_cores ( check& report ) {

	splitting_outcome whole = splitting_play ( false, false, 0 );
	const int32_t sizes [ 4 ] = { 0, 1, 2, 8 };

	report.expect ( whole.hash != 0 && whole.entities > SPLITTING_TESTS_ENTITIES, "the game runs whole, making and destroying entities" );

	for ( int32_t workers : sizes ) {

		splitting_outcome split = splitting_play ( true, false, workers );

		report.expect ( split.hash == whole.hash && split.entities == whole.entities, "split across cores, it ends in the same state" );

	}

	splitting_outcome one = splitting_play ( true, true, 1 );
	splitting_outcome many = splitting_play ( true, true, 8 );

	report.expect ( one.hash == many.hash, "and so it does when each block draws from the system's own stream" );

}

void tests::splitting_shows_each_entity_once ( check& report ) {

	splitting_outcome whole = splitting_play ( false, false, 0 );
	splitting_outcome split = splitting_play ( true, false, 8 );

	report.same ( whole.runs, SPLITTING_TESTS_TICKS, "whole, the system runs once a tick" );
	report.same ( split.runs, split.blocks, "split, it runs once for each block" );
	report.expect ( split.blocks > SPLITTING_TESTS_TICKS * 4, "and there are several blocks a tick" );
	report.same ( split.seen, whole.seen, "every entity is seen as often as before" );

}

void tests::splitting_draws_other_numbers_in_each_block ( check& report ) {

	splitting_outcome whole = splitting_play ( false, true, 0 );
	splitting_outcome split = splitting_play ( true, true, 8 );

	report.expect ( whole.hash != split.hash, "the system's own stream goes on through a whole run and starts anew in each block" );

}

void tests::splitting_joins_commands_in_order ( check& report ) {

	world::world game;
	world::command_list into;
	world::command_list first;
	world::command_list second;
	lathe::position place;

	world::world_start ( game );

	const int32_t types [ 1 ] = { game.types.position };

	world::commands_at ( first, 0, 0, 0 );
	world::commands_at ( second, 0, 1, 0 );

	world::entity a = world::commands_create ( first, types, 1 );
	world::entity b = world::commands_create ( second, types, 1 );

	place.value.x = 1.0;
	world::commands_set ( first, a, types [ 0 ], &place, sizeof ( place ) );
	place.value.x = 2.0;
	world::commands_set ( second, b, types [ 0 ], &place, sizeof ( place ) );
	world::commands_join ( into, first );
	world::commands_join ( into, second );
	report.expect ( first.commands.empty ( ) && second.commands.empty ( ) && into.commands.count ( ) == 4, "joining moves every command over" );

	world::command_list* lists [ 1 ] = { &into };

	world::commands_apply ( game, lists, 1 );

	world::query asked;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( asked, types [ 0 ], world::query_access::READ );

	bool found = world::query_next ( game, asked, walk, chunk );
	const lathe::position* made = reinterpret_cast < const lathe::position* > ( chunk.arrays [ 0 ] );

	report.expect ( found && chunk.count == 2 && made [ 0 ].value.x == 1.0 && made [ 1 ].value.x == 2.0, "entities made in two blocks get their own values, in the order of the blocks" );

}

void tests::splitting_keeps_systems_in_order ( check& report ) {

	world::world game;
	world::system_record one;
	stock::list < uint32_t > reads;
	stock::list < uint32_t > writes;

	world::world_start ( game );
	one.reads.push ( game.types.position );
	one.writes.push ( game.types.scale );
	world::schedule_touches ( game, one, reads, writes );
	report.expect ( reads.has ( SCHEDULE_ALL ) && !writes.has ( SCHEDULE_ALL ) && !writes.has ( SCHEDULE_OUTSIDE ), "a system that says what it uses can share the cores" );
	one.ordered = true;
	world::schedule_touches ( game, one, reads, writes );
	report.expect ( writes.has ( SCHEDULE_OUTSIDE ) && !writes.has ( SCHEDULE_ALL ), "one that plays sounds keeps its place among those that do" );
	one.alone = true;
	world::schedule_touches ( game, one, reads, writes );
	report.expect ( writes.has ( SCHEDULE_ALL ), "one that casts rays runs by itself" );

	world::system_record engine;

	engine.module = -1;
	engine.reads.push ( game.types.position );
	report.expect ( world::schedule_alone ( engine ) && world::schedule_alone ( world::system_record ( ) ), "and so do the engine's own and one that says nothing" );

	world::world empty;
	world::schedule plan;
	int32_t wanted = -1;

	world::world_start ( empty );

	for ( int32_t i = 0; i < empty.types.types.count ( ) && wanted < 0; i++ )
		if ( empty.types.types [ i ].role == world::type_role::RESOURCE && !world::resource_find ( empty, i ) )
			wanted = i;

	if ( !report.expect ( wanted >= 0, "a resource nobody has added yet" ) )
		return;

	engine.name = stock::text ( "engine system" );
	engine.when = world::phase::TICK;
	engine.reads.push ( wanted );
	world::schedule_add ( plan, engine );
	world::schedule_run_phase ( plan, empty, world::phase::TICK, nullptr );
	report.expect ( !world::resource_find ( empty, wanted ), "a system that runs by itself adds no resource it only might read" );

	world::system_record shared = engine;

	shared.name = stock::text ( "game system" );
	shared.module = 0;
	world::schedule_add ( plan, shared );
	world::schedule_run_phase ( plan, empty, world::phase::TICK, nullptr );
	report.expect ( world::resource_find ( empty, wanted ) != nullptr, "one that shares the cores finds it there before it starts" );
}

void tests::splitting_reaches_a_running_game ( check& report ) {

	world::world authored;
	play::play_state state;
	stock::list < code::module_entry > modules;

	splitting_now.parallel = true;
	splitting_now.alone = false;
	splitting_now.threads.store ( 0 );
	world::world_start ( authored );

	for ( int32_t i = 0; i < SPLITTING_TESTS_ENTITIES; i++ ) {

		world::entity made = world::world_create ( authored );

		world::cells_put ( authored, made, authored.types.position, lathe::position ( ) );
		world::cells_put ( authored, made, authored.types.scale, lathe::scale ( ) );

	}

	modules.push ( splitting_entry );

	if ( !report.expect ( play::play_start ( state, authored, modules ), "the game starts" ) )
		return;

	for ( int32_t i = 0; i < 60; i++ )
		play::play_run_tick ( state, nullptr );

	bool several = splitting_now.threads.load ( ) != 0;

	report.expect ( several || jobs::pool_default_size ( ) == 1, "a game that plays runs its split systems on more than one thread" );
	play::play_stop ( state );
	report.expect ( !state.crew && jobs::crew_now.holders == 0, "and lets go of its workers when it stops" );

}

void tests::splitting_refuses_what_depends_on_order ( check& report ) {

	const char* header = "namespace game { struct [[lathe::resource]] score { int x; }; }";

	report.expect ( generator_refuses ( header, "[[lathe::system ( draw, parallel )]] void f ( lathe::query < const lathe::position& > q ) { }", "draws in order" ), "a draw system" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( const lathe::tick& now ) { }", "has no query to split" ), "a system without a query" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, game::score& s ) { }", "cannot write game::score" ), "one that writes a resource" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, lathe::sounds noise ) { }", "cannot use" ), "one that plays sounds" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < const lathe::position& > q, lathe::query < lathe::scale& > r ) { }", "the others only read" ), "one that writes through a second query" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, lathe::query < const lathe::position& > r ) { }", "cannot be read from other entities" ), "one that reads from others what it writes" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, lathe::rays eye ) { }", "cannot use lathe::rays" ), "and one that casts rays, which may move the others back in time" );

	code::model made;
	code::problems problems;
	stock::writer out;

	report.expect ( generator_build ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::scale& > q, lathe::query < const lathe::position& > r, lathe::commands make, const lathe::tick& now ) { }", made, problems ), "a system that writes only its own entities is taken" );
	code::emit_module ( made, out );
	report.expect ( stock::text ( out.get ( ), out.size ( ) ).find ( "info.parallel = true;" ) >= 0, "and is registered as split" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( frame, always )]] void f ( const lathe::view& v ) { }", "paused or not" ), "a frame system needs no always" );

}

void tests::splitting_tests ( suite& into ) {

	into.add ( "splitting_gives_the_same_world_on_any_cores", splitting_gives_the_same_world_on_any_cores );
	into.add ( "splitting_shows_each_entity_once", splitting_shows_each_entity_once );
	into.add ( "splitting_draws_other_numbers_in_each_block", splitting_draws_other_numbers_in_each_block );
	into.add ( "splitting_joins_commands_in_order", splitting_joins_commands_in_order );
	into.add ( "splitting_keeps_systems_in_order", splitting_keeps_systems_in_order );
	into.add ( "splitting_reaches_a_running_game", splitting_reaches_a_running_game );
	into.add ( "splitting_refuses_what_depends_on_order", splitting_refuses_what_depends_on_order );

}