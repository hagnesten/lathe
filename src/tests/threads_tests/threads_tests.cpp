#include "tests/threads_tests/threads_tests.h"
#include "os/threading/address_wait/address_wait.h"
#include "os/time/clock/clock.h"
#include "os/process/control/control.h"
#include "os/process/library/library.h"
#include "stock/essentials/basics/basics.h"

constinit stock::atomic < tests::threads_crew* > tests::threads_hooked;

bool tests::threads_crew::start ( int32_t amount, os::thread_entry entry, const os::thread_settings& how ) {

	bool fine = true;

	count = amount;

	for ( int32_t i = 0; i < amount; i++ ) {

		slots [ i ].shared = &shared;
		slots [ i ].number = i;
		fine = threads [ i ].start ( entry, &slots [ i ], how ) && fine;

	}

	return fine;

}

bool tests::threads_crew::join ( check& report ) {

	bool fine = true;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( threads [ i ].join ( THREADS_PROOF_LIMIT ) )
			continue;

		threads [ i ].forget ( );
		fine = false;

	}

	return report.expect ( fine, "every thread ended in time" );

}

bool tests::threads_until ( const stock::atomic < int32_t >& value, int32_t wanted ) {

	int64_t deadline = os::clock_now ( ) + THREADS_PROOF_LIMIT;

	while ( value.load ( ) != wanted ) {

		if ( os::clock_now ( ) > deadline )
			return false;

		os::thread_yield ( );

	}

	return true;

}

void tests::threads_count_an_end ( os::thread_block& block ) {

	threads_crew* crew = threads_hooked.load ( );

	if ( !crew || block.id == 0 )
		return;

	for ( int32_t i = 0; i < crew->count; i++ ) {

		if ( crew->slots [ i ].id != block.id )
			continue;

		crew->slots [ i ].ended.add ( 1 );
		crew->slots [ i ].kept = block.ending;

	}

}

void tests::threads_start_run_and_join ( check& report ) {

	threads_crew crew;
	uint32_t here = os::thread_id ( );

	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );

		slot->id = os::thread_id ( );
		slot->ran = slot->number + 100;
		slot->shared->inside.add ( 1 );
		slot->shared->gate.wait ( THREADS_PROOF_LIMIT );

	} ), "eight threads start" );
	report.expect ( threads_until ( crew.shared.inside, 8 ), "all eight run at once" );
	report.expect ( crew.threads [ 0 ].started ( ), "a running thread counts as started" );
	report.expect ( !crew.threads [ 0 ].start ( [ ] ( void* given ) {

	}, nullptr ), "a thread that is running cannot be started again" );
	report.expect ( !crew.threads [ 0 ].join ( 1000000 ), "joining a thread that is still waiting times out" );
	crew.shared.gate.set ( );

	if ( !crew.join ( report ) )
		return;

	bool ran = true;
	bool told = true;
	bool apart = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		ran = ran && crew.slots [ i ].ran == i + 100;
		told = told && crew.slots [ i ].id != 0 && crew.slots [ i ].id == crew.threads [ i ].id && crew.slots [ i ].id != here;

		for ( int32_t k = 0; k < i; k++ )
			apart = apart && crew.slots [ i ].id != crew.slots [ k ].id;

	}

	report.expect ( ran, "every thread got its own pointer" );
	report.expect ( told, "a thread reads the id its starter was given" );
	report.expect ( apart, "threads alive together have different ids" );
	report.expect ( !crew.threads [ 0 ].started ( ) && crew.threads [ 0 ].join ( ), "a joined thread can be joined again" );
	report.same ( os::thread_id ( ), here, "the caller keeps its id" );
	report.expect ( crew.threads [ 0 ].start ( [ ] ( void* given ) {

		static_cast < threads_slot* > ( given )->ran = 7;

	}, &crew.slots [ 0 ] ), "a joined thread object starts again" );
	crew.count = 1;

	if ( crew.join ( report ) )
		report.same ( crew.slots [ 0 ].ran, 7, "the second run happened" );

}

void tests::threads_carry_their_name_stack_priority_and_core ( check& report ) {

	threads_crew crew;
	threads_crew plain;
	os::thread_settings how;
	int32_t core = stock::min ( os::processor_count ( ), 64 ) - 1;

	how.name = "lathe proof \xC3\xA9";
	how.stack_size = 1048576;
	how.priority = os::thread_priority::HIGH;
	how.core = core;

	os::thread_entry look = [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );

		slot->name = os::thread_name ( );
		slot->stack = os::thread_stack_size ( );
		slot->stack_left = os::thread_stack_left ( );
		slot->priority = os::thread_priority_now ( );
		slot->core = os::thread_core ( );
		os::thread_priority_set ( os::thread_priority::LOWEST );
		slot->lowered = os::thread_priority_now ( );

	};

	report.expect ( crew.start ( 1, look, how ), "a thread starts with settings" );
	report.expect ( plain.start ( 1, look ), "a thread starts without settings" );

	if ( !crew.join ( report ) || !plain.join ( report ) )
		return;

	report.same ( crew.slots [ 0 ].name, "lathe proof \xC3\xA9", "the name is the one a debugger shows" );
	report.expect ( crew.slots [ 0 ].stack >= 1048576 && crew.slots [ 0 ].stack <= 2097152, "the stack is the size asked for" );
	report.expect ( crew.slots [ 0 ].stack_left > 900000 && crew.slots [ 0 ].stack_left <= crew.slots [ 0 ].stack, "nearly all of the stack is free at the start" );
	report.same ( static_cast < int32_t > ( crew.slots [ 0 ].priority ), static_cast < int32_t > ( os::thread_priority::HIGH ), "the priority is set before the entry runs" );
	report.same ( crew.slots [ 0 ].core, core, "the thread runs on the core it is pinned to" );
	report.same ( static_cast < int32_t > ( crew.slots [ 0 ].lowered ), static_cast < int32_t > ( os::thread_priority::LOWEST ), "a thread can change its own priority" );
	report.same ( plain.slots [ 0 ].name, "lathe", "the default name" );
	report.expect ( plain.slots [ 0 ].stack > crew.slots [ 0 ].stack, "the default stack is the program's, larger than the one asked for" );
	report.same ( static_cast < int32_t > ( plain.slots [ 0 ].priority ), static_cast < int32_t > ( os::thread_priority::NORMAL ), "the default priority" );
	report.expect ( !os::thread_pin ( -1 ) && !os::thread_pin ( 64 ), "pinning to a core that cannot exist fails" );

}

void tests::threads_for_a_driver_use_the_c_library ( check& report ) {

	threads_crew crew;
	os::thread_settings how;

	how.name = "driver work";
	how.stack_size = 1048576;
	how.driver = true;
	report.expect ( crew.start ( 4, threads_take_blocks, how ), "four threads that may call the graphics driver start" );

	if ( !crew.join ( report ) )
		return;

	for ( int32_t i = 0; i < 4; i++ ) {

		const threads_slot& one = crew.slots [ i ];

		report.expect ( one.id != 0 && one.name == "driver work" && one.stack >= 1048576 && one.stack_left > 800000 && one.stack_left <= one.stack, "each has its number, its name and the stack asked for" );
		report.same ( one.ran, 1000, "and takes and gives back a thousand blocks of the library a driver uses" );

	}

}

void tests::threads_take_blocks ( void* given ) {

	threads_slot& slot = *static_cast < threads_slot* > ( given );
	void* library = nullptr;

#if defined ( __linux__ )

	library = os::library_open ( "libc.so.6" );

#endif

	void* ( *take ) ( uint64_t bytes ) = reinterpret_cast < void* ( * ) ( uint64_t ) > ( os::library_find ( library, "malloc" ) );
	void ( *give ) ( void* block ) = reinterpret_cast < void ( * ) ( void* ) > ( os::library_find ( library, "free" ) );

	slot.id = os::thread_id ( );
	slot.name = os::thread_name ( );
	slot.stack = os::thread_stack_size ( );
	slot.stack_left = os::thread_stack_left ( );

	for ( int32_t i = 0; i < 1000; i++ ) {

		void* block = take ? take ( static_cast < uint64_t > ( i ) * 7 + 1 ) : &slot;

		slot.ran += block ? 1 : 0;

		if ( give )
			give ( block );

	}

}

void tests::thread_blocks_are_separate_and_start_from_the_template ( check& report ) {

	threads_crew crew;
	os::thread_block& mine = os::thread_block_now ( );
	int32_t index = mine.index;
	void* scratch = mine.scratch;

	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );
		os::thread_block& block = os::thread_block_now ( );

		slot->block = &block;
		slot->fresh = block.index == -1 && block.scratch == nullptr && block.worker == nullptr && block.fiber == nullptr && !block.ending && block.id == os::thread_id ( );
		block.index = slot->number + 7;
		block.scratch = slot;
		slot->shared->inside.add ( 1 );
		slot->shared->gate.wait ( THREADS_PROOF_LIMIT );

		os::thread_block& again = os::thread_block_now ( );

		slot->kept = &again == slot->block && again.index == slot->number + 7 && again.scratch == slot;

	} ), "eight threads start" );
	report.expect ( threads_until ( crew.shared.inside, 8 ), "all eight hold their blocks at once" );
	crew.shared.gate.set ( );

	if ( !crew.join ( report ) )
		return;

	bool fresh = true;
	bool kept = true;
	bool apart = true;

	for ( int32_t i = 0; i < 8; i++ ) {

		fresh = fresh && crew.slots [ i ].fresh;
		kept = kept && crew.slots [ i ].kept;
		apart = apart && crew.slots [ i ].block != &mine;

		for ( int32_t k = 0; k < i; k++ )
			apart = apart && crew.slots [ i ].block != crew.slots [ k ].block;

	}

	report.expect ( fresh, "a new thread's block holds the starting values, not zeros and not another thread's" );
	report.expect ( kept, "what a thread writes in its block stays there" );
	report.expect ( apart, "every thread has its own block" );
	report.expect ( &os::thread_block_now ( ) == &mine && mine.index == index && mine.scratch == scratch, "other threads leave the caller's block alone" );

}

void tests::thread_end_hooks_run_once_for_each_thread ( check& report ) {

	threads_crew crew;
	threads_crew later;

	os::thread_entry wait = [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );

		slot->id = os::thread_id ( );
		slot->shared->inside.add ( 1 );
		slot->shared->gate.wait ( THREADS_PROOF_LIMIT );

	};

	report.expect ( os::thread_end_hook_add ( threads_count_an_end ), "a hook is added" );
	report.expect ( os::thread_end_hook_add ( threads_count_an_end ), "adding it again is fine" );
	crew.count = 6;
	threads_hooked.store ( &crew );
	report.expect ( crew.start ( 6, wait ), "six threads start" );
	report.expect ( threads_until ( crew.shared.inside, 6 ), "all six run at once" );

	int32_t early = 0;

	for ( int32_t i = 0; i < 6; i++ )
		early += crew.slots [ i ].ended.load ( );

	report.same ( early, 0, "no hook runs while the threads live" );
	crew.shared.gate.set ( );

	if ( crew.join ( report ) ) {

		bool once = true;
		bool marked = true;

		for ( int32_t i = 0; i < 6; i++ ) {

			once = once && crew.slots [ i ].ended.load ( ) == 1;
			marked = marked && crew.slots [ i ].kept;

		}

		report.expect ( once, "the hook ran once for each thread, before join returned" );
		report.expect ( marked, "the block is marked as ending when the hook sees it" );

	}

	os::thread_end_hook_remove ( threads_count_an_end );
	later.count = 2;
	threads_hooked.store ( &later );
	report.expect ( later.start ( 2, wait ), "two more threads start" );
	report.expect ( threads_until ( later.shared.inside, 2 ), "both run" );
	later.shared.gate.set ( );

	if ( later.join ( report ) )
		report.same ( later.slots [ 0 ].ended.load ( ) + later.slots [ 1 ].ended.load ( ), 0, "a removed hook no longer runs" );

	threads_hooked.store ( nullptr );

}

void tests::locks_keep_a_count_exact_under_contention ( check& report ) {

	threads_crew crew;

	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		for ( int32_t i = 0; i < 20000; i++ ) {

			os::lock_hold hold ( shared.guard );

			shared.plain++;
			shared.twin += 2;

		}

	} ), "eight threads start" );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.plain, 160000, "no increment is lost" );
	report.same ( crew.shared.twin, 320000, "both fields moved together" );

	os::thread_entry attempt = [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );

		slot->ran = slot->shared->guard.try_take ( ) ? 1 : 2;

		if ( slot->ran == 1 )
			slot->shared->guard.give ( );

	};

	crew.shared.guard.take ( );
	report.expect ( crew.start ( 1, attempt ), "a thread starts" );

	bool joined = crew.join ( report );

	crew.shared.guard.give ( );

	if ( !joined )
		return;

	report.same ( crew.slots [ 0 ].ran, 2, "a held lock cannot be taken by another thread" );
	report.expect ( crew.start ( 1, attempt ), "a thread starts" );

	if ( crew.join ( report ) )
		report.same ( crew.slots [ 0 ].ran, 1, "a free lock can be taken at once" );

}

void tests::shared_locks_let_readers_in_together_and_writers_alone ( check& report ) {

	threads_crew crew;

	report.expect ( crew.start ( 4, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );
		os::read_hold hold ( slot->shared->shared );

		slot->shared->inside.add ( 1 );
		slot->ran = threads_until ( slot->shared->inside, 4 ) ? 1 : 0;

	} ), "four readers start" );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.slots [ 0 ].ran + crew.slots [ 1 ].ran + crew.slots [ 2 ].ran + crew.slots [ 3 ].ran, 4, "four readers hold the lock at the same time" );
	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );
		threads_shared& shared = *slot->shared;

		for ( int32_t i = 0; i < 5000; i++ ) {

			if ( slot->number < 4 ) {

				os::write_hold hold ( shared.shared );

				shared.plain++;
				shared.twin = shared.plain * 3;

			} else {

				os::read_hold hold ( shared.shared );

				if ( shared.twin != shared.plain * 3 )
					shared.wrong.add ( 1 );

			}

		}

	} ), "four writers and four readers start" );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.plain, 20000, "no write is lost" );
	report.same ( crew.shared.wrong.load ( ), 0, "a reader never sees a write half done" );
	crew.shared.shared.take_shared ( );
	report.expect ( crew.start ( 1, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );

		if ( slot->shared->shared.try_take_shared ( ) ) {

			slot->ran += 1;
			slot->shared->shared.give_shared ( );

		}

		if ( slot->shared->shared.try_take ( ) ) {

			slot->ran += 10;
			slot->shared->shared.give ( );

		}

	} ), "a thread starts" );
	crew.slots [ 0 ].ran = 0;

	bool joined = crew.join ( report );

	crew.shared.shared.give_shared ( );

	if ( joined )
		report.same ( crew.slots [ 0 ].ran, 1, "beside a reader another reader gets in and a writer does not" );

}

void tests::signals_time_out_and_pass_a_queue_between_threads ( check& report ) {

	threads_crew crew;
	int64_t began = os::clock_now ( );
	int64_t deadline = os::wait_deadline ( 20000000 );
	int64_t left = 0;

	crew.shared.guard.take ( );

	while ( os::wait_left ( deadline, left ) )
		crew.shared.changed.wait ( crew.shared.guard, left );

	report.expect ( !crew.shared.changed.wait ( crew.shared.guard, 1000000 ) || !crew.shared.changed.wait ( crew.shared.guard, 1000000 ), "a wait that timed out says so" );
	crew.shared.guard.give ( );
	report.expect ( os::clock_now ( ) - began >= 20000000, "a wait with nobody waking it lasts its limit" );
	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_slot* slot = static_cast < threads_slot* > ( given );
		threads_shared& shared = *slot->shared;

		if ( slot->number < 4 ) {

			for ( int32_t i = 1; i <= 2500; i++ ) {

				os::lock_hold hold ( shared.guard );

				while ( shared.queue_used == THREADS_PROOF_QUEUE )
					shared.changed.wait ( shared.guard );

				shared.queued [ shared.queue_used++ ] = i;
				shared.changed.wake_all ( );

			}

			os::lock_hold hold ( shared.guard );

			if ( shared.done.add ( 1 ) == 4 ) {

				shared.closed = true;
				shared.changed.wake_all ( );

			}

			return;

		}

		for ( ;; ) {

			os::lock_hold hold ( shared.guard );

			while ( shared.queue_used == 0 && !shared.closed )
				shared.changed.wait ( shared.guard );

			if ( shared.queue_used == 0 )
				return;

			slot->sum += shared.queued [ --shared.queue_used ];
			slot->ran++;
			shared.changed.wake_all ( );

		}

	} ), "four producers and four consumers start" );

	if ( !crew.join ( report ) )
		return;

	int64_t sum = 0;
	int32_t taken = 0;

	for ( int32_t i = 4; i < 8; i++ ) {

		sum += crew.slots [ i ].sum;
		taken += crew.slots [ i ].ran;

	}

	report.same ( taken, 10000, "every queued item is taken once" );
	report.same ( sum, 4ll * 2500 * 2501 / 2, "the items arrive unchanged" );
	crew.shared.done.store ( 0 );
	report.expect ( crew.start ( 3, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;
		os::lock_hold hold ( shared.guard );

		shared.inside.add ( 1 );

		while ( shared.mode == 0 )
			shared.changed.wait ( shared.guard );

		shared.mode--;
		shared.done.add ( 1 );

	} ), "three waiters start" );
	report.expect ( threads_until ( crew.shared.inside, 3 ), "all three wait" );
	crew.shared.guard.take ( );
	crew.shared.mode = 1;
	crew.shared.changed.wake_one ( );
	crew.shared.guard.give ( );
	report.expect ( threads_until ( crew.shared.done, 1 ), "waking one lets a waiter through" );
	crew.shared.guard.take ( );
	crew.shared.mode = 2;
	crew.shared.changed.wake_all ( );
	crew.shared.guard.give ( );

	if ( crew.join ( report ) )
		report.same ( crew.shared.done.load ( ), 3, "waking all lets the rest through" );

}

void tests::semaphores_count_permits_and_release_sleepers ( check& report ) {

	threads_crew crew;
	os::semaphore alone;

	report.expect ( !alone.try_take ( ), "an empty semaphore gives nothing" );
	alone.give ( 3 );
	report.expect ( alone.try_take ( ) && alone.try_take ( ) && alone.try_take ( ) && !alone.try_take ( ), "three permits are three takes" );

	int64_t began = os::clock_now ( );

	report.expect ( !alone.take ( 5000000 ), "a take with a limit gives up" );
	report.expect ( os::clock_now ( ) - began >= 5000000, "and only after the limit" );
	alone.give ( );
	report.expect ( alone.take ( 0 ), "a take with no time still takes a permit that is there" );
	crew.shared.permits.give ( 2 );
	report.expect ( crew.start ( 8, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		for ( int32_t i = 0; i < 300; i++ ) {

			if ( !shared.permits.take ( THREADS_PROOF_LIMIT ) ) {

				shared.wrong.add ( 1 );

				return;

			}

			int32_t inside = shared.inside.add ( 1 );

			for ( int32_t most = shared.most.load ( ); inside > most; ) {

				if ( shared.most.swap_if ( most, inside ) )
					break;

			}

			os::thread_yield ( );
			shared.inside.subtract ( 1 );
			shared.permits.give ( );

		}

	} ), "eight threads share two permits" );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.wrong.load ( ), 0, "no take was lost" );
	report.expect ( crew.shared.most.load ( ) >= 1 && crew.shared.most.load ( ) <= 2, "never more holders than permits" );
	report.same ( crew.shared.permits.count.load ( ), 2, "the permits are all back" );
	report.expect ( crew.shared.permits.try_take ( ) && crew.shared.permits.try_take ( ), "and can be taken again" );
	report.expect ( crew.start ( 6, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		if ( shared.permits.take ( THREADS_PROOF_LIMIT ) )
			shared.done.add ( 1 );

	} ), "six takers start on an empty semaphore" );
	report.expect ( threads_until ( crew.shared.permits.sleepers, 6 ), "all six sleep" );
	report.same ( crew.shared.done.load ( ), 0, "nobody got a permit that was never given" );
	crew.shared.permits.give ( );
	crew.shared.permits.give ( );
	crew.shared.permits.give ( );
	report.expect ( threads_until ( crew.shared.done, 3 ), "three single gives release three sleepers" );
	crew.shared.permits.give ( 3 );

	if ( crew.join ( report ) )
		report.same ( crew.shared.done.load ( ), 6, "a give of three releases the rest" );

}

void tests::once_events_release_every_waiter_and_stay_set ( check& report ) {

	threads_crew crew;

	report.expect ( !crew.shared.gate.is_set ( ) && !crew.shared.gate.wait ( 0 ), "a new event is not set" );
	report.expect ( crew.start ( 6, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		if ( shared.gate.wait ( THREADS_PROOF_LIMIT ) )
			shared.done.add ( 1 );

	} ), "six waiters start" );
	report.expect ( threads_until ( crew.shared.gate.sleepers, 6 ), "all six sleep" );
	report.same ( crew.shared.done.load ( ), 0, "nobody passes an event that is not set" );
	crew.shared.gate.set ( );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.done.load ( ), 6, "one set releases every waiter" );
	report.expect ( crew.shared.gate.is_set ( ) && crew.shared.gate.wait ( 0 ) && crew.shared.gate.wait ( 0 ), "the event stays set for later waits" );
	crew.shared.gate.reset ( );

	int64_t began = os::clock_now ( );

	report.expect ( !crew.shared.gate.wait ( 5000000 ), "after a reset a wait with a limit gives up" );
	report.expect ( os::clock_now ( ) - began >= 5000000, "and only after the limit" );

}

void tests::auto_events_release_one_waiter_for_each_set ( check& report ) {

	threads_crew crew;

	crew.shared.step.set ( );
	crew.shared.step.set ( );
	report.expect ( crew.shared.step.wait ( 0 ) && !crew.shared.step.wait ( 0 ), "two sets with nobody waiting let one wait through" );
	report.expect ( crew.start ( 5, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		if ( shared.step.wait ( THREADS_PROOF_LIMIT ) )
			shared.done.add ( 1 );

	} ), "five waiters start" );
	report.expect ( threads_until ( crew.shared.step.sleepers, 5 ), "all five sleep" );

	bool one_each = true;

	for ( int32_t i = 1; i <= 5; i++ ) {

		crew.shared.step.set ( );
		one_each = threads_until ( crew.shared.done, i ) && one_each;
		one_each = threads_until ( crew.shared.step.sleepers, 5 - i ) && one_each;
		os::clock_rest ( 1000000 );
		one_each = crew.shared.done.load ( ) == i && one_each;

	}

	report.expect ( one_each, "each set releases exactly one waiter" );
	crew.join ( report );

	int64_t began = os::clock_now ( );

	report.expect ( !crew.shared.step.wait ( 5000000 ), "a wait with a limit gives up when nothing is set" );
	report.expect ( os::clock_now ( ) - began >= 5000000, "and only after the limit" );

}

void tests::address_waits_sleep_until_the_value_changes ( check& report ) {

	threads_crew crew;
	int64_t began = os::clock_now ( );

	crew.shared.word.store ( 5 );
	report.expect ( os::address_wait ( crew.shared.word, 4, THREADS_PROOF_LIMIT ), "a wait for a value that already changed returns at once" );
	report.expect ( os::clock_now ( ) - began < THREADS_PROOF_LIMIT / 2, "without using its limit" );

	int64_t deadline = os::wait_deadline ( 10000000 );
	int64_t left = 0;

	began = os::clock_now ( );

	while ( os::wait_left ( deadline, left ) )
		os::address_wait ( crew.shared.word, 5, left );

	report.expect ( os::clock_now ( ) - began >= 10000000, "a wait on a value that stays lasts its limit" );
	report.expect ( !os::address_wait ( crew.shared.word, 5, 1000000 ) || !os::address_wait ( crew.shared.word, 5, 1000000 ), "and says it timed out" );

	os::thread_entry sleep = [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;
		int64_t limit = os::wait_deadline ( THREADS_PROOF_LIMIT );
		int64_t left = 0;

		shared.inside.add ( 1 );

		while ( shared.word.load ( ) == 5 && os::wait_left ( limit, left ) )
			os::address_wait ( shared.word, 5, left );

		if ( shared.word.load ( ) != 5 )
			shared.done.add ( 1 );

	};

	report.expect ( crew.start ( 4, sleep ), "four sleepers start" );
	report.expect ( threads_until ( crew.shared.inside, 4 ), "all four reach the wait" );
	os::clock_rest ( 2000000 );
	report.same ( crew.shared.done.load ( ), 0, "nobody wakes while the value stays" );
	crew.shared.word.store ( 6 );
	os::address_wake_all ( crew.shared.word );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.done.load ( ), 4, "changing the value and waking all releases every sleeper" );
	crew.shared.word.store ( 5 );
	crew.shared.inside.store ( 0 );
	crew.shared.done.store ( 0 );
	report.expect ( crew.start ( 2, sleep ), "two sleepers start" );
	report.expect ( threads_until ( crew.shared.inside, 2 ), "both reach the wait" );
	os::clock_rest ( 2000000 );
	crew.shared.word.store ( 7 );
	os::address_wake_one ( crew.shared.word );
	report.expect ( threads_until ( crew.shared.done, 1 ) || crew.shared.done.load ( ) == 2, "waking one releases a sleeper" );
	os::address_wake_all ( crew.shared.word );

	if ( crew.join ( report ) )
		report.same ( crew.shared.done.load ( ), 2, "waking all releases the other" );

}

void tests::spins_keep_a_count_exact_and_give_the_core_away ( check& report ) {

	int32_t tries = 0;
	int32_t kept = 0;

	while ( kept <= SPIN_TRIES && !stock::spin_pause ( tries ) )
		kept++;

	report.same ( kept, SPIN_TRIES, "a waiting thread looks again this many times before it gives its core away" );
	report.expect ( stock::spin_pause ( tries ), "and gives it away on every try after that" );

	threads_crew crew;

	report.expect ( crew.start ( THREADS_PROOF_MOST, [ ] ( void* given ) {

		threads_shared& shared = *static_cast < threads_slot* > ( given )->shared;

		for ( int32_t i = 0; i < 2000; i++ ) {

			stock::spin_hold hold ( shared.brief );

			shared.plain++;

			if ( i % 500 == 0 )
				os::thread_yield ( );

		}

	} ), "sixteen threads start" );

	if ( !crew.join ( report ) )
		return;

	report.same ( crew.shared.plain, THREADS_PROOF_MOST * 2000, "no count is lost, although some give their core away while they hold the lock" );

}

void tests::threads_tests ( suite& into ) {

	into.add ( "threads_start_run_and_join", threads_start_run_and_join );
	into.add ( "threads_carry_their_name_stack_priority_and_core", threads_carry_their_name_stack_priority_and_core );
	into.add ( "threads_for_a_driver_use_the_c_library", threads_for_a_driver_use_the_c_library );
	into.add ( "thread_blocks_are_separate_and_start_from_the_template", thread_blocks_are_separate_and_start_from_the_template );
	into.add ( "thread_end_hooks_run_once_for_each_thread", thread_end_hooks_run_once_for_each_thread );
	into.add ( "locks_keep_a_count_exact_under_contention", locks_keep_a_count_exact_under_contention );
	into.add ( "shared_locks_let_readers_in_together_and_writers_alone", shared_locks_let_readers_in_together_and_writers_alone );
	into.add ( "signals_time_out_and_pass_a_queue_between_threads", signals_time_out_and_pass_a_queue_between_threads );
	into.add ( "semaphores_count_permits_and_release_sleepers", semaphores_count_permits_and_release_sleepers );
	into.add ( "once_events_release_every_waiter_and_stay_set", once_events_release_every_waiter_and_stay_set );
	into.add ( "auto_events_release_one_waiter_for_each_set", auto_events_release_one_waiter_for_each_set );
	into.add ( "address_waits_sleep_until_the_value_changes", address_waits_sleep_until_the_value_changes );
	into.add ( "spins_keep_a_count_exact_and_give_the_core_away", spins_keep_a_count_exact_and_give_the_core_away );

}