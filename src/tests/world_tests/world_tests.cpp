#include "tests/world_tests/world_tests.h"
#include "sdk/lathe/lathe.h"
#include "world/schedule/schedule.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

tests::world_test_types tests::world_test_register ( world::world& into ) {

	world_test_types made;
	stock::text why;
	world::type_record health;
	world::type_record spot;
	world::type_record turn;
	world::type_record player;

	health.name = stock::text ( "health" );
	health.size = 12;
	health.align = 4;
	health.fields.push ( world::field_make ( "alive", world::field_kind::BOOLEAN, 0 ) );
	health.fields.push ( world::field_make ( "amount", world::field_kind::FLOAT32, 4 ) );
	health.fields.push ( world::field_make ( "armor", world::field_kind::UINT16, 8 ) );
	spot.name = stock::text ( "spot" );
	spot.size = 16;
	spot.align = 4;
	spot.fields.push ( world::field_make ( "where", world::field_kind::RECORD, 0, 1, into.types.vector3 ) );
	spot.fields.push ( world::field_make ( "floor", world::field_kind::INT32, 12 ) );
	turn.name = stock::text ( "turn" );
	turn.size = 16;
	turn.align = 4;
	turn.fields.push ( world::field_make ( "rotation", world::field_kind::RECORD, 0, 1, into.types.quaternion ) );
	player.name = stock::text ( "player" );
	player.role = world::type_role::TAG;

	world::type_record clock;
	world::type_record bump;

	clock.name = stock::text ( "clock" );
	clock.role = world::type_role::RESOURCE;
	clock.size = 8;
	clock.align = 8;
	clock.fields.push ( world::field_make ( "ticks", world::field_kind::INT64, 0 ) );
	bump.name = stock::text ( "bump" );
	bump.role = world::type_role::EVENT;
	bump.size = 8;
	bump.align = 4;
	bump.fields.push ( world::field_make ( "amount", world::field_kind::INT32, 0 ) );
	bump.fields.push ( world::field_make ( "order", world::field_kind::INT32, 4 ) );
	world::types_add ( into.types, health, made.health, why );
	world::types_add ( into.types, spot, made.spot, why );
	world::types_add ( into.types, turn, made.turn, why );
	world::types_add ( into.types, player, made.player, why );
	world::types_add ( into.types, clock, made.clock, why );
	world::types_add ( into.types, bump, made.bump, why );

	return made;

}

void tests::world_types_describe_their_layout ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const world::type_record* health = world::types_at ( game.types, types.health );
	const world::type_record* vector = world::types_at ( game.types, game.types.vector3 );
	const world::type_record* turn = world::types_at ( game.types, types.turn );

	if ( !report.expect ( health && vector && turn && types.player != TYPES_NONE, "the test types register" ) )
		return;

	report.expect ( vector->size == 12 && vector->ranges.count ( ) == 1 && vector->ranges [ 0 ].size == 12, "a vector is twelve bytes of data" );
	report.expect ( health->ranges.count ( ) == 2 && health->ranges [ 0 ].from == 0 && health->ranges [ 0 ].size == 1 && health->ranges [ 1 ].from == 4 && health->ranges [ 1 ].size == 6, "padding is left out of the data ranges" );

	float w = 0.0f;

	stock::bytes_copy ( &w, turn->defaults.data ( ) + 12, 4 );
	report.expect ( w == 1.0f, "a component holding a quaternion starts as the identity" );
	report.same ( world::types_find ( game.types, "spot" ), types.spot, "types are found by name" );

	world::type_record copy;
	stock::text why;
	int32_t copy_id = TYPES_NONE;

	copy.name = stock::text ( "health_copy" );
	copy.size = 12;
	copy.align = 4;
	copy.fields = health->fields;
	report.expect ( world::types_add ( game.types, copy, copy_id, why ) && world::types_at ( game.types, copy_id )->layout_hash == world::types_at ( game.types, types.health )->layout_hash, "the same layout gives the same hash" );

	world::type_record moved;
	world::type_record renamed;
	int32_t moved_id = TYPES_NONE;
	int32_t renamed_id = TYPES_NONE;

	moved.name = stock::text ( "health_moved" );
	moved.size = 12;
	moved.align = 4;
	moved.fields = world::types_at ( game.types, types.health )->fields;
	moved.fields [ 2 ].offset = 10;
	renamed.name = stock::text ( "health_renamed" );
	renamed.size = 12;
	renamed.align = 4;
	renamed.fields = world::types_at ( game.types, types.health )->fields;
	renamed.fields [ 1 ].name = stock::text ( "points" );
	report.expect ( world::types_add ( game.types, moved, moved_id, why ) && world::types_add ( game.types, renamed, renamed_id, why ), "changed layouts register" );

	uint64_t base = world::types_at ( game.types, types.health )->layout_hash;

	report.expect ( world::types_at ( game.types, moved_id )->layout_hash != base && world::types_at ( game.types, renamed_id )->layout_hash != base, "a moved or renamed field changes the hash" );

}

void tests::world_types_refuse_bad_records ( check& report ) {

	world::world game;

	world::world_start ( game );
	world_test_register ( game );

	auto refused = [ & ] ( world::type_record record ) {

		stock::text why;
		int32_t id = TYPES_NONE;

		return !world::types_add ( game.types, record, id, why ) && !why.empty ( ) && id == TYPES_NONE;

	};

	auto plain = [ ] ( const char* name ) {

		world::type_record made;

		made.name = stock::text ( name );
		made.size = 8;
		made.align = 4;

		return made;

	};

	world::type_record twice = plain ( "health" );
	world::type_record overlap = plain ( "overlap" );
	world::type_record crooked = plain ( "crooked" );
	world::type_record outside = plain ( "outside" );
	world::type_record uneven = plain ( "uneven" );
	world::type_record heavy_tag = plain ( "heavy_tag" );
	world::type_record unknown = plain ( "unknown" );
	world::type_record strict = plain ( "strict" );
	world::type_record same_name = plain ( "same_name" );
	world::type_record empty = plain ( "empty" );

	overlap.fields.push ( world::field_make ( "a", world::field_kind::INT32, 0 ) );
	overlap.fields.push ( world::field_make ( "b", world::field_kind::INT16, 2 ) );
	crooked.fields.push ( world::field_make ( "a", world::field_kind::INT32, 2 ) );
	outside.fields.push ( world::field_make ( "a", world::field_kind::INT32, 4, 2 ) );
	uneven.size = 6;
	heavy_tag.role = world::type_role::TAG;
	unknown.fields.push ( world::field_make ( "a", world::field_kind::RECORD, 0, 1, 999 ) );
	strict.fields.push ( world::field_make ( "a", world::field_kind::FLOAT64, 0 ) );
	same_name.fields.push ( world::field_make ( "a", world::field_kind::INT16, 0 ) );
	same_name.fields.push ( world::field_make ( "a", world::field_kind::INT16, 2 ) );
	empty.fields.push ( world::field_make ( "a", world::field_kind::INT32, 0, 0 ) );

	report.expect ( refused ( twice ), "a name given twice" );
	report.expect ( refused ( overlap ) && refused ( crooked ) && refused ( outside ), "fields that overlap, sit out of alignment or reach past the end" );
	report.expect ( refused ( uneven ) && refused ( heavy_tag ), "a size that is not a multiple of the alignment, a tag with data" );
	report.expect ( refused ( unknown ) && refused ( strict ), "a field of an unknown type, a field aligned more strictly than its type" );
	report.expect ( refused ( same_name ) && refused ( empty ), "two fields with one name, a field with no elements" );

}

void tests::world_entities_reuse_ids_last_freed_first ( check& report ) {

	world::entity_table table;
	world::entity a = world::entities_create ( table );
	world::entity b = world::entities_create ( table );
	world::entity c = world::entities_create ( table );

	report.expect ( a.index == 0 && b.index == 1 && c.index == 2 && a.generation == 1, "ids count up from 0 in generation 1" );
	report.expect ( world::entities_destroy ( table, b ) && world::entities_destroy ( table, c ) && !world::entities_destroy ( table, c ), "an entity dies once" );

	world::entity d = world::entities_create ( table );
	world::entity e = world::entities_create ( table );
	world::entity f = world::entities_create ( table );

	report.expect ( d.index == 2 && d.generation == 2 && e.index == 1 && e.generation == 2 && f.index == 3, "the last freed index is reused first, with a new generation" );
	report.expect ( !world::entities_alive ( table, b ) && !world::entities_alive ( table, c ) && world::entities_alive ( table, d ) && table.alive == 4, "old handles to reused indexes are dead" );
	report.expect ( world::entity_from_bits ( world::entity_bits ( d ) ) == d && !world::entity ( ).valid ( ), "ids pack into 64 bits and the empty id is invalid" );

}

void tests::world_rows_stay_packed_in_chunks ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	stock::list < world::entity > made;

	for ( int32_t i = 0; i < 5000; i++ ) {

		world::entity one = world::world_create_with ( game, &types.health, 1 );
		float amount = static_cast < float > ( i );

		stock::bytes_copy ( world::world_write ( game, one, types.health ) + 4, &amount, 4 );
		made.push ( one );

	}

	world::entity_slot* first = world::entities_slot ( game.entities, made [ 0 ] );
	world::table& rows = game.tables [ first->table ];

	report.expect ( rows.capacity == 819 && rows.chunks.count ( ) == 7 && rows.rows == 5000, "819 rows of twelve bytes and an id fill each 16 KB chunk" );

	for ( int32_t i = 0; i < 5000; i += 7 )
		world::world_destroy ( game, made [ i ] );

	bool kept = true;
	int32_t alive = 0;

	for ( int32_t i = 0; i < 5000 && kept; i++ ) {

		if ( i % 7 == 0 ) {

			kept = !world::entities_alive ( game.entities, made [ i ] );

			continue;

		}

		float amount = 0.0f;

		stock::bytes_copy ( &amount, world::world_read ( game, made [ i ], types.health ) + 4, 4 );
		kept = amount == static_cast < float > ( i );
		alive++;

	}

	report.expect ( kept, "every entity keeps its data after rows around it are removed" );

	bool packed = true;
	int32_t counted = 0;

	for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

		const world::entity* ids = world::table_entities ( rows, c );

		for ( int32_t r = 0; r < rows.chunks [ c ].rows && packed; r++ ) {

			const world::entity_slot* slot = world::entities_slot ( game.entities, ids [ r ] );

			packed = slot && slot->chunk == c && slot->row == r;
			counted++;

		}

	}

	report.expect ( packed && counted == alive && rows.rows == alive && world::world_count ( game ) == alive, "rows stay packed and every entity knows its row" );

}

void tests::world_components_move_between_tables ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	world::entity one = world::world_create_with ( game, &types.health, 1 );
	float five = 5.0f;

	stock::bytes_copy ( world::world_write ( game, one, types.health ) + 4, &five, 4 );

	uint8_t* spot = world::world_add ( game, one, types.spot );
	uint8_t* turn = world::world_add ( game, one, types.turn );
	float amount = 0.0f;
	float w = 0.0f;

	stock::bytes_copy ( &amount, world::world_read ( game, one, types.health ) + 4, 4 );
	stock::bytes_copy ( &w, world::world_read ( game, one, types.turn ) + 12, 4 );
	report.expect ( spot != nullptr && turn != nullptr && amount == 5.0f, "adding components keeps the ones already there" );
	report.expect ( w == 1.0f && world::world_read ( game, one, types.spot ) [ 0 ] == 0, "and new ones start from their defaults" );
	report.expect ( world::world_remove ( game, one, types.health ) && !world::world_has ( game, one, types.health ) && world::world_has ( game, one, types.spot ), "removing one keeps the others" );
	report.expect ( !world::world_remove ( game, one, types.health ) && world::world_read ( game, one, types.health ) == nullptr, "a missing component cannot be removed or read" );

	int32_t tables = game.tables.count ( );
	world::entity two = world::world_create_with ( game, &types.health, 1 );

	world::world_add ( game, two, types.spot );
	world::world_add ( game, two, types.turn );
	world::world_remove ( game, two, types.health );
	report.same ( game.tables.count ( ), tables, "the same sets of components reuse their tables" );
	report.same ( tables, 5, "one table per set: none, health, health and spot, all three, spot and turn" );
	report.expect ( world::world_add ( game, one, types.player ) == nullptr && world::world_has ( game, one, types.player ), "a tag is held but has no data" );

	const int32_t both [ 2 ] = { types.turn, types.spot };
	world::entity three = world::world_create_with ( game, both, 2 );

	report.expect ( world::entities_slot ( game.entities, three )->table == world::entities_slot ( game.entities, two )->table, "the order components are named in does not matter" );
	report.expect ( world::world_destroy ( game, one ) && !world::world_has ( game, one, types.spot ) && world::world_count ( game ) == 2, "destroying an entity takes its components" );

}

void tests::world_writes_mark_their_chunks ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const int32_t both [ 2 ] = { types.health, types.spot };

	game.tick = 5;

	world::entity one = world::world_create_with ( game, both, 2 );
	world::entity_slot* slot = world::entities_slot ( game.entities, one );
	world::table& rows = game.tables [ slot->table ];
	int32_t health = world::table_column_of ( rows, types.health );
	int32_t spot = world::table_column_of ( rows, types.spot );

	report.expect ( rows.chunks [ 0 ].written [ health ] == 5 && rows.chunks [ 0 ].written [ spot ] == 5, "new rows mark their chunk written" );
	game.tick = 9;
	world::world_read ( game, one, types.health );
	report.same ( static_cast < int64_t > ( rows.chunks [ 0 ].written [ health ] ), 5, "reading marks nothing" );
	world::world_write ( game, one, types.health );
	report.expect ( rows.chunks [ 0 ].written [ health ] == 9 && rows.chunks [ 0 ].written [ spot ] == 5, "writing marks only that component's array" );

}

void tests::world_queries_match_and_walk_chunks ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const int32_t health_spot [ 2 ] = { types.health, types.spot };
	const int32_t health_player [ 2 ] = { types.health, types.player };

	for ( int32_t i = 0; i < 1000; i++ )
		world::world_create_with ( game, &types.health, 1 );

	for ( int32_t i = 0; i < 500; i++ )
		world::world_create_with ( game, health_spot, 2 );

	for ( int32_t i = 0; i < 300; i++ )
		world::world_create_with ( game, &types.spot, 1 );

	for ( int32_t i = 0; i < 200; i++ )
		world::world_create_with ( game, health_player, 2 );

	world::query all;
	world::query plain;
	world::query tagged;

	world::query_add ( all, types.health, world::query_access::READ );
	world::query_add ( plain, types.health, world::query_access::WRITE );
	world::query_add ( plain, types.player, world::query_access::WITHOUT );
	world::query_add ( tagged, types.health, world::query_access::READ );
	world::query_add ( tagged, types.player, world::query_access::WITH );
	report.expect ( world::query_count ( game, all ) == 1700 && world::query_count ( game, plain ) == 1500 && world::query_count ( game, tagged ) == 200, "queries match the tables that hold what they name and not what they exclude" );
	report.expect ( !world::query_add ( all, types.health, world::query_access::WRITE ), "a type is named once per query" );

	world::query_walk walk;
	world::query_chunk chunk;
	int32_t seen = 0;
	int32_t chunks = 0;
	bool arrays = true;
	int32_t last_table = -1;
	bool ordered = true;

	while ( world::query_next ( game, all, walk, chunk ) ) {

		arrays = arrays && chunk.arrays [ 0 ] != nullptr && chunk.ids != nullptr;

		for ( int32_t r = 0; r < chunk.count && arrays; r++ )
			arrays = world::world_read ( game, chunk.ids [ r ], types.health ) == chunk.arrays [ 0 ] + r * 12;

		ordered = ordered && chunk.table_index >= last_table;
		last_table = chunk.table_index;
		seen += chunk.count;
		chunks++;

	}

	report.expect ( seen == 1700 && chunks == 5, "walking hands out each chunk once: two of health, two of health and spot, one of health and player" );
	report.expect ( arrays && ordered, "as plain arrays in table and chunk order" );

	const int32_t later [ 2 ] = { types.health, types.turn };

	world::world_create_with ( game, later, 2 );
	report.same ( world::query_count ( game, all ), 1701, "tables made after the query are picked up" );

	world::query tags;

	world::query_add ( tags, types.player, world::query_access::WITH );
	walk = world::query_walk ( );
	report.expect ( world::query_next ( game, tags, walk, chunk ) && chunk.arrays [ 0 ] == nullptr && chunk.count == 200, "a tag term gives rows but no array" );

}

void tests::world_queries_find_one_entity ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const int32_t health_spot [ 2 ] = { types.health, types.spot };
	world::entity middle;

	for ( int32_t i = 0; i < 1000; i++ ) {

		world::entity made = world::world_create_with ( game, health_spot, 2 );

		if ( i == 700 )
			middle = made;

	}

	world::entity other = world::world_create_with ( game, &types.spot, 1 );
	world::query reads;
	world::query writes;
	world::query changed;
	world::query_chunk chunk;

	world::query_add ( reads, types.health, world::query_access::READ );
	world::query_add ( writes, types.health, world::query_access::WRITE );
	world::query_add ( changed, types.health, world::query_access::CHANGED );

	int32_t row = world::query_find ( game, reads, middle, chunk );

	report.expect ( row >= 0 && chunk.ids [ row ] == middle && chunk.arrays [ 0 ] + row * 12 == world::world_read ( game, middle, types.health ), "finding an entity gives its own row" );
	report.expect ( world::query_find ( game, reads, other, chunk ) < 0, "one without a part of the query is not found" );
	report.expect ( world::query_find ( game, reads, world::entity ( ), chunk ) < 0, "nor is an empty link" );
	world::query_finish ( game, changed );
	game.tick++;
	world::query_find ( game, reads, middle, chunk );
	report.expect ( world::query_find ( game, changed, middle, chunk ) < 0, "finding to read changes nothing" );
	world::query_find ( game, writes, middle, chunk );
	report.expect ( world::query_find ( game, changed, middle, chunk ) >= 0, "finding to write marks the change" );
	world::world_destroy ( game, middle );
	report.expect ( world::query_find ( game, reads, middle, chunk ) < 0, "and one that is gone is not found" );

}

void tests::world_queries_skip_unchanged_chunks ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	stock::list < world::entity > made;

	for ( int32_t i = 0; i < 2000; i++ )
		made.push ( world::world_create_with ( game, &types.health, 1 ) );

	world::query changed;
	world::query writer;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( changed, types.health, world::query_access::CHANGED );
	world::query_add ( writer, types.health, world::query_access::WRITE );

	auto chunks_seen = [ & ] ( world::query& of ) {

		int32_t count = 0;

		walk = world::query_walk ( );

		while ( world::query_next ( game, of, walk, chunk ) )
			count++;

		return count;

	};

	report.same ( chunks_seen ( changed ), 3, "a first run sees every chunk as changed" );
	world::query_finish ( game, changed );
	game.tick++;
	report.same ( chunks_seen ( changed ), 0, "with no writes since, it sees none" );
	world::world_write ( game, made [ 1000 ], types.health );
	report.same ( chunks_seen ( changed ), 1, "a write marks only its chunk" );
	world::query_finish ( game, changed );
	game.tick++;
	report.same ( chunks_seen ( writer ), 3, "a writing query" );
	report.same ( chunks_seen ( changed ), 3, "marks every chunk it was handed" );

}

void tests::world_commands_apply_in_a_fixed_order ( check& report ) {

	auto run = [ & ] ( bool swapped, uint32_t& first_index, uint32_t& second_index, float& amount, bool& tagged ) {

		world::world game;

		world::world_start ( game );

		world_test_types types = world_test_register ( game );
		world::entity doomed = world::world_create_with ( game, &types.spot, 1 );
		world::entity kept = world::world_create_with ( game, &types.spot, 1 );
		world::command_list a;
		world::command_list b;
		float seven = 7.0f;
		uint8_t bytes [ 12 ] = { };

		bytes [ 0 ] = 1;
		stock::bytes_copy ( bytes + 4, &seven, 4 );
		world::commands_at ( a, 1, 1, 0 );

		world::entity made_a = world::commands_create ( a, &types.health, 1 );

		world::commands_set ( a, made_a, types.health, bytes, 12 );
		world::commands_at ( b, 1, 0, 3 );

		world::entity made_b = world::commands_create ( b, &types.spot, 1 );

		world::commands_add ( b, made_b, types.player );
		world::commands_at ( a, 0, 5, 0 );
		world::commands_destroy ( a, doomed );
		world::commands_destroy ( a, doomed );
		world::commands_add ( b, doomed, types.turn );
		world::commands_remove ( b, kept, types.spot );

		world::command_list* lists [ 2 ] = { swapped ? &b : &a, swapped ? &a : &b };

		world::commands_apply ( game, lists, 2 );

		world::query spots;
		world::query healthy;
		world::query_walk walk;
		world::query_chunk chunk;

		world::query_add ( spots, types.player, world::query_access::WITH );
		world::query_add ( healthy, types.health, world::query_access::READ );
		first_index = world::query_next ( game, spots, walk, chunk ) ? chunk.ids [ 0 ].index : 99;
		walk = world::query_walk ( );
		second_index = world::query_next ( game, healthy, walk, chunk ) ? chunk.ids [ 0 ].index : 99;
		amount = 0.0f;

		if ( second_index != 99 )
			stock::bytes_copy ( &amount, chunk.arrays [ 0 ] + 4, 4 );

		tagged = world::world_count ( game ) == 3 && !world::world_has ( game, kept, types.spot ) && a.commands.empty ( ) && b.commands.empty ( );

		return doomed.index;

	};

	uint32_t first = 0;
	uint32_t second = 0;
	uint32_t first_swapped = 0;
	uint32_t second_swapped = 0;
	float amount = 0.0f;
	float amount_swapped = 0.0f;
	bool fine = false;
	bool fine_swapped = false;
	uint32_t doomed = run ( false, first, second, amount, fine );

	run ( true, first_swapped, second_swapped, amount_swapped, fine_swapped );
	report.expect ( first == doomed && second == 2, "commands run by system, then chunk, then row: the destroy frees an index the next create reuses" );
	report.expect ( first == first_swapped && second == second_swapped && amount == amount_swapped, "the order the lists come in changes nothing" );
	report.expect ( amount == 7.0f, "a value set on a freshly made entity lands" );
	report.expect ( fine && fine_swapped, "commands on dead entities are skipped, removals apply, and the lists are emptied" );

}

void tests::world_resources_and_events ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );

	game.tick = 4;

	uint8_t* clock = world::resource_add ( game, types.clock );
	int64_t ticks = 0;

	report.expect ( clock != nullptr && clock [ 0 ] == 0 && world::resource_find ( game, types.clock )->written == 4, "a resource starts from its defaults" );
	report.expect ( world::resource_add ( game, types.health ) == nullptr && world::resource_read ( game, types.health ) == nullptr, "a component is not a resource" );
	game.tick = 6;
	ticks = 42;
	stock::bytes_copy ( world::resource_write ( game, types.clock ), &ticks, 8 );
	ticks = 0;
	stock::bytes_copy ( &ticks, world::resource_read ( game, types.clock ), 8 );
	report.expect ( ticks == 42 && world::resource_find ( game, types.clock )->written == 6 && world::resource_add ( game, types.clock ) == world::resource_read ( game, types.clock ), "one value per world, marked when written" );

	world::command_list early;
	world::command_list late;
	const int32_t first [ 2 ] = { 10, 1 };
	const int32_t second [ 2 ] = { 20, 2 };
	int32_t count = 0;

	world::commands_at ( late, 3, 0, 0 );
	world::commands_emit ( late, types.bump, second, 8 );
	world::commands_at ( early, 2, 0, 0 );
	world::commands_emit ( early, types.bump, first, 8 );

	world::command_list* lists [ 2 ] = { &late, &early };

	world::commands_apply ( game, lists, 2 );
	world::events_read ( game, types.bump, count );
	report.same ( count, 0, "events are not read in the phase that writes them" );
	world::events_advance ( game );

	const int32_t* seen = reinterpret_cast < const int32_t* > ( world::events_read ( game, types.bump, count ) );

	report.expect ( count == 2 && seen [ 1 ] == 1 && seen [ 3 ] == 2, "they arrive in the next phase, in system order" );
	world::events_advance ( game );
	world::events_read ( game, types.bump, count );
	report.same ( count, 0, "and are gone the phase after" );
	report.expect ( !world::events_post ( game, types.bump, first, 4 ) && !world::events_post ( game, types.clock, first, 8 ), "an event of the wrong size or type is refused" );

}

int32_t tests::world_test_turn ( world::world& in, int32_t type, int64_t tick ) {

	lathe::tick now;
	int32_t count = 0;

	now.step = 1.0 / 50.0;
	now.rate = 50;
	now.number = tick;
	stock::bytes_copy ( world::resource_add ( in, in.types.tick ), &now, sizeof ( now ) );
	world::events_advance ( in );
	world::events_read ( in, type, count );

	return count;

}

void tests::events_wait_for_their_tick ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const int32_t early [ 2 ] = { 10, 1 };
	const int32_t late [ 2 ] = { 20, 2 };
	int32_t count = 0;

	world_test_turn ( game, types.bump, 100 );
	report.same ( world::schedule_ticks_in ( game, 0.1 ), 5, "a tenth of a second is five ticks at fifty a second" );
	report.same ( world::schedule_ticks_in ( game, 0.101 ), 6, "a part of a tick counts as a whole one" );
	report.same ( world::schedule_ticks_in ( game, 0.001 ), 1, "any wait at all is at least one tick" );
	report.same ( world::schedule_ticks_in ( game, 0.0 ), 0, "no wait is no ticks" );
	report.same ( world::schedule_ticks_in ( game, -3.0 ), 0, "and neither is a wait below zero" );
	report.expect ( world::events_post_later ( game, types.bump, late, 8, 3, world::entity ( ) ) && world::events_post_later ( game, types.bump, early, 8, 2, world::entity ( ) ), "two events are left to wait" );
	report.expect ( !world::events_post_later ( game, types.bump, late, 4, 3, world::entity ( ) ), "an event of the wrong size is refused" );
	report.same ( world_test_turn ( game, types.bump, 101 ), 0, "nothing arrives a tick early" );
	world::events_advance ( game, false );
	world::events_read ( game, types.bump, count );
	report.same ( count, 0, "nor in a phase between two ticks" );
	report.same ( world_test_turn ( game, types.bump, 102 ), 1, "the shorter wait is over first" );
	report.same ( reinterpret_cast < const int32_t* > ( world::events_read ( game, types.bump, count ) ) [ 0 ], 10, "with what it was sent with" );
	report.same ( world_test_turn ( game, types.bump, 103 ), 1, "the longer one follows on its own tick" );
	report.same ( reinterpret_cast < const int32_t* > ( world::events_read ( game, types.bump, count ) ) [ 0 ], 20, "with its own" );
	report.same ( world_test_turn ( game, types.bump, 104 ), 0, "and each arrives once" );

	lathe::flow flow;

	world::events_post_later ( game, types.bump, late, 8, 2, world::entity ( ) );
	flow.paused = 1;
	stock::bytes_copy ( world::resource_add ( game, game.types.flow ), &flow, sizeof ( flow ) );
	report.expect ( world_test_turn ( game, types.bump, 105 ) == 0 && world_test_turn ( game, types.bump, 106 ) == 0 && world_test_turn ( game, types.bump, 107 ) == 0, "a paused game does not use up the wait" );
	flow.paused = 0;
	stock::bytes_copy ( world::resource_add ( game, game.types.flow ), &flow, sizeof ( flow ) );
	report.same ( world_test_turn ( game, types.bump, 108 ), 0, "it goes on where it stood" );
	report.same ( world_test_turn ( game, types.bump, 109 ), 1, "and ends two running ticks after it began" );

}

void tests::events_that_wait_can_be_dropped ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	world::entity first = world::world_create ( game );
	world::entity second = world::world_create ( game );
	const int32_t one [ 2 ] = { 1, 0 };
	const int32_t two [ 2 ] = { 2, 0 };
	const int32_t free [ 2 ] = { 3, 0 };
	int32_t count = 0;

	world_test_turn ( game, types.bump, 1 );
	world::events_post_later ( game, types.bump, one, 8, 2, first );
	world::events_post_later ( game, types.bump, two, 8, 2, second );
	world::events_post_later ( game, types.bump, free, 8, 2, world::entity ( ) );
	world::events_forget ( game, types.bump, first );
	report.same ( world_test_turn ( game, types.bump, 3 ), 2, "forgetting one entity leaves the others waiting" );

	const int32_t* seen = reinterpret_cast < const int32_t* > ( world::events_read ( game, types.bump, count ) );

	report.expect ( count == 2 && seen [ 0 ] == 2 && seen [ 2 ] == 3, "in the order they were sent" );
	world::events_post_later ( game, types.bump, two, 8, 2, second );
	world::events_post_later ( game, types.bump, free, 8, 2, world::entity ( ) );
	world::world_destroy ( game, second );
	report.same ( world_test_turn ( game, types.bump, 5 ), 1, "an event tied to an entity goes with it" );
	world::events_post_later ( game, types.bump, one, 8, 2, first );
	world::events_post_later ( game, types.bump, free, 8, 2, world::entity ( ) );
	world::events_forget ( game, types.bump, world::entity ( ) );
	report.same ( world_test_turn ( game, types.bump, 7 ), 0, "forgetting without an entity drops them all" );

}

void tests::events_that_wait_rewind_with_the_world ( check& report ) {

	world::world game;
	world::snapshot kept;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	const int32_t sent [ 2 ] = { 5, 6 };

	world_test_turn ( game, types.bump, 10 );

	uint64_t before = world::snapshot_hash ( game );

	world::events_post_later ( game, types.bump, sent, 8, 3, world::entity ( ) );

	uint64_t waiting = world::snapshot_hash ( game );

	report.expect ( before != waiting, "an event that waits is part of the world's hash" );
	world::snapshot_take ( game, kept );
	report.same ( world_test_turn ( game, types.bump, 13 ), 1, "it arrives" );
	report.expect ( world::snapshot_restore ( game, kept ) && world::snapshot_hash ( game ) == waiting, "going back brings it back" );
	report.same ( world_test_turn ( game, types.bump, 12 ), 0, "it waits again" );
	report.same ( world_test_turn ( game, types.bump, 13 ), 1, "and arrives on the same tick as before" );

}

void tests::world_tests ( suite& into ) {

	into.add ( "world_types_describe_their_layout", world_types_describe_their_layout );
	into.add ( "world_types_refuse_bad_records", world_types_refuse_bad_records );
	into.add ( "world_entities_reuse_ids_last_freed_first", world_entities_reuse_ids_last_freed_first );
	into.add ( "world_rows_stay_packed_in_chunks", world_rows_stay_packed_in_chunks );
	into.add ( "world_components_move_between_tables", world_components_move_between_tables );
	into.add ( "world_writes_mark_their_chunks", world_writes_mark_their_chunks );
	into.add ( "world_queries_match_and_walk_chunks", world_queries_match_and_walk_chunks );
	into.add ( "world_queries_find_one_entity", world_queries_find_one_entity );
	into.add ( "world_queries_skip_unchanged_chunks", world_queries_skip_unchanged_chunks );
	into.add ( "world_commands_apply_in_a_fixed_order", world_commands_apply_in_a_fixed_order );
	into.add ( "world_resources_and_events", world_resources_and_events );
	into.add ( "events_wait_for_their_tick", events_wait_for_their_tick );
	into.add ( "events_that_wait_can_be_dropped", events_that_wait_can_be_dropped );
	into.add ( "events_that_wait_rewind_with_the_world", events_that_wait_rewind_with_the_world );

}