#include "tests/binary_tests/binary_tests.h"
#include "world/snapshots/snapshots.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

void tests::binary_round_trips_a_world ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );
	int64_t ticks = 1234;

	scene_test_fill ( game, types );
	stock::bytes_copy ( world::resource_add ( game, types.base.clock ), &ticks, 8 );

	world::entity gone = world::world_create_with ( game, &types.base.health, 1 );

	world::world_create_with ( game, &types.base.spot, 1 );
	world::world_destroy ( game, gone );
	game.tick = 99;

	stock::list < uint8_t > bytes;
	stock::list < uint8_t > again;
	world::world fresh;
	stock::text why;

	scene_test_register ( fresh );
	report.expect ( world::binary_write ( game, bytes ) && bytes.count ( ) > 100, "a world is written" );

	if ( !report.expect ( world::binary_read ( fresh, bytes.data ( ), bytes.count ( ), why ), why.get ( ) ) )
		return;

	report.expect ( world::snapshot_hash ( fresh ) == world::snapshot_hash ( game ) && fresh.tick == 99, "and read back into the same state, ids, free list and store included" );
	report.expect ( world::world_create ( fresh ) == world::world_create ( game ), "handing out the same next id" );
	world::world_destroy ( fresh, world::entities_at ( fresh.entities, 5 ) );
	world::world_destroy ( game, world::entities_at ( game.entities, 5 ) );
	world::binary_write ( fresh, again );
	world::binary_write ( game, bytes );
	report.expect ( bytes.count ( ) == again.count ( ) && stock::bytes_equal ( bytes.data ( ), again.data ( ), bytes.count ( ) ), "two worlds in the same state write the same bytes" );

}

void tests::binary_converts_changed_layouts ( check& report ) {

	world::world before;
	world::world after;
	world::type_record old_mover;
	world::type_record old_only;
	world::type_record new_mover;
	int32_t old_mover_id = TYPES_NONE;
	int32_t old_only_id = TYPES_NONE;
	int32_t new_mover_id = TYPES_NONE;
	stock::text why;

	world::world_start ( before );
	world::world_start ( after );
	old_mover.name = stock::text ( "mover" );
	old_mover.size = 20;
	old_mover.align = 4;
	old_mover.fields.push ( world::field_make ( "speed", world::field_kind::FLOAT32, 0 ) );
	old_mover.fields.push ( world::field_make ( "lives", world::field_kind::INT32, 4 ) );
	old_mover.fields.push ( world::field_make ( "where", world::field_kind::RECORD, 8, 1, before.types.vector3 ) );
	old_only.name = stock::text ( "old_only" );
	old_only.size = 4;
	old_only.align = 4;
	old_only.fields.push ( world::field_make ( "value", world::field_kind::INT32, 0 ) );
	world::types_add ( before.types, old_mover, old_mover_id, why );
	world::types_add ( before.types, old_only, old_only_id, why );
	new_mover.name = stock::text ( "mover" );
	new_mover.size = 40;
	new_mover.align = 8;
	new_mover.fields.push ( world::field_make ( "health_points", world::field_kind::INT16, 0 ) );
	new_mover.fields [ 0 ].was = stock::text ( "lives" );
	new_mover.fields.push ( world::field_make ( "speed", world::field_kind::FLOAT64, 8 ) );
	new_mover.fields.push ( world::field_make ( "extra", world::field_kind::FLOAT32, 16 ) );
	new_mover.fields.push ( world::field_make ( "where", world::field_kind::RECORD, 20, 1, after.types.vector3 ) );
	new_mover.defaults.fill ( 40, 0 );
	world::types_put_float ( new_mover.defaults, 16, 7.0f );
	world::types_add ( after.types, new_mover, new_mover_id, why );

	const int32_t both [ 2 ] = { old_mover_id, old_only_id };
	world::entity one = world::world_create_with ( before, both, 2 );
	uint8_t* cell = world::world_write ( before, one, old_mover_id );
	float speed = 2.5f;
	int32_t lives = 3;
	const float where [ 3 ] = { 1.0f, 2.0f, 3.0f };

	stock::bytes_copy ( cell, &speed, 4 );
	stock::bytes_copy ( cell + 4, &lives, 4 );
	stock::bytes_copy ( cell + 8, where, 12 );

	stock::list < uint8_t > bytes;

	world::binary_write ( before, bytes );

	if ( !report.expect ( world::binary_read ( after, bytes.data ( ), bytes.count ( ), why ), why.get ( ) ) )
		return;

	const uint8_t* moved = world::world_read ( after, one, new_mover_id );
	int16_t points = 0;
	double wide = 0.0;
	float extra = 0.0f;
	float place [ 3 ] = { };

	if ( !report.expect ( moved != nullptr, "the entity keeps its id and its changed component" ) )
		return;

	stock::bytes_copy ( &points, moved, 2 );
	stock::bytes_copy ( &wide, moved + 8, 8 );
	stock::bytes_copy ( &extra, moved + 16, 4 );
	stock::bytes_copy ( place, moved + 20, 12 );
	report.expect ( points == 3, "a renamed field is found by its old name and narrowed" );
	report.expect ( wide == 2.5, "a float becomes a double" );
	report.expect ( extra == 7.0f, "a new field takes its default" );
	report.expect ( place [ 0 ] == 1.0f && place [ 2 ] == 3.0f, "a moved record keeps its values" );
	report.expect ( world::world_count ( after ) == 1 && after.tables [ world::entities_slot ( after.entities, one )->table ].types.count ( ) == 1, "a type the program no longer has is dropped" );

}

void tests::binary_refuses_damaged_files ( check& report ) {

	world::world game;
	scene_test_types types = scene_test_register ( game );

	scene_test_fill ( game, types );

	stock::list < uint8_t > bytes;
	stock::text why;
	bool refused = true;

	world::binary_write ( game, bytes );

	for ( int32_t cut = 0; cut < bytes.count ( ) && refused; cut++ ) {

		world::world fresh;

		scene_test_register ( fresh );
		refused = !world::binary_read ( fresh, bytes.data ( ), cut, why ) && !why.empty ( ) && world::world_count ( fresh ) == 0;

	}

	report.expect ( refused, "a file cut at any length is refused and leaves an empty world" );

	stock::random_state random = stock::random_seeded ( 66 );
	stock::list < uint8_t > copy;
	bool sane = true;
	int32_t read = 0;

	for ( int32_t round = 0; round < 3000 && sane; round++ ) {

		world::world fresh;

		scene_test_register ( fresh );
		copy = bytes;

		for ( int32_t i = 0; i < 2; i++ )
			copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( copy.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		if ( world::binary_read ( fresh, copy.data ( ), copy.count ( ), why ) )
			read++;
		else
			sane = !why.empty ( );

	}

	report.expect ( sane, "damaged files are refused with a reason, never read outside" );
	report.expect ( read > 0, "and damage inside values still reads" );

}

void tests::binary_tests ( suite& into ) {

	into.add ( "binary_round_trips_a_world", binary_round_trips_a_world );
	into.add ( "binary_converts_changed_layouts", binary_converts_changed_layouts );
	into.add ( "binary_refuses_damaged_files", binary_refuses_damaged_files );

}