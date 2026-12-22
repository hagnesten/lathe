#include "tests/containers_tests/containers_tests.h"
#include "stock/containers/shared/shared.h"
#include "stock/containers/table/table.h"
#include "stock/containers/ring/ring.h"
#include "stock/containers/pool/pool.h"
#include "stock/memory/arena/arena.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/bits/bits.h"

void tests::table_matches_a_plain_array ( check& report ) {

	stock::table < uint64_t, int32_t > found;
	stock::random_state random = stock::random_seeded ( 404 );
	bool present [ CONTAINERS_KEYS ] = { };
	int32_t values [ CONTAINERS_KEYS ] = { };
	int32_t count = 0;
	bool agrees = true;

	for ( int32_t step = 0; step < 40000 && agrees; step++ ) {

		uint64_t key = stock::random_below ( random, CONTAINERS_KEYS );
		uint32_t action = stock::random_below ( random, 3 );

		if ( action == 0 ) {

			int32_t value = static_cast < int32_t > ( stock::random_next ( random ) & 0xFFFF );

			count += present [ key ] ? 0 : 1;
			present [ key ] = true;
			values [ key ] = value;
			found.set ( key, value );

		} else if ( action == 1 ) {

			bool removed = found.remove ( key );

			agrees = agrees && removed == present [ key ];
			count -= present [ key ] ? 1 : 0;
			present [ key ] = false;

		} else {

			const int32_t* at = found.find ( key );

			agrees = agrees && ( at != nullptr ) == present [ key ] && ( !at || *at == values [ key ] );

		}

		agrees = agrees && found.count ( ) == count;

	}

	for ( uint64_t key = 0; key < CONTAINERS_KEYS && agrees; key++ )
		agrees = found.has ( key ) == present [ key ] && ( !present [ key ] || *found.find ( key ) == values [ key ] );

	for ( int32_t i = 0; i < found.count ( ) && agrees; i++ )
		agrees = present [ found.keys [ i ] ] && values [ found.keys [ i ] ] == found.values [ i ];

	report.expect ( agrees, "forty thousand random sets, removes and finds agree with a plain array" );
	report.expect ( found.slots.count ( ) >= found.count ( ) * 2, "the table stays at most half full" );
	found.clear ( );
	report.expect ( found.empty ( ) && !found.has ( 3 ) && found.find ( 3 ) == nullptr, "a cleared table holds nothing" );
	report.same ( found.at_or_add ( 7 ), 0, "a missing value starts as its default" );
	found.at_or_add ( 7 ) += 5;
	report.same ( *found.find ( 7 ), 5, "and is changed where it lives" );

}

void tests::table_holds_text_keys_in_order ( check& report ) {

	stock::table < stock::text, stock::list < int32_t > > names;
	const char* words [ 6 ] = { "ember", "spark", "drifter", "heat", "dash", "level" };

	for ( int32_t i = 0; i < 6; i++ ) {

		stock::list < int32_t > numbers;

		numbers.fill ( i + 1, i );
		names.set ( stock::text ( words [ i ] ), numbers );

	}

	bool ordered = true;

	for ( int32_t i = 0; i < 6; i++ )
		ordered = ordered && names.keys [ i ] == words [ i ] && names.values [ i ].count ( ) == i + 1;

	report.expect ( ordered, "entries keep the order they were added in" );
	report.expect ( names.has ( stock::text ( "heat" ) ) && !names.has ( stock::text ( "cold" ) ), "text keys are found by their letters" );
	report.expect ( names.remove ( stock::text ( "spark" ) ) && names.keys [ 1 ] == "level" && names.count ( ) == 5, "removing moves the last entry into the gap" );
	report.expect ( names.find ( stock::text ( "level" ) ) && names.find ( stock::text ( "level" ) )->count ( ) == 6, "and keeps it findable" );

	stock::table < int32_t, int32_t > crowded;
	bool all = true;

	for ( int32_t i = 0; i < 1000; i++ )
		crowded.set ( i * 1024, i );

	for ( int32_t i = 0; i < 1000; i += 2 )
		all = all && crowded.remove ( i * 1024 );

	for ( int32_t i = 0; i < 1000; i++ ) {

		const int32_t* at = crowded.find ( i * 1024 );

		all = all && ( i % 2 == 0 ? at == nullptr : at && *at == i );

	}

	report.expect ( all, "keys that share low bits are kept apart and removed cleanly" );

}

void tests::group_keeps_each_member_once ( check& report ) {

	stock::group < stock::text > seen;

	report.expect ( seen.add ( stock::text ( "a" ) ) && seen.add ( stock::text ( "b" ) ) && !seen.add ( stock::text ( "a" ) ), "a member is added once" );
	report.expect ( seen.count ( ) == 2 && seen.has ( stock::text ( "b" ) ) && seen.members ( ) [ 0 ] == "a", "and listed in order" );
	report.expect ( seen.remove ( stock::text ( "a" ) ) && !seen.remove ( stock::text ( "a" ) ) && seen.count ( ) == 1, "and removed once" );
	seen.clear ( );
	report.expect ( seen.empty ( ), "clearing empties it" );

}

void tests::ring_wraps_grows_and_keeps_order ( check& report ) {

	stock::ring < stock::text > queue;
	stock::list < stock::text > plain;
	stock::random_state random = stock::random_seeded ( 8 );
	int32_t made = 0;
	bool agrees = true;

	for ( int32_t step = 0; step < 5000 && agrees; step++ ) {

		uint32_t action = stock::random_below ( random, 5 );

		if ( action < 2 || plain.empty ( ) ) {

			stock::writer name;

			name.add ( "item " ).number ( made++ );
			queue.push ( stock::text ( name.get ( ) ) );
			plain.push ( stock::text ( name.get ( ) ) );

		} else if ( action == 2 ) {

			stock::writer name;

			name.add ( "front " ).number ( made++ );
			queue.push_front ( stock::text ( name.get ( ) ) );
			plain.insert ( 0, stock::text ( name.get ( ) ) );

		} else if ( action == 3 ) {

			agrees = agrees && queue.take ( ) == plain [ 0 ];
			plain.remove ( 0 );

		} else {

			agrees = agrees && queue.take_back ( ) == plain.back ( );
			plain.pop ( );

		}

		agrees = agrees && queue.count ( ) == plain.count ( );

		for ( int32_t i = 0; i < plain.count ( ) && agrees && step % 97 == 0; i++ )
			agrees = queue [ i ] == plain [ i ];

	}

	report.expect ( agrees, "pushes and takes at both ends agree with a list" );

	stock::ring < stock::text > moved = stock::move ( queue );

	report.expect ( queue.empty ( ) && moved.count ( ) == plain.count ( ), "a ring moves without copying" );
	moved.clear ( );
	report.expect ( moved.empty ( ), "and clears" );

}

void tests::pool_handles_go_stale_when_removed ( check& report ) {

	stock::pool < stock::text > things;
	stock::pool_handle a = things.add ( stock::text ( "first" ) );
	stock::pool_handle b = things.add ( stock::text ( "second" ) );

	report.expect ( a.valid ( ) && b.valid ( ) && !( a == b ) && things.count ( ) == 2, "added items get their own handles" );
	report.expect ( things.get ( a ) && *things.get ( a ) == "first", "and are found by them" );
	report.expect ( things.remove ( a ) && things.get ( a ) == nullptr && !things.remove ( a ), "a removed handle finds nothing" );

	stock::pool_handle c = things.add ( stock::text ( "third" ) );

	report.expect ( c.index == a.index && c.generation != a.generation && things.get ( a ) == nullptr && *things.get ( c ) == "third", "a reused slot gets a new generation" );
	report.expect ( things.get ( stock::pool_handle ( ) ) == nullptr && things.get ( { 99, 1 } ) == nullptr, "empty and unknown handles find nothing" );
	report.expect ( things.handle_at ( 1 ) == b && !things.handle_at ( 5 ).valid ( ), "slots give back their handles" );
	things.clear ( );
	report.expect ( things.count ( ) == 0 && things.get ( b ) == nullptr, "clearing removes everything" );

}

void tests::arena_hands_out_aligned_memory_and_rewinds ( check& report ) {

	stock::arena scratch;
	bool aligned = true;

	scratch.block_bytes = 4096;

	for ( int32_t i = 0; i < 200; i++ ) {

		int64_t align = 1ll << ( i % 7 );
		uint8_t* at = static_cast < uint8_t* > ( stock::arena_take ( scratch, 1 + i % 37, align ) );

		aligned = aligned && at && ( reinterpret_cast < uintptr_t > ( at ) & static_cast < uintptr_t > ( align - 1 ) ) == 0;

		if ( at )
			at [ 0 ] = static_cast < uint8_t > ( i );

	}

	report.expect ( aligned, "every piece has the asked alignment" );
	report.expect ( stock::arena_blocks ( scratch ) >= 2, "full blocks chain to new ones" );

	stock::arena_mark mark = stock::arena_save ( scratch );
	int64_t before = stock::arena_used ( scratch );
	int32_t blocks = stock::arena_blocks ( scratch );
	uint8_t* big = static_cast < uint8_t* > ( stock::arena_take ( scratch, 100000 ) );

	report.expect ( big != nullptr && stock::arena_blocks ( scratch ) == blocks + 1, "a piece larger than a block gets its own" );
	stock::arena_rewind ( scratch, mark );
	report.expect ( stock::arena_used ( scratch ) == before && stock::arena_blocks ( scratch ) == blocks, "rewinding gives back everything after the mark" );

	int32_t* numbers = stock::arena_array < int32_t > ( scratch, 16 );

	report.expect ( numbers != nullptr && stock::arena_array < int32_t > ( scratch, 0 ) == nullptr, "arrays of plain data" );
	report.expect ( stock::arena_take ( scratch, 8, 3 ) == nullptr && stock::arena_take ( scratch, -1 ) == nullptr, "bad sizes and alignments are refused" );
	stock::arena_reset ( scratch );
	report.expect ( stock::arena_blocks ( scratch ) == 1 && stock::arena_used ( scratch ) == 0, "a reset keeps one empty block" );
	stock::arena_release ( scratch );
	report.expect ( stock::arena_blocks ( scratch ) == 0, "and a release gives everything back" );

}

void tests::shared_values_go_with_their_last_holder ( check& report ) {

	stock::list < int32_t > numbers;

	numbers.push ( 7 );

	stock::shared < stock::list < int32_t > > first ( stock::move ( numbers ) );
	stock::shared < stock::list < int32_t > > second = first;
	stock::shared < stock::list < int32_t > > third;

	report.expect ( first.get ( ) == second.get ( ) && first.holders ( ) == 2 && !third.get ( ), "a copy holds the same value" );
	third = stock::move ( second );
	report.expect ( third.holders ( ) == 2 && !second.get ( ), "moving a holder adds none" );
	first = stock::shared < stock::list < int32_t > > ( );
	report.expect ( third.holders ( ) == 1 && ( *third.get ( ) ) [ 0 ] == 7, "and the value stays while one is left" );

}

void tests::hash_bytes_spreads_and_repeats ( check& report ) {

	uint8_t bytes [ 64 ] = { };
	stock::random_state random = stock::random_seeded ( 55 );

	for ( uint8_t& one : bytes )
		one = static_cast < uint8_t > ( stock::random_next ( random ) );

	uint64_t whole = stock::hash_bytes ( bytes, 64 );
	int64_t flipped = 0;
	int32_t least = 64;
	int32_t most = 0;

	for ( int32_t bit = 0; bit < 512; bit++ ) {

		bytes [ bit / 8 ] ^= static_cast < uint8_t > ( 1u << ( bit % 8 ) );

		int32_t changed = stock::bit_count ( whole ^ stock::hash_bytes ( bytes, 64 ) );

		bytes [ bit / 8 ] ^= static_cast < uint8_t > ( 1u << ( bit % 8 ) );
		flipped += changed;
		least = changed < least ? changed : least;
		most = changed > most ? changed : most;

	}

	stock::writer spread;

	spread.add ( "flipping any one input bit changes about half the output bits: " ).fixed ( static_cast < double > ( flipped ) / 512.0, 2 ).add ( " on average, " ).number ( least ).add ( " to " ).number ( most );
	report.expect ( flipped > 512 * 30 && flipped < 512 * 34 && least > 12 && most < 52, spread.get ( ) );

	stock::group < uint64_t > prefixes;

	for ( int32_t size = 0; size <= 64; size++ )
		prefixes.add ( stock::hash_bytes ( bytes, size ) );

	report.same ( prefixes.count ( ), 65, "every length of the same bytes hashes differently" );
	report.expect ( stock::hash_bytes ( bytes, 64 ) == whole && stock::hash_bytes ( bytes, 64, 1 ) != whole, "the same bytes repeat, and a seed changes the result" );
	report.expect ( stock::hash_of ( stock::text ( "Lathe" ) ) == stock::hash_of ( "Lathe" ) && stock::hash_of ( 5 ) == stock::hash_of ( static_cast < uint64_t > ( 5 ) ), "text and numbers hash the same whatever form they come in" );

	stock::writer fixed;

	fixed.add ( "the hash of Lathe is the same in every build: " ).hex ( stock::hash_of ( "Lathe" ), 16 );
	report.expect ( stock::hash_of ( "Lathe" ) == CONTAINERS_HASH_LATHE, fixed.get ( ) );

}

void tests::list_fills_plain_values_at_once ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < bool > marks;
	stock::list < int32_t > numbers;
	bool fine = true;

	bytes.fill ( 1000, 200 );
	marks.fill ( 1000, true );
	numbers.fill ( 1000, -7 );

	for ( int32_t i = 0; i < 1000; i++ )
		fine = fine && bytes [ i ] == 200 && marks [ i ] && numbers [ i ] == -7;

	report.expect ( fine && bytes.count ( ) == 1000 && marks.count ( ) == 1000, "a list is filled with one value" );
	bytes.resize ( 10 );
	bytes.resize ( 900 );
	marks.resize ( 0 );
	marks.resize ( 900 );
	numbers.resize ( 10 );
	numbers.resize ( 900 );

	for ( int32_t i = 0; i < 900; i++ )
		fine = fine && bytes [ i ] == ( i < 10 ? 200 : 0 ) && !marks [ i ] && numbers [ i ] == ( i < 10 ? -7 : 0 );

	report.expect ( fine && bytes.count ( ) == 900 && numbers.count ( ) == 900, "and what it grows by is zero, whatever was in that memory before" );
	bytes.fill ( 0, 5 );
	report.expect ( bytes.empty ( ), "filled with none it is empty" );

}

void tests::list_builds_other_values_one_by_one ( check& report ) {

	stock::list < containers_built > built;
	stock::list < containers_marked > marked;
	stock::list < stock::text > words;
	containers_built given;
	bool fine = true;

	marked.fill ( 40, containers_marked { 9 } );
	marked.resize ( 2 );
	marked.resize ( 40 );
	built.resize ( 40 );

	for ( int32_t i = 0; i < 40; i++ )
		fine = fine && built [ i ].mark == 41 && built [ i ].name == "built" && marked [ i ].mark == ( i < 2 ? 9 : 7 );

	report.expect ( fine, "values with a start of their own get it, in memory used before too" );
	given.mark = 3;
	given.name = stock::text ( "given" );
	built.fill ( 50, given );
	words.fill ( 50, stock::text ( "word" ) );

	for ( int32_t i = 0; i < 50; i++ )
		fine = fine && built [ i ].mark == 3 && built [ i ].name == "given" && built [ i ].name.get ( ) != given.name.get ( ) && words [ i ] == "word";

	report.expect ( fine && built.count ( ) == 50 && words.count ( ) == 50, "and each is filled with a copy of its own" );

}

void tests::list_fills_with_its_own_element ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < int32_t > numbers;
	stock::list < stock::text > words;
	bool fine = true;

	bytes.fill ( 0, 4 );
	bytes.resize ( 0 );
	report.expect ( bytes.empty ( ), "a list of none stays empty" );
	bytes.fill ( 1, 4 );
	numbers.fill ( 1, 5 );
	words.fill ( 1, stock::text ( "six" ) );
	report.expect ( bytes.count ( ) == 1 && bytes [ 0 ] == 4 && numbers.count ( ) == 1 && numbers [ 0 ] == 5 && words.count ( ) == 1 && words [ 0 ] == "six", "a list of one holds it" );
	bytes.fill ( 5000, bytes [ 0 ] );
	numbers.fill ( 5000, numbers [ 0 ] );
	words.fill ( 5000, words [ 0 ] );

	for ( int32_t i = 0; i < 5000; i++ )
		fine = fine && bytes [ i ] == 4 && numbers [ i ] == 5 && words [ i ] == "six";

	report.expect ( fine && bytes.count ( ) == 5000 && numbers.count ( ) == 5000 && words.count ( ) == 5000, "a list is filled with an element of its own, though its memory moves" );
	bytes.resize ( 1 );
	bytes.resize ( 2 );
	report.expect ( bytes.count ( ) == 2 && bytes [ 0 ] == 4 && bytes [ 1 ] == 0, "growing by one gives a zero" );

}

void tests::containers_tests ( suite& into ) {

	into.add ( "table_matches_a_plain_array", table_matches_a_plain_array );
	into.add ( "table_holds_text_keys_in_order", table_holds_text_keys_in_order );
	into.add ( "group_keeps_each_member_once", group_keeps_each_member_once );
	into.add ( "ring_wraps_grows_and_keeps_order", ring_wraps_grows_and_keeps_order );
	into.add ( "pool_handles_go_stale_when_removed", pool_handles_go_stale_when_removed );
	into.add ( "arena_hands_out_aligned_memory_and_rewinds", arena_hands_out_aligned_memory_and_rewinds );
	into.add ( "shared_values_go_with_their_last_holder", shared_values_go_with_their_last_holder );
	into.add ( "hash_bytes_spreads_and_repeats", hash_bytes_spreads_and_repeats );
	into.add ( "list_fills_plain_values_at_once", list_fills_plain_values_at_once );
	into.add ( "list_builds_other_values_one_by_one", list_builds_other_values_one_by_one );
	into.add ( "list_fills_with_its_own_element", list_fills_with_its_own_element );

}