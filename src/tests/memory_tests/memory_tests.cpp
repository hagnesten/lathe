#include "tests/memory_tests/memory_tests.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/remains/remains.h"
#include "os/threading/threads/threads.h"

void tests::memory_hold_run ( void* given ) {

	memory_crew& crew = *static_cast < memory_crew* > ( given );

	for ( int32_t i = 0; i < MEMORY_TESTS_BLOCKS; i++ )
		crew.blocks [ i ] = stock::allocate ( 24 + i % 200, stock::memory_tag::TESTS );

	crew.ready->add ( 1 );

	while ( crew.go->load ( ) == 0 )
		stock::cpu_rest ( );

	for ( int32_t i = 0; i < MEMORY_TESTS_BLOCKS; i++ )
		stock::release ( crew.blocks [ i ] );

}

void tests::memory_fill_run ( void* given ) {

	memory_crew& crew = *static_cast < memory_crew* > ( given );

	for ( int32_t i = 0; i < MEMORY_TESTS_BLOCKS; i++ )
		crew.blocks [ i ] = stock::allocate ( 40, stock::memory_tag::TESTS );

}

void tests::memory_churn_run ( void* given ) {

	memory_crew& crew = *static_cast < memory_crew* > ( given );
	void* ring [ 128 ] = { };
	uint32_t marks [ 128 ] = { };
	int64_t sizes [ 128 ] = { };

	for ( int64_t step = 0; step < crew.steps; step++ ) {

		crew.random = crew.random * 6364136223846793005ull + 1442695040888963407ull;

		int32_t at = static_cast < int32_t > ( ( crew.random >> 33 ) % 128 );

		if ( ring [ at ] ) {

			const uint32_t* words = static_cast < const uint32_t* > ( ring [ at ] );

			for ( int64_t i = 0; i < sizes [ at ] / 4; i++ )
				if ( words [ i ] != marks [ at ] )
					crew.broken++;

			stock::release ( ring [ at ] );

		}

		sizes [ at ] = 4 + static_cast < int64_t > ( ( crew.random >> 20 ) % 2000 ) / 4 * 4;
		marks [ at ] = static_cast < uint32_t > ( crew.random >> 32 );
		ring [ at ] = stock::allocate ( sizes [ at ], stock::memory_tag::TESTS );

		uint32_t* words = static_cast < uint32_t* > ( ring [ at ] );

		for ( int64_t i = 0; i < sizes [ at ] / 4; i++ )
			words [ i ] = marks [ at ];

	}

	for ( void* block : ring )
		stock::release ( block );

}

void tests::blocks_freed_on_another_thread_come_back ( check& report ) {

	int64_t before = stock::memory_used ( stock::memory_tag::TESTS ).blocks;
	memory_crew* crew = static_cast < memory_crew* > ( stock::allocate_zeroed ( sizeof ( memory_crew ), stock::memory_tag::TESTS ) );
	os::thread worker;

	worker.start ( memory_fill_run, crew );
	worker.join ( );
	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).blocks - before, MEMORY_TESTS_BLOCKS + 1, "blocks made on a thread that ended are still counted" );

	for ( int32_t i = 0; i < MEMORY_TESTS_BLOCKS; i++ )
		stock::release ( crew->blocks [ i ] );

	stock::release ( crew );
	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).blocks - before, 0, "and freeing them here brings the count back" );

}

void tests::counts_stay_exact_while_threads_hold_blocks ( check& report ) {

	stock::atomic < int32_t > ready;
	stock::atomic < int32_t > go;
	memory_crew* crews = static_cast < memory_crew* > ( stock::allocate_zeroed ( sizeof ( memory_crew ) * MEMORY_TESTS_THREADS, stock::memory_tag::GENERAL ) );
	os::thread workers [ MEMORY_TESTS_THREADS ];
	int64_t before = stock::memory_used ( stock::memory_tag::TESTS ).blocks;
	int64_t before_bytes = stock::memory_used ( stock::memory_tag::TESTS ).bytes;
	int64_t bytes = 0;

	for ( int32_t i = 0; i < MEMORY_TESTS_BLOCKS; i++ )
		bytes += 24 + i % 200;

	for ( int32_t i = 0; i < MEMORY_TESTS_THREADS; i++ ) {

		crews [ i ].ready = &ready;
		crews [ i ].go = &go;
		workers [ i ].start ( memory_hold_run, &crews [ i ] );

	}

	while ( ready.load ( ) < MEMORY_TESTS_THREADS )
		stock::cpu_rest ( );

	stock::memory_use held = stock::memory_used ( stock::memory_tag::TESTS );

	report.same ( held.blocks - before, MEMORY_TESTS_BLOCKS * MEMORY_TESTS_THREADS, "every block held on every thread is counted" );
	report.same ( held.bytes - before_bytes, bytes * MEMORY_TESTS_THREADS, "and every byte" );
	report.expect ( held.most_bytes >= held.bytes, "the peak is at least what is held" );
	go.store ( 1 );

	for ( int32_t i = 0; i < MEMORY_TESTS_THREADS; i++ )
		workers [ i ].join ( );

	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).blocks - before, 0, "after the threads free them and end, the count is back" );
	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).bytes - before_bytes, 0, "and so are the bytes" );
	stock::release ( crews );

}

void tests::thread_caches_return_their_blocks_when_threads_end ( check& report ) {

	int32_t slot = stock::memory_slot_for ( 64 + MEMORY_HEADER_SIZE );
	int32_t caches = stock::memory_caches ( );
	memory_crew* crew = static_cast < memory_crew* > ( stock::allocate_zeroed ( sizeof ( memory_crew ), stock::memory_tag::TESTS ) );
	os::thread worker;

	crew->steps = 20000;
	crew->random = 77;
	worker.start ( memory_churn_run, crew );
	worker.join ( );
	report.same ( stock::memory_caches ( ), caches, "a thread's cache goes away when the thread ends" );
	report.same ( crew->broken, 0, "and its blocks were never mixed up" );
	report.expect ( stock::memory_shared_blocks ( slot ) > 0, "the blocks it held are back in the shared lists" );
	stock::release ( crew );

}

void tests::thread_caches_stay_within_their_limit ( check& report ) {

	void* blocks [ 1000 ] = { };
	int32_t slot = stock::memory_slot_for ( 100 + MEMORY_HEADER_SIZE );

	for ( int32_t i = 0; i < 1000; i++ )
		blocks [ i ] = stock::allocate ( 100, stock::memory_tag::TESTS );

	for ( int32_t i = 0; i < 1000; i++ )
		stock::release ( blocks [ i ] );

	report.expect ( stock::memory_cache_held ( slot ) <= stock::memory_cache_limit ( slot ), "a thread keeps no more free blocks than its limit" );
	report.expect ( stock::memory_cache_held ( slot ) >= stock::memory_cache_limit ( slot ) / 2 - 1, "and keeps some for the next allocations" );
	report.expect ( stock::memory_cache_limit ( 0 ) >= stock::memory_cache_limit ( MEMORY_SLOT_COUNT - 1 ), "small blocks are cached in larger numbers than big ones" );

}

void tests::threads_churning_blocks_never_share_one ( check& report ) {

	memory_crew* crews = static_cast < memory_crew* > ( stock::allocate_zeroed ( sizeof ( memory_crew ) * MEMORY_TESTS_THREADS, stock::memory_tag::GENERAL ) );
	os::thread workers [ MEMORY_TESTS_THREADS ];
	int64_t before = stock::memory_used ( stock::memory_tag::TESTS ).blocks;
	int32_t broken = 0;

	for ( int32_t i = 0; i < MEMORY_TESTS_THREADS; i++ ) {

		crews [ i ].steps = 60000;
		crews [ i ].random = 0x9E3779B97F4A7C15ull * static_cast < uint64_t > ( i + 1 );
		workers [ i ].start ( memory_churn_run, &crews [ i ] );

	}

	for ( int32_t i = 0; i < MEMORY_TESTS_THREADS; i++ ) {

		workers [ i ].join ( );
		broken += crews [ i ].broken;

	}

	report.same ( broken, 0, "no block was handed to two threads at once" );
	report.same ( stock::memory_used ( stock::memory_tag::TESTS ).blocks - before, 0, "every block came back" );
	stock::release ( crews );

}

void tests::remains_name_each_kind_left_behind ( check& report ) {

	stock::memory_remains before;
	stock::memory_remains after;

	stock::remains_read ( before );

	void* first = stock::allocate ( 1000, stock::memory_tag::SOUND );
	void* second = stock::allocate ( 24, stock::memory_tag::SOUND );
	void* third = stock::allocate ( 100000, stock::memory_tag::WORLD );

	stock::remains_read ( after );
	stock::release ( first );
	stock::release ( second );
	stock::release ( third );

	for ( int32_t i = 0; i < static_cast < int32_t > ( stock::memory_tag::COUNT ); i++ ) {

		after.held [ i ].blocks -= before.held [ i ].blocks;
		after.held [ i ].bytes -= before.held [ i ].bytes;

	}

	stock::writer said;

	stock::remains_write ( after, said );
	report.same ( stock::remains_blocks ( after ), 3, "three blocks are held" );
	report.same ( after.held [ static_cast < int32_t > ( stock::memory_tag::SOUND ) ].bytes, 1024, "the sound blocks hold 1024 bytes" );
	report.same ( said.take ( ), "3 memory blocks were left behind, 99 KB\n  sound: 2, 1.0 KB\n  world: 1, 98 KB\n", "each kind is named with its blocks and bytes" );

	stock::memory_remains none;
	stock::writer quiet;

	stock::remains_write ( none, quiet );
	report.same ( quiet.take ( ), "no memory was left behind\n", "nothing left is said plainly" );

}

void tests::memory_tests ( suite& into ) {

	into.add ( "blocks_freed_on_another_thread_come_back", blocks_freed_on_another_thread_come_back );
	into.add ( "counts_stay_exact_while_threads_hold_blocks", counts_stay_exact_while_threads_hold_blocks );
	into.add ( "thread_caches_return_their_blocks_when_threads_end", thread_caches_return_their_blocks_when_threads_end );
	into.add ( "thread_caches_stay_within_their_limit", thread_caches_stay_within_their_limit );
	into.add ( "threads_churning_blocks_never_share_one", threads_churning_blocks_never_share_one );
	into.add ( "remains_name_each_kind_left_behind", remains_name_each_kind_left_behind );

}