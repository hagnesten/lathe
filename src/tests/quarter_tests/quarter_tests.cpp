#include "tests/quarter_tests/quarter_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "world/links/transforms/transforms.h"
#include "world/resources/resources.h"
#include "stock/codecs/hashing/hashing.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::quarter_lamps ( const world::world& in, int32_t& lit, int32_t& turns ) {

	const uint8_t* tally = world::resource_read ( in, world::types_find ( in.types, "quarter::tally" ) );

	if ( !tally )
		return false;

	stock::bytes_copy ( &lit, tally + 4, 4 );
	stock::bytes_copy ( &turns, tally + 8, 4 );

	return true;

}

uint64_t tests::quarter_places ( const world::world& in, uint64_t seed ) {

	for ( int32_t i = 0; i < in.entities.slots.count ( ); i++ ) {

		world::entity one = { static_cast < uint32_t > ( i ), in.entities.slots [ i ].generation };

		if ( !world::entities_alive ( in.entities, one ) )
			continue;

		world::placed_transform placed = world::transforms_world ( in, one );

		seed = stock::hash_bytes ( &placed, sizeof ( placed ), seed );

	}

	return seed;

}

void tests::quarter_climbs_by_turning ( check& report ) {

	const quarter_move moves [ ] = {
		{ 30, "move", 97, -1.0f }, { 78, "jump" }, { 140, "turn_right" },
		{ 180, "move", 50, 1.0f }, { 182, "jump" }, { 260, "turn_left" },
		{ 300, "move", 80, 1.0f }, { 316, "jump" }, { 400, "turn_right" },
		{ 440, "move", 97, -1.0f }, { 448, "jump" }
	};
	const quarter_check checks [ ] = {
		{ 139, 1, 0, "the low lamp is lit from the ground" },
		{ 259, 2, 1, "the middle one after a quarter turn brings its ledge beside the low one" },
		{ 399, 3, 2, "the high one after turning back" },
		{ QUARTER_TESTS_TICKS, 4, 3, "and the last on the tower after a third turn" }
	};
	stock::text root;
	stock::text game;
	stock::text why;

	if ( !driver_ship_sample ( "quarter_climbs_by_turning", "quarter", report, root, game ) )
		return;

	{

		ship::player_state played;
		uint64_t places = 0;
		bool fine = report.expect ( ship::player_open ( played, game, why ), why.get ( ) );

		for ( int32_t tick = 1; tick <= QUARTER_TESTS_TICKS && fine; tick++ ) {

			for ( const quarter_move& move : moves )
				if ( move.tick == tick )
					fine = report.expect ( play::play_hold_action ( played.play, move.action, move.ticks, move.x, 0.0f, why ), why.get ( ) );

			fine = fine && report.expect ( ship::player_ticks ( played, 1, nullptr ), "the game ticks" );
			places = quarter_places ( *played.play.in, places );

			for ( const quarter_check& one : checks ) {

				int32_t lit = -1;
				int32_t turns = -1;

				if ( one.tick != tick )
					continue;

				quarter_lamps ( *played.play.in, lit, turns );
				report.expect ( lit == one.lit && turns == one.turns, stock::writer ( ).add ( one.said ).add ( ": " ).number ( lit ).add ( " lit after " ).number ( turns ).add ( " turns" ).get ( ) );

			}

		}

		report.same ( stock::text ( stock::writer ( ).hex ( places, 16 ).get ( ) ), "fb11dd5f0faf7f2a", "everything in the level is at the same place, turn and size on every tick, on every system and build" );

	}

	os::folder_remove_tree ( root );

}

void tests::quarter_tests ( suite& into ) {

	into.add ( "quarter_climbs_by_turning", quarter_climbs_by_turning );

}