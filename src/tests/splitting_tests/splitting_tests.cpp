#include "tests/splitting_tests/splitting_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "code/reflect/emit/emit.h"
#include "jobs/crew/crew.h"
#include "play/probing/probing.h"
#include "play/session/session.h"
#include "play/sharing/sharing.h"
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

	world::system_record engine;

	engine.module = -1;
	engine.reads.push ( game.types.position );
	report.expect ( world::schedule_alone ( engine ) && world::schedule_alone ( world::system_record ( ) ), "the engine's own systems and one that says nothing run by themselves" );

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
	report.expect ( generator_refuses ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::position& > q, lathe::rays eye ) { }", "cannot be read from other entities" ), "and one that casts rays and moves what they can meet" );

	code::model made;
	code::problems problems;
	stock::writer out;

	report.expect ( generator_build ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::scale& > q, lathe::query < const lathe::position& > r, lathe::commands make, const lathe::tick& now ) { }", made, problems ), "a system that writes only its own entities is taken" );
	code::emit_module ( made, out );
	report.expect ( stock::text ( out.get ( ), out.size ( ) ).find ( "info.parallel = true;" ) >= 0, "and is registered as split" );
	report.expect ( generator_refuses ( header, "[[lathe::system ( frame, always )]] void f ( const lathe::view& v ) { }", "paused or not" ), "a frame system needs no always" );

	code::model seeing;
	stock::list < int32_t > read;
	stock::list < int32_t > needed;
	world::world game;
	stock::writer missing;

	if ( !report.expect ( generator_build ( header, "[[lathe::system ( tick, parallel )]] void f ( lathe::query < lathe::light_3d& > q, lathe::rays eye ) { }", seeing, problems ), "a split system may cast rays when it writes nothing they meet" ) )
		return;

	world::world_start ( game );

	const world::type_registry& types = game.types;
	const int32_t poses [ 11 ] = { types.skeleton_3d, types.animator_3d, types.pace_3d, types.rig_3d, types.stances_3d, types.legs_3d, types.feet_3d, types.ik_3d, types.tie_3d, types.net_entity, types.net_lent };

	play::sharing_reads ( types, needed );

	for ( int32_t type : poses )
		needed.push ( type );

	for ( const code::model_term& term : seeing.systems [ 0 ].parameters [ 1 ].terms )
		read.push ( world::types_find ( types, seeing.types [ term.type ].register_name.get ( ) ) );

	for ( int32_t type : needed )
		if ( !read.has ( type ) && type != types.parent && type != types.children )
			missing.add ( type < 0 ? "none" : types.types [ type ].name.get ( ) ).add ( " " );

	report.same ( missing.get ( ), "", "and the scheduler is told of everything a ray may read that another system can write, in the shared space and in the pose of a character" );

}

void tests::splitting_look ( lathe::context& at ) {

	lathe::query < lathe::light_3d&, const lathe::position& > lamps;
	lathe::rays eye;

	lamps.at = &at;
	eye.at = &at;

	for ( auto each = lamps.begin ( ); each != lamps.end ( ); ++each ) {

		auto [ lamp, place ] = *each;
		lathe::probe down;
		lathe::hit found;
		lathe::hit again;

		down.from = { static_cast < float > ( place.value.x ), static_cast < float > ( place.value.y ), static_cast < float > ( place.value.z ) };
		down.direction = { 0.0f, -1.0f, 0.0f };
		down.distance = 50.0f;
		lamp.range = eye.cast_3d ( down.from, down.direction, down.distance, found ) ? found.distance : -1.0f;
		eye.many ( &down, 1, &again );
		lamp.cone = again.distance;

	}

}

int32_t tests::splitting_look_entry ( lathe::registry* into ) {

	const char* const names [ 2 ] = { "splitting_look", "splitting_look_again" };
	const lathe::access accesses [ 2 ] = { lathe::access::WRITE, lathe::access::READ };
	const int32_t types [ 2 ] = { into->calls->type_find ( into, "light_3d" ), into->calls->type_find ( into, "position" ) };
	const int32_t reads [ 3 ] = { types [ 1 ], into->calls->type_find ( into, "collider_3d" ), into->calls->type_find ( into, "rigid_body_3d" ) };
	bool fine = true;

	for ( const char* name : names ) {

		lathe::system_info info;
		lathe::query_info asked;

		asked.types = types;
		asked.accesses = accesses;
		asked.count = 2;
		info.name = name;
		info.run = splitting_look;
		info.writes = types;
		info.write_count = 1;
		info.reads = reads;
		info.read_count = 3;
		info.queries = &asked;
		info.query_count = 1;
		info.parallel = splitting_now.parallel;
		fine = into->calls->system_add ( into, &info ) >= 0 && fine;

	}

	return fine ? 0 : 1;

}

void tests::splitting_casts_rays_on_any_cores ( check& report ) {

	uint64_t whole = 0;
	const int32_t sizes [ 5 ] = { 0, 0, 1, 4, 8 };

	for ( int32_t turn = 0; turn < 5; turn++ ) {

		world::world game;
		world::schedule plan;
		code::module_host host;
		jobs::pool crew;
		jobs::pool workers;
		stock::text why;
		int32_t wrong = 0;

		splitting_now.parallel = turn > 0;
		world::world_start ( game );
		code::module_host_start ( host, game, plan );
		host.output.probe = play::probing_run;
		host.output.probe_many = play::probing_many;

		if ( !report.expect ( code::module_register ( host, splitting_look_entry, why ), why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < SPLITTING_TESTS_LAMPS; i++ ) {

			world::entity made = world::world_create ( game );
			lathe::position place;

			place.value = { i % 40 * 3.0, 10.0 + i % 7, i / 40 * 3.0 };
			world::cells_put ( game, made, game.types.position, place );
			world::cells_put ( game, made, game.types.light_3d, lathe::light_3d ( ) );
			bodies_solid ( game, place.value.x, i % 5, place.value.z, TYPES_COLLIDER_BOX, false );

		}

		workers.start ( 4 );
		plan.workers = &workers;

		if ( sizes [ turn ] > 0 )
			crew.start ( sizes [ turn ] );

		for ( int32_t tick = 0; tick < 3; tick++ )
			world::schedule_tick ( plan, game, sizes [ turn ] > 0 ? &crew : nullptr );

		if ( sizes [ turn ] > 0 )
			crew.stop ( );

		workers.stop ( );

		world::query lamps;
		world::query_walk walk;
		world::query_chunk chunk;
		int32_t seen = 0;
		stock::writer said;

		world::query_add ( lamps, game.types.light_3d, world::query_access::READ );

		while ( world::query_next ( game, lamps, walk, chunk ) ) {

			for ( int32_t row = 0; row < chunk.count; row++, seen++ ) {

				const lathe::light_3d& lamp = reinterpret_cast < const lathe::light_3d* > ( chunk.arrays [ 0 ] ) [ row ];
				float wanted = static_cast < float > ( 10 + seen % 7 - seen % 5 ) - 0.5f;

				if ( stock::abs ( lamp.range - wanted ) < SPLITTING_TESTS_CLOSE && stock::abs ( lamp.cone - wanted ) < SPLITTING_TESTS_CLOSE )
					continue;

				if ( wrong++ == 0 )
					said.add ( ", but lamp " ).number ( seen ).add ( " got " ).fixed ( lamp.range, 6 ).add ( " and " ).fixed ( lamp.cone, 6 ).add ( " for " ).fixed ( wanted, 6 );

			}

		}

		uint64_t hash = world::snapshot_hash ( game );

		whole = turn == 0 ? hash : whole;
		report.expect ( seen == SPLITTING_TESTS_LAMPS && wrong == 0, stock::writer ( ).add ( "every lamp finds the top of the box below it, alone and in a batch" ).add ( said.get ( ) ).get ( ) );
		report.expect ( hash == whole, "and the world ends the same, split or whole, on any number of cores" );
		lathe::engine_calls = nullptr;
		code::module_host_stop ( host );

	}

}

void tests::splitting_tests ( suite& into ) {

	into.add ( "splitting_gives_the_same_world_on_any_cores", splitting_gives_the_same_world_on_any_cores );
	into.add ( "splitting_shows_each_entity_once", splitting_shows_each_entity_once );
	into.add ( "splitting_draws_other_numbers_in_each_block", splitting_draws_other_numbers_in_each_block );
	into.add ( "splitting_joins_commands_in_order", splitting_joins_commands_in_order );
	into.add ( "splitting_keeps_systems_in_order", splitting_keeps_systems_in_order );
	into.add ( "splitting_reaches_a_running_game", splitting_reaches_a_running_game );
	into.add ( "splitting_refuses_what_depends_on_order", splitting_refuses_what_depends_on_order );
	into.add ( "splitting_casts_rays_on_any_cores", splitting_casts_rays_on_any_cores );

}