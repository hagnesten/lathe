#include "tests/store_tests/store_tests.h"
#include "world/world/world.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/bytes/bytes.h"

void tests::store_hands_out_and_reuses_blocks ( check& report ) {

	world::store data;
	world::store_handle tiny = world::store_make ( data, 1 );
	world::store_handle even = world::store_make ( data, 16 );
	world::store_handle odd = world::store_make ( data, 17 );
	world::store_handle mid = world::store_make ( data, 100 );
	world::store_handle huge = world::store_make ( data, 70000 );

	report.expect ( tiny.valid ( ) && huge.valid ( ) && data.alive == 5, "blocks of every size are handed out" );
	report.expect ( world::store_slot_of ( data, tiny )->room == 16 && world::store_slot_of ( data, even )->room == 16 && world::store_slot_of ( data, odd )->room == 32 && world::store_slot_of ( data, mid )->room == 128 && world::store_slot_of ( data, huge )->room == 70000, "sizes round up to powers of two from 16, and the largest get their own page" );

	bool zero = true;

	for ( int32_t i = 0; i < 100; i++ )
		zero = zero && world::store_bytes ( data, mid ) [ i ] == 0;

	report.expect ( zero && world::store_size ( data, mid ) == 100, "new blocks start zeroed" );

	const world::store_slot before = *world::store_slot_of ( data, odd );

	stock::bytes_fill ( world::store_bytes ( data, odd ), 0x5A, 17 );
	report.expect ( world::store_free ( data, odd ) && !world::store_free ( data, odd ) && world::store_bytes ( data, odd ) == nullptr, "a freed handle finds nothing" );

	world::store_handle again = world::store_make ( data, 20 );
	const world::store_slot* after = world::store_slot_of ( data, again );

	report.expect ( again.slot == odd.slot && again.generation != odd.generation, "the slot is reused with a new generation" );
	report.expect ( after->page == before.page && after->offset == before.offset && world::store_bytes ( data, again ) [ 0 ] == 0, "and the block too, cleared" );
	report.expect ( world::store_free ( data, huge ) && data.alive == 4, "large blocks free their page" );
	report.expect ( !world::store_make ( data, -1 ).valid ( ) && world::store_bytes ( data, world::store_handle ( ) ) == nullptr, "bad sizes and empty handles give nothing" );

}

void tests::store_resizes_in_place_or_by_moving ( check& report ) {

	world::store data;
	world::store_handle one = world::store_make ( data, 10 );
	uint8_t* first = world::store_bytes ( data, one );

	for ( int32_t i = 0; i < 10; i++ )
		first [ i ] = static_cast < uint8_t > ( i + 1 );

	report.expect ( world::store_resize ( data, one, 16 ) && world::store_bytes ( data, one ) == first && first [ 9 ] == 10 && first [ 12 ] == 0, "growing within the block stays in place" );
	report.expect ( world::store_resize ( data, one, 4 ) && world::store_size ( data, one ) == 4 && world::store_bytes ( data, one ) == first, "and so does shrinking" );
	report.expect ( world::store_resize ( data, one, 12 ) && first [ 5 ] == 0, "regrowing clears what was cut off" );
	report.expect ( world::store_resize ( data, one, 3000 ) && world::store_bytes ( data, one ) != first, "growing past the block moves it" );

	const uint8_t* moved = world::store_bytes ( data, one );

	report.expect ( moved [ 0 ] == 1 && moved [ 3 ] == 4 && moved [ 100 ] == 0 && world::store_slot_of ( data, one )->room == 4096, "keeping the contents and clearing the rest" );
	report.expect ( world::store_resize ( data, one, 200000 ) && world::store_bytes ( data, one ) [ 2 ] == 3, "even into a page of its own" );

}

void tests::store_holds_texts ( check& report ) {

	world::store data;
	world::store_handle name;

	report.expect ( stock::equal ( world::store_text ( data, name ), "" ), "an empty handle reads as empty text" );
	report.expect ( world::store_text_set ( data, name, "Ember" ) && stock::equal ( world::store_text ( data, name ), "Ember" ), "text is kept" );
	report.expect ( world::store_text_set ( data, name, "a much longer name than before" ) && stock::equal ( world::store_text ( data, name ), "a much longer name than before" ) && data.alive == 1, "and replaced under the same handle" );
	report.expect ( world::store_text_set ( data, name, nullptr ) && stock::equal ( world::store_text ( data, name ), "" ), "null text is empty text" );

}

void tests::store_follows_components_and_snapshots ( check& report ) {

	world::world game;
	world::type_record label;
	int32_t label_id = TYPES_NONE;
	stock::text why;

	world::world_start ( game );
	label.name = stock::text ( "label" );
	label.size = 16;
	label.align = 8;
	label.fields.push ( world::field_make ( "name", world::field_kind::TEXT, 0 ) );
	label.fields.push ( world::field_make ( "points", world::field_kind::BUFFER, 8 ) );
	report.expect ( world::types_add ( game.types, label, label_id, why ) && world::types_at ( game.types, label_id )->holds_handles, "a type with text knows it holds handles" );

	world::entity one = world::world_create_with ( game, &label_id, 1 );
	world::entity two = world::world_create_with ( game, &label_id, 1 );

	auto name_of = [ & ] ( world::entity which ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, world::world_read ( game, which, label_id ), 8 );

		return world::store_text ( game.data, handle );

	};

	auto set_name = [ & ] ( world::entity which, const char* letters ) {

		world::store_handle handle;
		uint8_t* cell = world::world_write ( game, which, label_id );

		stock::bytes_copy ( &handle, cell, 8 );
		world::store_text_set ( game.data, handle, letters );
		stock::bytes_copy ( cell, &handle, 8 );

		world::store_handle points = world::store_make ( game.data, 64 );

		stock::bytes_copy ( cell + 8, &points, 8 );

	};

	set_name ( one, "first" );
	set_name ( two, "second" );
	report.expect ( stock::equal ( name_of ( one ), "first" ) && game.data.alive == 4, "components refer to their texts and buffers by handle" );

	uint64_t before = world::snapshot_hash ( game );
	world::snapshot kept;

	world::snapshot_take ( game, kept );
	world::world_destroy ( game, one );
	report.same ( game.data.alive, 2, "destroying an entity frees its texts and buffers" );
	world::world_remove ( game, two, label_id );
	report.same ( game.data.alive, 0, "and so does removing the component" );
	report.expect ( world::snapshot_restore ( game, kept ) && world::snapshot_hash ( game ) == before && stock::equal ( name_of ( one ), "first" ) && stock::equal ( name_of ( two ), "second" ), "a snapshot brings the texts back with their entities" );

	world::store_handle handle;

	stock::bytes_copy ( &handle, world::world_read ( game, two, label_id ), 8 );
	world::store_bytes ( game.data, handle ) [ 0 ] = 'S';
	report.expect ( world::snapshot_hash ( game ) != before, "and the hash sees the letters" );

}

void tests::store_tests ( suite& into ) {

	into.add ( "store_hands_out_and_reuses_blocks", store_hands_out_and_reuses_blocks );
	into.add ( "store_resizes_in_place_or_by_moving", store_resizes_in_place_or_by_moving );
	into.add ( "store_holds_texts", store_holds_texts );
	into.add ( "store_follows_components_and_snapshots", store_follows_components_and_snapshots );

}