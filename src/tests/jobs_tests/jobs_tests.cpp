#include "tests/jobs_tests/jobs_tests.h"
#include "stock/codecs/crc/crc.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "os/process/control/control.h"
#include "os/threading/events/events.h"

void tests::jobs_finish ( jobs::pool& on, jobs::counter& until ) {

	if ( on.wait ( until, JOBS_PROOF_LIMIT ) )
		return;

	const char* said = "FAIL  jobs did not finish within the test limit\n";
	int64_t size = 0;

	while ( said [ size ] )
		size++;

	os::console_write ( said, size );
	os::process_exit ( 1 );

}

bool tests::jobs_until ( const stock::atomic < int32_t >& value, int32_t wanted ) {

	int64_t deadline = os::clock_now ( ) + JOBS_PROOF_LIMIT;

	while ( value.load ( ) != wanted ) {

		if ( os::clock_now ( ) > deadline )
			return false;

		os::thread_yield ( );

	}

	return true;

}

void tests::jobs_hit ( void* given ) {

	static_cast < stock::atomic < int32_t >* > ( given )->add ( 1 );

}

void tests::jobs_tree_node ( void* given ) {

	jobs_tree* node = static_cast < jobs_tree* > ( given );

	if ( jobs::pool_here ( ) != node->on )
		node->wrong->add ( 1 );

	if ( node->depth == 0 ) {

		node->leaves->add ( 1 );

		return;

	}

	jobs_tree kids [ 2 ];
	jobs::counter done;

	for ( int32_t i = 0; i < 2; i++ ) {

		kids [ i ] = *node;
		kids [ i ].depth = node->depth - 1;
		node->on->add ( jobs_tree_node, &kids [ i ], &done );

	}

	node->on->wait ( done );

	if ( !done.done ( ) )
		node->wrong->add ( 1 );

}

void tests::jobs_spread_out ( void* given ) {

	jobs_spread* spread = static_cast < jobs_spread* > ( given );
	jobs::counter done;

	for ( int32_t i = 0; i < spread->children; i++ )
		spread->on->add ( jobs_hit, &spread->shared->hits [ spread->base + i ], &done );

	spread->on->wait ( done );

}

tests::jobs_outcome tests::jobs_workload ( jobs::pool* on, const stock::list < float >& data ) {

	int64_t count = data.count ( );
	int64_t grain = 1000;
	stock::list < float > out;
	stock::list < float > sums;
	stock::list < stock::list < int32_t > > kept;
	jobs_outcome outcome;

	out.resize ( static_cast < int32_t > ( count ) );
	sums.resize ( static_cast < int32_t > ( jobs::piece_count ( count, grain ) ) );
	kept.resize ( sums.count ( ) );

	auto body = [ & ] ( const jobs::piece& part ) {

		float sum = 0.0f;

		for ( int64_t i = part.begin; i < part.end; i++ ) {

			float value = data [ static_cast < int32_t > ( i ) ];
			float other = data [ static_cast < int32_t > ( ( i * 7 ) % count ) ];
			float made = value * value * 0.5f + other / ( 1.0f + ( value < 0.0f ? -value : value ) );

			out [ static_cast < int32_t > ( i ) ] = made;
			sum += made;

			if ( made > 400000.0f )
				kept [ static_cast < int32_t > ( part.index ) ].push ( static_cast < int32_t > ( i ) );

		}

		sums [ static_cast < int32_t > ( part.index ) ] = sum;

	};

	if ( on )
		jobs::parallel_for ( *on, count, grain, body );
	else
		for ( int64_t i = 0; i < sums.count ( ); i++ )
			body ( jobs::piece_at ( count, grain, i ) );

	float total = 0.0f;

	for ( float each : sums )
		total += each;

	outcome.values = stock::crc32 ( out.data ( ), count * static_cast < int64_t > ( sizeof ( float ) ) );
	outcome.sum = stock::crc32 ( &total, sizeof ( float ) );

	for ( const stock::list < int32_t >& each : kept ) {

		outcome.kept = stock::crc32 ( each.data ( ), each.count ( ) * static_cast < int64_t > ( sizeof ( int32_t ) ), outcome.kept );
		outcome.kept_count += each.count ( );

	}

	return outcome;

}

void tests::graph_fake_run ( void* given ) {

	graph_fake* fake = static_cast < graph_fake* > ( given );
	graph_fake_state& state = *fake->state;
	uint64_t seen = 0x51ED270B27A11D3Bull ^ static_cast < uint64_t > ( fake->index );

	for ( int32_t i = 0; i < fake->write_count; i++ )
		if ( state.writers [ fake->writes [ i ] ].add ( 1 ) != 1 || state.readers [ fake->writes [ i ] ].load ( ) != 0 )
			state.clashes.add ( 1 );

	for ( int32_t i = 0; i < fake->read_count; i++ ) {

		state.readers [ fake->reads [ i ] ].add ( 1 );

		if ( state.writers [ fake->reads [ i ] ].load ( ) != 0 )
			state.clashes.add ( 1 );

	}

	for ( int32_t i = 0; i < fake->read_count; i++ )
		seen = ( seen ^ static_cast < uint64_t > ( state.values [ fake->reads [ i ] ] ) ) * 0x100000001B3ull;

	for ( int32_t i = 0; i < fake->write_count; i++ )
		seen = ( seen ^ static_cast < uint64_t > ( state.values [ fake->writes [ i ] ] ) ) * 0x100000001B3ull;

	for ( int32_t spin = 0; spin < 200; spin++ )
		stock::cpu_rest ( );

	for ( int32_t i = 0; i < fake->write_count; i++ ) {

		int64_t& value = state.values [ fake->writes [ i ] ];

		value = value * 31 + fake->index + static_cast < int64_t > ( seen & 0xFFFF );

	}

	fake->seen = seen;

	for ( int32_t i = 0; i < fake->read_count; i++ )
		state.readers [ fake->reads [ i ] ].subtract ( 1 );

	for ( int32_t i = 0; i < fake->write_count; i++ )
		state.writers [ fake->writes [ i ] ].subtract ( 1 );

}

void tests::graph_fakes_make ( stock::list < graph_fake >& fakes, graph_fake_state& state, uint64_t seed ) {

	fakes.clear ( );

	for ( int32_t i = 0; i < JOBS_PROOF_TASKS; i++ ) {

		graph_fake& fake = fakes.emplace ( );

		fake.state = &state;
		fake.index = i;
		fake.read_count = static_cast < int32_t > ( jobs::pool_random ( seed ) % 4 );
		fake.write_count = static_cast < int32_t > ( jobs::pool_random ( seed ) % 3 );

		if ( fake.read_count > 3 )
			fake.read_count = 3;

		for ( int32_t k = 0; k < fake.read_count; k++ )
			fake.reads [ k ] = static_cast < uint32_t > ( jobs::pool_random ( seed ) % JOBS_PROOF_RESOURCES );

		for ( int32_t k = 0; k < fake.write_count; k++ )
			fake.writes [ k ] = static_cast < uint32_t > ( jobs::pool_random ( seed ) % JOBS_PROOF_RESOURCES );

		if ( fake.write_count == 2 && fake.writes [ 0 ] == fake.writes [ 1 ] )
			fake.write_count = 1;

		int32_t kept = 0;

		for ( int32_t k = 0; k < fake.read_count; k++ ) {

			bool also_written = false;
			bool twice = false;

			for ( int32_t w = 0; w < fake.write_count; w++ )
				also_written = also_written || fake.writes [ w ] == fake.reads [ k ];

			for ( int32_t r = 0; r < kept; r++ )
				twice = twice || fake.reads [ r ] == fake.reads [ k ];

			if ( !also_written && !twice )
				fake.reads [ kept++ ] = fake.reads [ k ];

		}

		fake.read_count = kept;

	}

}

void tests::jobs_queue_pops_newest_and_steals_oldest ( check& report ) {

	jobs::queue line;
	jobs::job work;
	bool pushed = true;

	report.expect ( line.make ( 8 ), "a queue is made" );
	report.expect ( !line.pop ( work ) && !line.steal ( work ), "an empty queue gives nothing" );

	for ( int64_t i = 1; i <= 8; i++ ) {

		work.given = reinterpret_cast < void* > ( i );
		pushed = line.push ( work ) && pushed;

	}

	report.expect ( pushed, "a queue takes as many jobs as its room" );
	work.given = reinterpret_cast < void* > ( 9ll );
	report.expect ( !line.push ( work ), "a full queue refuses a job" );
	report.expect ( line.pop ( work ) && work.given == reinterpret_cast < void* > ( 8ll ), "the owner pops the newest job" );
	report.expect ( line.steal ( work ) && work.given == reinterpret_cast < void* > ( 1ll ), "a thief steals the oldest job" );
	report.same ( line.waiting ( ), 6, "six are left" );

	int32_t popped = 0;

	while ( line.pop ( work ) )
		popped++;

	report.same ( popped, 6, "the rest pop out" );
	report.expect ( !line.pop ( work ) && !line.steal ( work ) && line.waiting ( ) == 0, "and the queue is empty again" );

	for ( int64_t round = 0; round < 40; round++ ) {

		work.given = reinterpret_cast < void* > ( round );
		line.push ( work );
		line.steal ( work );

	}

	report.expect ( work.given == reinterpret_cast < void* > ( 39ll ) && line.waiting ( ) == 0, "the queue wraps around its room" );
	line.drop ( );

}

void tests::jobs_queue_hands_each_job_out_once_while_stolen_from ( check& report ) {

	jobs::queue line;
	jobs_shared shared;
	os::thread thieves [ JOBS_PROOF_THREADS ];
	jobs_hand hands [ JOBS_PROOF_THREADS ];
	int64_t amount = 100000;
	bool started = true;

	line.make ( 64 );
	shared.line = &line;
	shared.hits.resize ( static_cast < int32_t > ( amount ) );

	for ( int32_t i = 1; i < JOBS_PROOF_THREADS; i++ ) {

		hands [ i ].shared = &shared;
		started = thieves [ i ].start ( [ ] ( void* given ) {

			jobs_shared& shared = *static_cast < jobs_hand* > ( given )->shared;
			jobs::job work;

			shared.ready.add ( 1 );

			while ( shared.closed.load ( ) == 0 || shared.line->waiting ( ) > 0 ) {

				if ( shared.line->steal ( work ) )
					shared.hits [ static_cast < int32_t > ( reinterpret_cast < int64_t > ( work.given ) ) ].add ( 1 );
				else
					stock::cpu_rest ( );

			}

		}, &hands [ i ] ) && started;

	}

	report.expect ( started, "seven thieves start" );
	jobs_until ( shared.ready, JOBS_PROOF_THREADS - 1 );

	jobs::job work;

	for ( int64_t i = 0; i < amount; i++ ) {

		work.given = reinterpret_cast < void* > ( i );

		while ( !line.push ( work ) ) {

			jobs::job back;

			if ( line.pop ( back ) )
				shared.hits [ static_cast < int32_t > ( reinterpret_cast < int64_t > ( back.given ) ) ].add ( 1 );

		}

		if ( i % 3 == 0 && line.pop ( work ) )
			shared.hits [ static_cast < int32_t > ( reinterpret_cast < int64_t > ( work.given ) ) ].add ( 1 );

	}

	while ( line.pop ( work ) )
		shared.hits [ static_cast < int32_t > ( reinterpret_cast < int64_t > ( work.given ) ) ].add ( 1 );

	shared.closed.store ( 1 );

	bool joined = true;

	for ( int32_t i = 1; i < JOBS_PROOF_THREADS; i++ )
		joined = thieves [ i ].join ( JOBS_PROOF_LIMIT ) && joined;

	report.expect ( joined, "the thieves end in time" );

	int32_t once = 0;

	for ( int32_t i = 0; i < amount; i++ )
		once += shared.hits [ i ].load ( ) == 1 ? 1 : 0;

	report.same ( once, amount, "every job was handed out exactly once" );
	line.drop ( );

}

void tests::jobs_pool_runs_every_job_once_at_any_size ( check& report ) {

	const int32_t sizes [ 5 ] = { 1, 2, 3, 8, 16 };
	int32_t amount = 20000;

	for ( int32_t size : sizes ) {

		jobs::pool on;
		jobs_shared shared;
		jobs::counter done;

		shared.hits.resize ( amount );
		report.expect ( on.start ( size ), "a pool starts" );
		report.same ( on.size ( ), size, "with the size asked for" );
		report.expect ( jobs::pool_here ( ) == &on, "the starting thread is part of the pool" );
		report.expect ( !on.start ( size ), "a running pool cannot be started again" );

		for ( int32_t i = 0; i < amount; i++ )
			on.add ( jobs_hit, &shared.hits [ i ], &done );

		jobs_finish ( on, done );

		int32_t once = 0;

		for ( int32_t i = 0; i < amount; i++ )
			once += shared.hits [ i ].load ( ) == 1 ? 1 : 0;

		report.same ( once, amount, "every job ran exactly once" );
		report.expect ( done.done ( ) && on.pending.load ( ) == 0, "the counter and the pool are both empty after the wait" );
		on.stop ( );
		report.expect ( !on.running ( ) && jobs::pool_here ( ) == nullptr, "a stopped pool lets go of the thread" );

	}

	jobs::pool plain;

	report.expect ( plain.start ( ), "a pool starts with the default size" );
	report.same ( plain.size ( ), jobs::pool_default_size ( ), "one worker per logical processor, the caller included" );
	report.same ( jobs::pool_default_size ( ), os::processor_count ( ) < POOL_MOST ? os::processor_count ( ) : POOL_MOST, "the default follows the processor count" );
	plain.stop ( );
	plain.stop ( );
	report.expect ( !plain.running ( ), "stopping twice is harmless" );

	jobs::pool first;
	jobs::pool second;
	jobs::pool third;

	report.expect ( first.start ( 2 ) && second.start ( 2 ) && third.start ( 2 ) && jobs::pool_here ( ) == &third, "the last pool started is the one a thread works in" );
	first.stop ( );
	report.expect ( jobs::pool_here ( ) == &third, "stopping an earlier one leaves it there" );
	third.stop ( );
	report.expect ( jobs::pool_here ( ) == &second, "and it goes back past the one that stopped" );
	second.stop ( );
	report.expect ( jobs::pool_here ( ) == nullptr, "to none" );

}

void tests::jobs_start_jobs_and_wait_inside_jobs ( check& report ) {

	const int32_t sizes [ 3 ] = { 1, 4, 16 };

	for ( int32_t size : sizes ) {

		jobs::pool on;
		stock::atomic < int64_t > leaves;
		stock::atomic < int32_t > wrong;
		jobs_tree root;
		jobs::counter done;

		on.start ( size );
		root.on = &on;
		root.leaves = &leaves;
		root.wrong = &wrong;
		root.depth = 12;
		on.add ( jobs_tree_node, &root, &done );
		jobs_finish ( on, done );
		report.same ( leaves.load ( ), 4096, "a tree of jobs that start jobs reaches every leaf" );
		report.same ( wrong.load ( ), 0, "every job sees its pool and every inner wait ends with its counter done" );
		on.stop ( );

	}

}

void tests::jobs_come_from_threads_outside_the_pool ( check& report ) {

	const int32_t sizes [ 2 ] = { 1, 3 };

	for ( int32_t size : sizes ) {

		jobs::pool on;
		jobs_shared shared;
		os::thread makers [ 4 ];
		jobs_hand hands [ 4 ];
		bool started = true;

		on.start ( size );
		shared.on = &on;
		shared.hits.resize ( 8000 );

		for ( int32_t i = 0; i < 4; i++ ) {

			hands [ i ].shared = &shared;
			hands [ i ].from = i * 2000;
			hands [ i ].amount = 2000;
			started = makers [ i ].start ( [ ] ( void* given ) {

				jobs_hand& hand = *static_cast < jobs_hand* > ( given );
				jobs_shared& shared = *hand.shared;
				jobs::counter done;

				if ( jobs::pool_here ( ) != nullptr )
					shared.wrong.add ( 1 );

				for ( int64_t i = 0; i < hand.amount; i++ )
					shared.on->add ( jobs_hit, &shared.hits [ static_cast < int32_t > ( hand.from + i ) ], &done );

				if ( !shared.on->wait ( done, JOBS_PROOF_LIMIT ) )
					shared.wrong.add ( 1 );

			}, &hands [ i ] ) && started;

		}

		report.expect ( started, "four outside threads start" );

		bool joined = true;

		for ( int32_t i = 0; i < 4; i++ )
			joined = makers [ i ].join ( JOBS_PROOF_LIMIT ) && joined;

		report.expect ( joined, "they end in time" );
		on.stop ( );

		int32_t once = 0;

		for ( int32_t i = 0; i < 8000; i++ )
			once += shared.hits [ i ].load ( ) == 1 ? 1 : 0;

		report.same ( once, 8000, "every job from outside ran exactly once" );
		report.same ( shared.wrong.load ( ), 0, "outside threads are not workers and their waits end" );

	}

	jobs::pool on;
	jobs_shared shared;
	os::thread maker;
	jobs_hand hand;

	on.start ( 1 );
	shared.on = &on;
	shared.hits.resize ( 500 );
	hand.shared = &shared;
	maker.start ( [ ] ( void* given ) {

		jobs_shared& shared = *static_cast < jobs_hand* > ( given )->shared;

		for ( int32_t i = 0; i < 500; i++ )
			shared.on->add ( jobs_hit, &shared.hits [ i ] );

		shared.closed.store ( 1 );

	}, &hand );
	report.expect ( maker.join ( JOBS_PROOF_LIMIT ), "an outside thread adds jobs to a pool with no worker threads" );
	on.stop ( );

	int32_t once = 0;

	for ( int32_t i = 0; i < 500; i++ )
		once += shared.hits [ i ].load ( ) == 1 ? 1 : 0;

	report.same ( once, 500, "stopping runs every job still waiting, on the stopping thread" );

}

void tests::jobs_workers_sleep_when_idle_and_wake_promptly ( check& report ) {

	jobs::pool on;
	jobs_shared shared;
	int64_t slowest = 0;
	bool woke = true;

	on.start ( 4 );
	report.expect ( jobs_until ( on.sleepers, 3 ), "idle workers go to sleep" );
	os::clock_rest ( 20000000 );
	report.same ( on.sleepers.load ( ), 3, "and stay asleep while there is nothing to do" );

	for ( int32_t round = 0; round < 20; round++ ) {

		jobs_until ( on.sleepers, 3 );
		shared.stamp.store ( 0 );

		int64_t began = os::clock_now ( );

		on.add ( [ ] ( void* given ) {

			static_cast < jobs_shared* > ( given )->stamp.store ( os::clock_now ( ) );

		}, &shared );

		int64_t deadline = began + 1000000000;

		while ( shared.stamp.load ( ) == 0 && os::clock_now ( ) < deadline )
			stock::cpu_rest ( );

		int64_t taken = shared.stamp.load ( ) - began;

		woke = woke && shared.stamp.load ( ) != 0;
		slowest = taken > slowest ? taken : slowest;

	}

	report.expect ( woke, "a sleeping worker wakes for a new job without the caller helping" );
	report.expect ( slowest < 100000000, "it wakes within 100 ms every time" );
	on.stop ( );

}

void tests::jobs_pools_start_and_stop_again_and_again ( check& report ) {

	jobs_shared shared;
	bool started = true;

	shared.hits.resize ( 1 );

	for ( int32_t round = 0; round < 40; round++ ) {

		jobs::pool on;

		started = on.start ( 1 + round % 8 ) && started;

		for ( int32_t i = 0; i < 100; i++ )
			on.add ( jobs_hit, &shared.hits [ 0 ] );

		on.stop ( );

	}

	report.expect ( started, "forty pools start" );
	report.same ( shared.hits [ 0 ].load ( ), 4000, "stopping never drops a job that was added" );

	jobs::pool again;

	for ( int32_t round = 0; round < 20; round++ ) {

		again.start ( 3 );
		again.add ( jobs_hit, &shared.hits [ 0 ] );
		again.stop ( );

	}

	report.same ( shared.hits [ 0 ].load ( ), 4020, "one pool object starts and stops twenty times" );

}

void tests::jobs_survive_many_producers_and_stealers ( check& report ) {

	jobs::pool on;
	jobs_shared shared;
	stock::list < jobs_spread > spreads;
	int32_t roots = 32;
	int32_t children = 128;

	on.start ( 16 );
	shared.hits.resize ( roots * children + 6000 );
	spreads.resize ( roots + 1 );

	for ( int32_t round = 0; round < 8; round++ ) {

		jobs::counter done;

		for ( int32_t i = 0; i < roots; i++ ) {

			spreads [ i ].on = &on;
			spreads [ i ].shared = &shared;
			spreads [ i ].children = children;
			spreads [ i ].base = i * children;
			on.add ( jobs_spread_out, &spreads [ i ], &done );

		}

		spreads [ roots ].on = &on;
		spreads [ roots ].shared = &shared;
		spreads [ roots ].children = 6000;
		spreads [ roots ].base = roots * children;
		on.add ( jobs_spread_out, &spreads [ roots ], &done );
		jobs_finish ( on, done );

	}

	int32_t right = 0;

	for ( int32_t i = 0; i < shared.hits.count ( ); i++ )
		right += shared.hits [ i ].load ( ) == 8 ? 1 : 0;

	report.same ( right, shared.hits.count ( ), "every job of eight rounds of nested producers ran once per round" );
	report.same ( on.pending.load ( ), 0, "nothing is left waiting" );
	on.stop ( );

}

void tests::parallel_for_covers_every_index_once ( check& report ) {

	const int64_t cases [ 8 ] [ 2 ] = { { 0, 8 }, { 1, 8 }, { 7, 8 }, { 8, 8 }, { 9, 8 }, { 1000, 1 }, { 1000, 0 }, { 100003, 64 } };
	jobs::pool on;
	bool covered = true;
	bool shaped = true;

	on.start ( 4 );

	for ( const int64_t* each : cases ) {

		jobs_shared shared;
		stock::list < stock::atomic < int32_t > > pieces;
		int64_t count = each [ 0 ];
		int64_t grain = each [ 1 ] > 0 ? each [ 1 ] : 1;
		int64_t expected = jobs::piece_count ( count, each [ 1 ] );

		shared.hits.resize ( static_cast < int32_t > ( count ) );
		pieces.resize ( static_cast < int32_t > ( expected ) );
		jobs::parallel_for ( on, count, each [ 1 ], [ & ] ( const jobs::piece& part ) {

			if ( part.index < 0 || part.index >= expected || part.begin != part.index * grain || part.end > count || part.end <= part.begin || ( part.end - part.begin != grain && part.end != count ) )
				shared.wrong.add ( 1 );
			else
				pieces [ static_cast < int32_t > ( part.index ) ].add ( 1 );

			for ( int64_t i = part.begin; i < part.end && i < count; i++ )
				shared.hits [ static_cast < int32_t > ( i ) ].add ( 1 );

		} );

		for ( int32_t i = 0; i < count; i++ )
			covered = covered && shared.hits [ i ].load ( ) == 1;

		for ( int32_t i = 0; i < expected; i++ )
			shaped = shaped && pieces [ i ].load ( ) == 1;

		shaped = shaped && shared.wrong.load ( ) == 0;

	}

	report.expect ( covered, "every index is visited exactly once, for empty, short, uneven and grainless ranges" );
	report.expect ( shaped, "pieces are cut by the grain alone and each runs once" );
	report.same ( jobs::piece_count ( 0, 8 ), 0, "nothing has no pieces" );
	report.same ( jobs::piece_count ( 17, 8 ), 3, "a partial piece counts" );
	report.same ( jobs::piece_at ( 17, 8, 2 ).end, 17, "the last piece ends at the count" );

	int64_t summed = jobs::parallel_reduce ( on, 100000, 777, 0ll, [ ] ( const jobs::piece& part ) {

		int64_t sum = 0;

		for ( int64_t i = part.begin; i < part.end; i++ )
			sum += i;

		return sum;

	}, [ ] ( int64_t a, int64_t b ) {

		return a + b;

	} );

	report.same ( summed, 4999950000ll, "a reduction adds every piece" );
	on.stop ( );

}

void tests::parallel_results_are_identical_for_any_worker_count ( check& report ) {

	const int32_t sizes [ 5 ] = { 1, 2, 3, 8, 16 };
	stock::list < float > data;
	uint64_t seed = 0x2545F4914F6CDD1Dull;

	data.resize ( 200000 );

	for ( float& each : data )
		each = static_cast < float > ( static_cast < int32_t > ( jobs::pool_random ( seed ) & 0xFFFFFF ) - 0x800000 ) / 8192.0f;

	jobs_outcome alone = jobs_workload ( nullptr, data );
	bool values = true;
	bool sums = true;
	bool kept = true;

	for ( int32_t size : sizes ) {

		jobs::pool on;

		on.start ( size );

		for ( int32_t round = 0; round < 3; round++ ) {

			jobs_outcome got = jobs_workload ( &on, data );

			values = values && got.values == alone.values;
			sums = sums && got.sum == alone.sum;
			kept = kept && got.kept == alone.kept && got.kept_count == alone.kept_count;

		}

		on.stop ( );

	}

	report.expect ( alone.kept_count > 0, "the workload keeps some items" );
	report.expect ( values, "every output value has the same bits with 1, 2, 3, 8 and 16 workers" );
	report.expect ( sums, "the float sum merged in piece order has the same bits" );
	report.expect ( kept, "lists gathered per piece come out in the same order" );

}

void tests::graph_orders_conflicting_tasks_as_declared ( check& report ) {

	const int32_t sizes [ 5 ] = { 1, 2, 3, 8, 16 };
	graph_fake_state alone;
	stock::list < graph_fake > fakes;
	stock::list < uint64_t > expected;

	graph_fakes_make ( fakes, alone, 0x0123456789ABCDEFull );

	for ( graph_fake& fake : fakes ) {

		graph_fake_run ( &fake );
		expected.push ( fake.seen );

	}

	bool linked = true;
	jobs::graph plan;

	for ( graph_fake& fake : fakes )
		plan.add ( graph_fake_run, &fake, fake.reads, fake.read_count, fake.writes, fake.write_count );

	plan.build ( );

	for ( int32_t a = 0; a < fakes.count ( ); a++ ) {

		for ( int32_t b = a + 1; b < fakes.count ( ); b++ ) {

			bool clash = false;

			for ( int32_t w = 0; w < fakes [ a ].write_count; w++ ) {

				for ( int32_t k = 0; k < fakes [ b ].read_count; k++ )
					clash = clash || fakes [ a ].writes [ w ] == fakes [ b ].reads [ k ];

				for ( int32_t k = 0; k < fakes [ b ].write_count; k++ )
					clash = clash || fakes [ a ].writes [ w ] == fakes [ b ].writes [ k ];

			}

			for ( int32_t r = 0; r < fakes [ a ].read_count; r++ )
				for ( int32_t k = 0; k < fakes [ b ].write_count; k++ )
					clash = clash || fakes [ a ].reads [ r ] == fakes [ b ].writes [ k ];

			if ( clash )
				linked = linked && plan.before ( a, b );

		}

	}

	report.expect ( linked, "every pair of conflicting tasks is ordered as declared" );
	report.expect ( plan.edges ( ) > 0 && plan.edges ( ) < JOBS_PROOF_TASKS * JOBS_PROOF_TASKS / 2, "the graph has edges but is not a chain" );

	bool same = true;
	int32_t clashes = 0;

	for ( int32_t size : sizes ) {

		jobs::pool on;

		on.start ( size );

		for ( int32_t round = 0; round < 10; round++ ) {

			graph_fake_state state;

			for ( graph_fake& fake : fakes ) {

				fake.state = &state;
				fake.seen = 0;

			}

			if ( !plan.run ( on, JOBS_PROOF_LIMIT ) ) {

				jobs::counter never;

				never.left.store ( 1 );
				jobs_finish ( on, never );

			}

			for ( int32_t i = 0; i < fakes.count ( ); i++ )
				same = same && fakes [ i ].seen == expected [ i ];

			for ( int32_t i = 0; i < JOBS_PROOF_RESOURCES; i++ )
				same = same && state.values [ i ] == alone.values [ i ];

			clashes += state.clashes.load ( );

		}

		on.stop ( );

	}

	report.same ( clashes, 0, "a writer never runs beside another user of its resource" );
	report.expect ( same, "every task sees what it sees in declared order, with 1, 2, 3, 8 and 16 workers" );

}

void tests::graph_runs_tasks_that_do_not_conflict_together ( check& report ) {

	jobs::pool on;
	jobs::graph plan;
	graph_fake_state state;
	uint32_t shared = 3;
	uint32_t other = 5;

	on.start ( 4 );

	jobs::job_entry reader = [ ] ( void* given ) {

		graph_fake_state& state = *static_cast < graph_fake_state* > ( given );

		state.inside.add ( 1 );

		if ( jobs_until ( state.inside, 4 ) )
			state.together.add ( 1 );

	};

	for ( int32_t i = 0; i < 4; i++ )
		plan.add ( reader, &state, &shared, 1, i == 3 ? &other : nullptr, i == 3 ? 1 : 0 );

	plan.add ( [ ] ( void* given ) {

		graph_fake_state& state = *static_cast < graph_fake_state* > ( given );

		state.checked = state.together.load ( ) == 4;

	}, &state, nullptr, 0, &shared, 1 );
	plan.build ( );
	report.same ( plan.edges ( ), 4, "four readers share a resource with no edges between them, then one writer follows all four" );
	state.checked = false;

	if ( !plan.run ( on, JOBS_PROOF_LIMIT ) ) {

		jobs::counter never;

		never.left.store ( 1 );
		jobs_finish ( on, never );

	}

	report.same ( state.together.load ( ), 4, "the four readers ran at the same time" );
	report.expect ( state.checked, "the writer ran after all of them" );
	plan.clear ( );
	report.expect ( plan.run ( on ), "an empty graph runs at once" );
	on.stop ( );

}

void tests::gang_finishes_each_stage_before_the_next ( check& report ) {

	const int32_t sizes [ 4 ] = { 0, 1, 4, 16 };
	const int32_t wide = 24;
	uint32_t ends [ 4 ] = { };
	bool numbered = true;

	for ( int32_t s = 0; s < 4; s++ ) {

		jobs::pool on;
		jobs::gang team;
		stock::list < uint32_t > rows [ 2 ];
		stock::atomic < int32_t > wrong;

		if ( sizes [ s ] > 0 )
			on.start ( sizes [ s ] );

		for ( int32_t stage = 0; stage < 300; stage++ )
			jobs::gang_add ( team, wide, 1 );

		rows [ 0 ].fill ( wide, 1 );
		rows [ 1 ].fill ( wide, 0 );
		jobs::gang_run ( team, &on, [ & ] ( int32_t stage, int32_t block, int32_t who ) {

			const stock::list < uint32_t >& from = rows [ stage & 1 ];

			if ( who < 0 || who >= GANG_MOST )
				wrong.add ( 1 );

			rows [ 1 - ( stage & 1 ) ] [ block ] = from [ block ] * 31u + from [ ( block + 1 ) % wide ] + static_cast < uint32_t > ( stage );

		} );
		on.stop ( );
		numbered = numbered && wrong.load ( ) == 0;
		ends [ s ] = stock::crc32 ( rows [ 0 ].data ( ), wide * 4 );

	}

	report.expect ( ends [ 0 ] == ends [ 1 ] && ends [ 0 ] == ends [ 2 ] && ends [ 0 ] == ends [ 3 ], "300 stages that each read what the one before wrote end the same with no pool and with 1, 4 and 16 workers" );
	report.expect ( numbered, "and every worker has a number below the most a gang takes" );

}

void tests::jobs_tests ( suite& into ) {

	into.add ( "jobs_queue_pops_newest_and_steals_oldest", jobs_queue_pops_newest_and_steals_oldest );
	into.add ( "jobs_queue_hands_each_job_out_once_while_stolen_from", jobs_queue_hands_each_job_out_once_while_stolen_from );
	into.add ( "jobs_pool_runs_every_job_once_at_any_size", jobs_pool_runs_every_job_once_at_any_size );
	into.add ( "jobs_start_jobs_and_wait_inside_jobs", jobs_start_jobs_and_wait_inside_jobs );
	into.add ( "jobs_come_from_threads_outside_the_pool", jobs_come_from_threads_outside_the_pool );
	into.add ( "jobs_workers_sleep_when_idle_and_wake_promptly", jobs_workers_sleep_when_idle_and_wake_promptly );
	into.add ( "jobs_pools_start_and_stop_again_and_again", jobs_pools_start_and_stop_again_and_again );
	into.add ( "jobs_survive_many_producers_and_stealers", jobs_survive_many_producers_and_stealers );
	into.add ( "parallel_for_covers_every_index_once", parallel_for_covers_every_index_once );
	into.add ( "parallel_results_are_identical_for_any_worker_count", parallel_results_are_identical_for_any_worker_count );
	into.add ( "gang_finishes_each_stage_before_the_next", gang_finishes_each_stage_before_the_next );
	into.add ( "graph_orders_conflicting_tasks_as_declared", graph_orders_conflicting_tasks_as_declared );
	into.add ( "graph_runs_tasks_that_do_not_conflict_together", graph_runs_tasks_that_do_not_conflict_together );

}