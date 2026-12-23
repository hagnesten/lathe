#include "tests/modules_tests/modules_tests.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"

constinit tests::module_ids tests::module_known;
constinit tests::module_kin tests::module_relations;

template < >
int32_t lathe::id_of < tests::module_mover > ( ) {

	return tests::module_known.mover;

}

template < >
int32_t lathe::id_of < tests::module_made > ( ) {

	return tests::module_known.made;

}

template < >
int32_t lathe::id_of < tests::module_tally > ( ) {

	return tests::module_known.tally;

}

template < >
int32_t lathe::id_of < lathe::position > ( ) {

	return tests::module_known.position;

}

template < >
int32_t lathe::id_of < lathe::tick > ( ) {

	return tests::module_known.tick;

}

void tests::module_move ( lathe::query < lathe::position&, lathe::entity, const module_mover& > things, const lathe::tick& now, lathe::commands make, lathe::emit < module_made > tell ) {

	for ( auto [ at, who, how ] : things ) {

		at.value.x += how.speed * now.step;
		at.value.y = how.lane;
		at.value.z = who.index * 16.0 + who.generation;

	}

	make.create < module_mover > ( );

	module_made one;

	one.count = 1;
	tell ( one );

}

void tests::module_count ( lathe::events < module_made > heard, module_tally& total ) {

	for ( const module_made& one : heard )
		total.heard += one.count;

}

void tests::module_move_glue ( lathe::context& at ) {

	lathe::query < lathe::position&, lathe::entity, const module_mover& > things;
	lathe::commands make;
	lathe::emit < module_made > tell;

	things.at = &at;
	things.index = 0;
	make.at = &at;
	tell.at = &at;
	module_move ( things, lathe::resource < lathe::tick > ( at, false ), make, tell );

}

void tests::module_count_glue ( lathe::context& at ) {

	lathe::events < module_made > heard;

	heard.at = &at;
	module_count ( heard, lathe::resource < module_tally > ( at, true ) );

}

int32_t tests::module_entry ( lathe::registry* into ) {

	const lathe::engine* calls = into->calls;
	lathe::field_info mover_fields [ 2 ];
	lathe::field_info made_fields [ 1 ];
	lathe::field_info tally_fields [ 1 ];
	module_mover mover_defaults;
	lathe::type_info mover;
	lathe::type_info made;
	lathe::type_info tally;

	mover_fields [ 0 ].name = "speed";
	mover_fields [ 0 ].kind = lathe::field_kind::FLOAT32;
	mover_fields [ 0 ].offset = __builtin_offsetof ( module_mover, speed );
	mover_fields [ 1 ].name = "lane";
	mover_fields [ 1 ].kind = lathe::field_kind::INT32;
	mover_fields [ 1 ].offset = __builtin_offsetof ( module_mover, lane );
	mover.name = "module_mover";
	mover.size = sizeof ( module_mover );
	mover.align = alignof ( module_mover );
	mover.fields = mover_fields;
	mover.field_count = 2;
	mover.defaults = &mover_defaults;
	made_fields [ 0 ].name = "count";
	made_fields [ 0 ].kind = lathe::field_kind::INT32;
	made.name = "module_made";
	made.role = lathe::type_role::EVENT;
	made.size = sizeof ( module_made );
	made.align = alignof ( module_made );
	made.fields = made_fields;
	made.field_count = 1;
	tally_fields [ 0 ].name = "heard";
	tally_fields [ 0 ].kind = lathe::field_kind::INT32;
	tally.name = "module_tally";
	tally.role = lathe::type_role::RESOURCE;
	tally.size = sizeof ( module_tally );
	tally.align = alignof ( module_tally );
	tally.fields = tally_fields;
	tally.field_count = 1;
	module_known.mover = calls->type_add ( into, &mover );
	module_known.made = calls->type_add ( into, &made );
	module_known.tally = calls->type_add ( into, &tally );
	module_known.position = calls->type_find ( into, "position" );
	module_known.tick = calls->type_find ( into, "tick" );

	const int32_t query_types [ 2 ] = { module_known.position, module_known.mover };
	const lathe::access query_accesses [ 2 ] = { lathe::access::WRITE, lathe::access::READ };
	lathe::query_info query;
	const int32_t move_reads [ 2 ] = { module_known.mover, module_known.tick };
	const int32_t move_writes [ 1 ] = { module_known.position };
	const int32_t count_reads [ 1 ] = { module_known.made };
	const int32_t count_writes [ 1 ] = { module_known.tally };
	lathe::system_info move;
	lathe::system_info count;

	query.types = query_types;
	query.accesses = query_accesses;
	query.count = 2;
	move.name = "module_move";
	move.when = lathe::phase::TICK;
	move.run = module_move_glue;
	move.reads = move_reads;
	move.read_count = 2;
	move.writes = move_writes;
	move.write_count = 1;
	move.queries = &query;
	move.query_count = 1;
	count.name = "module_count";
	count.when = lathe::phase::AFTER_TICK;
	count.run = module_count_glue;
	count.reads = count_reads;
	count.read_count = 1;
	count.writes = count_writes;
	count.write_count = 1;

	bool fine = module_known.mover >= 0 && module_known.made >= 0 && module_known.tally >= 0 && module_known.position >= 0 && module_known.tick >= 0;

	fine = fine && calls->system_add ( into, &move ) >= 0 && calls->system_add ( into, &count ) >= 0;

	return fine ? 0 : 1;

}

void tests::modules_register_types_and_systems ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	stock::text why;

	world::world_start ( game );
	code::module_host_start ( host, game, plan );
	report.expect ( code::module_register ( host, module_entry, why ), why.get ( ) );

	const world::type_record* mover = world::types_at ( game.types, world::types_find ( game.types, "module_mover" ) );
	float speed = 0.0f;

	report.expect ( mover && mover->size == 8 && mover->fields.count ( ) == 2 && mover->fields [ 1 ].offset == 4, "a module's component registers with its fields" );

	if ( mover )
		stock::bytes_copy ( &speed, mover->defaults.data ( ), 4 );

	report.expect ( speed == 4.0f, "and its defaults from the struct's own initializers" );
	report.expect ( plan.systems.count ( ) == 2 && world::schedule_build ( plan ) && plan.order [ static_cast < int32_t > ( world::phase::TICK ) ].count ( ) == 1, "its systems join the schedule in their phases" );
	report.expect ( world::types_find ( game.types, "module_tally" ) == module_known.tally && world::types_at ( game.types, module_known.tally )->role == world::type_role::RESOURCE, "resources and events register with their roles" );

	lathe::registry again;
	lathe::type_info changed;
	lathe::field_info one;

	again.calls = &host.calls;
	again.self = &host;
	one.name = "speed";
	one.kind = lathe::field_kind::FLOAT64;
	changed.name = "module_mover";
	changed.size = 8;
	changed.align = 8;
	changed.fields = &one;
	changed.field_count = 1;
	report.expect ( host.calls.type_add ( &again, &changed ) == -1 && !host.problem.empty ( ), "a type registered again with another layout is refused" );

}

void tests::modules_run_systems_through_the_sdk ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	stock::text why;

	world::world_start ( game );
	code::module_host_start ( host, game, plan );

	if ( !report.expect ( code::module_register ( host, module_entry, why ), why.get ( ) ) )
		return;

	const int32_t both [ 2 ] = { module_known.position, module_known.mover };
	world::entity made [ 10 ] = { };

	for ( int32_t i = 0; i < 10; i++ ) {

		made [ i ] = world::world_create_with ( game, both, 2 );
		stock::bytes_copy ( world::world_write ( game, made [ i ], module_known.mover ) + 4, &i, 4 );

	}

	lathe::tick step;

	step.step = 0.5;
	stock::bytes_copy ( world::resource_add ( game, module_known.tick ), &step, sizeof ( lathe::tick ) );

	for ( int32_t t = 0; t < 3; t++ )
		world::schedule_tick ( plan, game, nullptr );

	bool moved = true;
	bool named = true;

	for ( int32_t i = 0; i < 10; i++ ) {

		lathe::position at;

		stock::bytes_copy ( &at, world::world_read ( game, made [ i ], module_known.position ), sizeof ( lathe::position ) );
		moved = moved && at.value.x == 6.0 && at.value.y == static_cast < double > ( i );
		named = named && at.value.z == made [ i ].index * 16.0 + made [ i ].generation;

	}

	module_tally tally;

	stock::bytes_copy ( &tally, world::resource_read ( game, module_known.tally ), sizeof ( module_tally ) );
	report.expect ( moved, "a module's system walks its query with structured bindings and moves every entity" );
	report.expect ( named, "a query that names the entity gives each row its own, whatever its place in the list" );
	report.expect ( world::world_count ( game ) == 13, "its commands make one entity each tick" );
	report.expect ( tally.heard == 3, "and its events reach the next phase's system" );

}

void tests::modules_hold_entities_beside_small_fields ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	lathe::registry into;
	lathe::type_info info;
	lathe::field_info fields [ 2 ];
	module_bump fresh;

	world::world_start ( game );
	code::module_host_start ( host, game, plan );
	into.calls = &host.calls;
	into.self = &host;
	fields [ 0 ].name = "who";
	fields [ 0 ].kind = lathe::field_kind::ENTITY;
	fields [ 0 ].offset = __builtin_offsetof ( module_bump, who );
	fields [ 1 ].name = "by";
	fields [ 1 ].kind = lathe::field_kind::INT32;
	fields [ 1 ].offset = __builtin_offsetof ( module_bump, by );
	info.name = "module_bump";
	info.size = sizeof ( module_bump );
	info.align = alignof ( module_bump );
	info.fields = fields;
	info.field_count = 2;
	info.defaults = &fresh;

	int32_t bump = host.calls.type_add ( &into, &info );

	if ( !report.expect ( bump >= 0, host.problem.empty ( ) ? "a component of an entity and a number registers" : host.problem.get ( ) ) )
		return;

	world::entity made [ 3 ] = { };
	bool kept = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		made [ i ] = world::world_create_with ( game, &bump, 1 );
		module_bump one;

		one.who.index = made [ i ].index;
		one.who.generation = made [ i ].generation;
		one.by = i + 5;
		stock::bytes_copy ( world::world_write ( game, made [ i ], bump ), &one, sizeof ( one ) );

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		module_bump one;

		stock::bytes_copy ( &one, world::world_read ( game, made [ i ], bump ), sizeof ( one ) );
		kept = kept && one.who.index == made [ i ].index && one.who.generation == made [ i ].generation && one.by == i + 5;

	}

	report.expect ( kept, "and every row keeps its own entity and number" );

}

void tests::modules_step_over_sprites_and_particles ( check& report ) {

	world::world game;

	world::world_start ( game );

	const int32_t both [ 2 ] = { game.types.sprite_3d, game.types.particles_3d };
	bool stepped = true;

	for ( int32_t i = 0; i < 3; i++ ) {

		world::entity made = world::world_create_with ( game, both, 2 );
		lathe::sprite_3d card;
		lathe::particles_3d sparks;

		card.cutout = 0.1f * static_cast < float > ( i );
		sparks.most = static_cast < uint32_t > ( i ) + 7;
		stock::bytes_copy ( world::world_write ( game, made, game.types.sprite_3d ), &card, sizeof ( card ) );
		stock::bytes_copy ( world::world_write ( game, made, game.types.particles_3d ), &sparks, sizeof ( sparks ) );

	}

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, game.types.sprite_3d, world::query_access::READ );
	world::query_add ( all, game.types.particles_3d, world::query_access::READ );
	stepped = world::query_next ( game, all, walk, chunk ) && chunk.count == 3;

	const lathe::sprite_3d* cards = reinterpret_cast < const lathe::sprite_3d* > ( stepped ? chunk.arrays [ 0 ] : nullptr );
	const lathe::particles_3d* sparks = reinterpret_cast < const lathe::particles_3d* > ( stepped ? chunk.arrays [ 1 ] : nullptr );

	for ( int32_t i = 0; stepped && i < 3; i++ )
		stepped = cards [ i ].cutout == 0.1f * static_cast < float > ( i ) && sparks [ i ].most == static_cast < uint32_t > ( i ) + 7;

	report.expect ( stepped, "a game's query steps from one sprite_3d and particles_3d to the next as the engine stores them" );

}

void tests::module_relate ( lathe::context& at ) {

	module_kin& now = module_relations;
	lathe::family kin { &at };
	lathe::commands make { &at };

	now.above = kin.parent ( now.crate );
	now.top = kin.top ( now.crate );
	now.stands = kin.where ( now.crate ).position.x;
	now.children = 0;

	for ( const lathe::entity& child : kin.children ( now.cart ) )
		now.children += child == now.crate;

	switch ( now.step++ ) {

		case 0:

			make.attach ( now.crate, now.cart );

			break;

		case 1:

			make.turn_off ( now.cart );

			break;

		case 2:

			make.turn_on ( now.cart );
			make.detach ( now.crate );

			break;

	}

}

void tests::modules_attach_and_turn_off_through_the_sdk ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	lathe::registry into;
	lathe::system_info info;

	world::world_start ( game );
	code::module_host_start ( host, game, plan );
	into.calls = &host.calls;
	into.self = &host;
	info.name = "module_relate";
	info.when = lathe::phase::TICK;
	info.run = module_relate;

	if ( !report.expect ( host.calls.system_add ( &into, &info ) >= 0, "a system that relates entities registers" ) )
		return;

	world::entity cart = world::world_create ( game );
	world::entity crate = world::world_create ( game );
	module_kin& seen = module_relations;

	world::cells_put ( game, cart, game.types.position, lathe::position { { 10.0, 0.0, 0.0 } } );
	world::cells_put ( game, crate, game.types.position, lathe::position { { 13.0, 0.0, 0.0 } } );
	seen = module_kin ( );
	seen.cart = { cart.index, cart.generation };
	seen.crate = { crate.index, crate.generation };
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( !seen.above.valid ( ) && seen.top == seen.crate && seen.children == 0, "at first the crate stands alone" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( seen.above == seen.cart && seen.top == seen.cart && seen.children == 1 && seen.stands == 13.0, "a tick later it hangs on the cart, where it stood" );
	report.expect ( world::world_has ( game, crate, game.types.resting ), "turning the cart off rests the crate too" );
	world::schedule_tick ( plan, game, nullptr );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( !world::world_has ( game, cart, game.types.resting ) && !world::world_has ( game, crate, game.types.resting ), "turning it on wakes both" );
	report.expect ( !seen.above.valid ( ) && seen.children == 0 && seen.stands == 13.0, "and the crate is let go where it stood" );

}

void tests::modules_tests ( suite& into ) {

	into.add ( "modules_register_types_and_systems", modules_register_types_and_systems );
	into.add ( "modules_run_systems_through_the_sdk", modules_run_systems_through_the_sdk );
	into.add ( "modules_hold_entities_beside_small_fields", modules_hold_entities_beside_small_fields );
	into.add ( "modules_step_over_sprites_and_particles", modules_step_over_sprites_and_particles );
	into.add ( "modules_attach_and_turn_off_through_the_sdk", modules_attach_and_turn_off_through_the_sdk );

}