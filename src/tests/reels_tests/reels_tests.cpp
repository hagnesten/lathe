#include "tests/reels_tests/reels_tests.h"
#include "world/snapshots/snapshots.h"
#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::reels_record ( world::reel& into, stock::list < uint64_t >& hashes, int32_t ticks ) {

	world::world game;
	replays_setup setup;
	stock::random_state random = stock::random_seeded ( 271 );
	stock::list < uint8_t > beside;

	replays_prepare ( game, setup, true );
	world::reel_start ( into, "game", game );

	for ( int32_t t = 0; t < ticks; t++ ) {

		int32_t input [ 2 ] = { 0, static_cast < int32_t > ( stock::random_below ( random, 4 ) ) };
		float push = stock::random_between ( random, -1.0f, 1.0f );

		stock::bytes_copy ( input, &push, 4 );
		stock::bytes_copy ( world::resource_add ( game, setup.input ), input, 8 );
		world::schedule_tick ( setup.plan, game, nullptr );

		if ( t % 3 == 0 )
			world::world_destroy ( game, world::entities_at ( game.entities, static_cast < int32_t > ( stock::random_below ( random, 400 ) ) ) );

		beside.clear ( );
		beside.push ( static_cast < uint8_t > ( t ) );
		world::reel_add ( into, game, 100 + t * 2, beside );
		hashes.push ( world::snapshot_hash ( game ) );

	}

}

uint64_t tests::reels_hash ( const world::reel& from, world::reel_view& view, int32_t index ) {

	world::world shown;
	replays_setup setup;
	stock::list < uint8_t > bytes;
	stock::text why;

	replays_prepare ( shown, setup, false );

	if ( !world::reel_seek ( from, view, index ) )
		return 0;

	world::reel_world ( from, view, bytes );

	return world::binary_read ( shown, bytes.data ( ), bytes.count ( ), why ) ? world::snapshot_hash ( shown ) : 0;

}

void tests::a_reel_gives_back_the_world_of_any_tick ( check& report ) {

	world::reel recorded;
	world::reel loaded;
	stock::list < uint64_t > hashes;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > beside;
	world::binary_reader reader;

	reels_record ( recorded, hashes, 200 );
	world::reel_put ( recorded, bytes );
	reader.bytes = bytes.data ( );
	reader.size = bytes.count ( );

	if ( !report.expect ( world::reel_take ( reader, loaded ) && reader.at == reader.size && loaded.name == "game" && world::reel_count ( loaded ) == 200, "200 ticks of a world that gains and loses entities are written and read" ) )
		return;

	world::reel_view view;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 200; i++ )
		wrong += reels_hash ( loaded, view, i ) == hashes [ i ] ? 0 : 1;

	report.same ( wrong, 0, "each comes back to the same hash, one after another" );

	const int32_t jumps [ 6 ] = { 199, 0, 64, 63, 130, 129 };

	for ( int32_t i : jumps )
		wrong += reels_hash ( loaded, view, i ) == hashes [ i ] ? 0 : 1;

	report.same ( wrong, 0, "and in any order" );
	world::reel_beside ( view, beside );
	report.expect ( beside.count ( ) == 1 && beside [ 0 ] == 129, "with what was kept beside it" );
	report.expect ( world::reel_tick ( loaded, 129 ) == 358 && world::reel_find ( loaded, 359 ) == 129 && world::reel_find ( loaded, 360 ) == 130 && world::reel_find ( loaded, 99 ) == -1, "a tick between two recorded ones finds the one before it" );

}

void tests::a_reel_keeps_only_what_changed ( check& report ) {

	world::world game;
	replays_setup setup;
	world::reel recorded;
	stock::list < uint8_t > beside;

	replays_prepare ( game, setup, true );
	world::reel_start ( recorded, "game", game );
	world::reel_add ( recorded, game, 1, beside );

	int32_t whole = recorded.stretches [ 0 ].size;

	report.expect ( whole > 400 * 12, "the first tick holds every entity" );

	world::entity one = world::entities_at ( game.entities, 250 );

	for ( int32_t t = 0; t < 10; t++ ) {

		float amount = static_cast < float > ( t ) + 0.37f;

		stock::bytes_copy ( world::world_write ( game, one, setup.types.health ) + 4, &amount, 4 );
		game.tick++;
		world::reel_add ( recorded, game, t + 2, beside );

	}

	int32_t each = ( recorded.stretches [ 0 ].size - whole ) / 10;

	report.expect ( each <= 40, stock::writer ( ).add ( "a tick that changes one number of one entity takes " ).number ( each ).add ( " bytes, not " ).number ( whole ).take ( ).get ( ) );

}

void tests::a_reel_goes_on_from_where_it_was_cut ( check& report ) {

	const int32_t cuts [ 4 ] = { 150, 128, 65, 0 };
	world::world game;
	replays_setup setup;
	stock::list < uint8_t > beside;

	replays_prepare ( game, setup, true );

	for ( int32_t kept : cuts ) {

		world::reel recorded;
		world::reel_view view;
		stock::list < uint64_t > hashes;

		reels_record ( recorded, hashes, 200 );
		report.expect ( world::reel_cut ( recorded, 100 + kept * 2 ) && world::reel_count ( recorded ) == kept, "the ticks from the cut on are dropped" );
		world::reel_add ( recorded, game, 100 + kept * 2, beside );
		report.expect ( world::reel_count ( recorded ) == kept + 1 && reels_hash ( recorded, view, kept ) == world::snapshot_hash ( game ) && ( kept == 0 || reels_hash ( recorded, view, kept - 1 ) == hashes [ kept - 1 ] ), "and new ones follow the ones kept" );

	}

}

void tests::a_damaged_reel_is_refused ( check& report ) {

	world::reel recorded;
	stock::list < uint64_t > hashes;
	stock::list < uint8_t > bytes;
	stock::random_state random = stock::random_seeded ( 9 );
	bool refused = true;
	int32_t shown = 0;

	reels_record ( recorded, hashes, 70 );
	world::reel_put ( recorded, bytes );

	for ( int32_t cut = 0; cut < bytes.count ( ) && refused; cut += 7 ) {

		world::binary_reader reader;
		world::reel loaded;

		reader.bytes = bytes.data ( );
		reader.size = cut;
		refused = !world::reel_take ( reader, loaded );

	}

	report.expect ( refused, "a reel cut short is refused" );

	for ( int32_t round = 0; round < 3000; round++ ) {

		world::reel loaded = recorded;
		world::reel_view view;
		world::reel_stretch& hurt = loaded.stretches [ 1 ];

		for ( int32_t i = 0; i < 3; i++ )
			hurt.steps [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( hurt.steps.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_next ( random ) );

		shown += world::reel_seek ( loaded, view, 69 ) && view.state.bytes.count ( ) <= REELS_STATE_MOST ? 1 : 0;

	}

	report.expect ( shown < 3000, "damage to the steps is found or shows another world, and is never read past" );

}

void tests::events_on_their_way_are_part_of_a_saved_world ( check& report ) {

	world::world game;
	world::world fresh;
	world_test_types types;
	stock::list < uint8_t > bytes;
	stock::text why;
	int32_t count = 0;

	world::world_start ( game );
	world::world_start ( fresh );
	types = world_test_register ( game );
	world_test_register ( fresh );

	int32_t size = game.types.types [ types.bump ].size;
	stock::list < uint8_t > bump;

	bump.fill ( size, 7 );
	world::events_post ( game, types.bump, bump.data ( ), size );
	world::events_advance ( game );
	bump.fill ( size, 9 );
	world::events_post ( game, types.bump, bump.data ( ), size );
	world::events_post ( game, types.bump, bump.data ( ), size );
	world::binary_write ( game, bytes );
	report.expect ( world::binary_read ( fresh, bytes.data ( ), bytes.count ( ), why ) && world::snapshot_hash ( fresh ) == world::snapshot_hash ( game ), "a world read back has the same hash, events included" );

	const uint8_t* read = world::events_read ( fresh, types.bump, count );

	report.expect ( count == 1 && read [ 0 ] == 7, "the event being read is there" );
	world::events_advance ( fresh );
	read = world::events_read ( fresh, types.bump, count );
	report.expect ( count == 2 && read [ 0 ] == 9, "and the two for the next tick arrive on it" );

	world::world later;
	world::entity who = world::world_create ( game );

	world::world_start ( later );
	world_test_register ( later );
	world::events_advance ( game );
	bump.fill ( size, 4 );
	world::events_post_later ( game, types.bump, bump.data ( ), size, 6, who );
	bytes.clear ( );
	world::binary_write ( game, bytes );
	report.expect ( world::binary_read ( later, bytes.data ( ), bytes.count ( ), why ) && world::snapshot_hash ( later ) == world::snapshot_hash ( game ), "an event that waits is saved with the entity it is tied to" );
	report.same ( world_test_turn ( later, types.bump, 5 ), 0, "it goes on waiting in the world read back" );
	report.same ( world_test_turn ( later, types.bump, 6 ), 1, "and arrives there on its tick" );

}

void tests::reels_tests ( suite& into ) {

	into.add ( "a_reel_gives_back_the_world_of_any_tick", a_reel_gives_back_the_world_of_any_tick );
	into.add ( "a_reel_keeps_only_what_changed", a_reel_keeps_only_what_changed );
	into.add ( "a_reel_goes_on_from_where_it_was_cut", a_reel_goes_on_from_where_it_was_cut );
	into.add ( "a_damaged_reel_is_refused", a_damaged_reel_is_refused );
	into.add ( "events_on_their_way_are_part_of_a_saved_world", events_on_their_way_are_part_of_a_saved_world );

}