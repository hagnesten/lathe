#include "tests/world_tests/world_tests.h"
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
	world::types_add ( into.types, health, made.health, why );
	world::types_add ( into.types, spot, made.spot, why );
	world::types_add ( into.types, turn, made.turn, why );
	world::types_add ( into.types, player, made.player, why );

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

void tests::world_tests ( suite& into ) {

	into.add ( "world_types_describe_their_layout", world_types_describe_their_layout );
	into.add ( "world_types_refuse_bad_records", world_types_refuse_bad_records );
	into.add ( "world_entities_reuse_ids_last_freed_first", world_entities_reuse_ids_last_freed_first );
	into.add ( "world_rows_stay_packed_in_chunks", world_rows_stay_packed_in_chunks );
	into.add ( "world_components_move_between_tables", world_components_move_between_tables );
	into.add ( "world_writes_mark_their_chunks", world_writes_mark_their_chunks );
	into.add ( "world_queries_match_and_walk_chunks", world_queries_match_and_walk_chunks );
	into.add ( "world_queries_skip_unchanged_chunks", world_queries_skip_unchanged_chunks );

}