# Jobs

`src/jobs` runs work on every core. It is built on the thread pieces of the OS layer ([threads](threads.md)) and has no operating-system code of its own.

| Piece | Header |
| --- | --- |
| Work-stealing queue | `jobs/queue/queue.h` |
| Pool, jobs, counters | `jobs/pool/pool.h` |
| Parallel loops and reductions | `jobs/loops/loops.h` |
| Task graph with declared reads and writes | `jobs/graph/graph.h` |

## Pool

```cpp
jobs::pool on;
jobs::counter done;

on.start ( );
on.add ( entry, &state, &done );
on.wait ( done );
on.stop ( );
```

A pool has a number of workers. The thread that calls `start` is worker 0 and helps whenever it waits; the rest are threads the pool starts. The default size is one worker per logical processor, the caller included, at most `POOL_MOST` (64).

| Call | Does |
| --- | --- |
| `start ( total )` | Starts a pool of `total` workers (0 for the default). False if the pool is running already or a thread could not be started. |
| `stop ( )` | Runs every job that is still waiting, then ends the worker threads and frees everything. Call it from the thread that called `start`. Stopping a stopped pool does nothing. |
| `add ( entry, given, done )` | Adds a job that calls `entry ( given )`. If `done` is given, its count goes up now and down when the job has run. |
| `wait ( done, limit )` | Returns when the counter reaches zero. While it waits it runs other jobs. False when the limit (nanoseconds) passes first; the jobs are then still running and the counter must stay alive. |
| `help ( )` | Runs one waiting job if there is one. |
| `pool_here ( )` | The pool the calling thread works for, or null. |

A job is a function and a pointer: `void entry ( void* given )`. A job may add jobs and may wait; a wait inside a job runs other jobs in the meantime, so waiting never takes a worker out of play.

Each worker has its own queue (`jobs::queue`, a fixed ring of 4096 jobs). A worker adds to the bottom of its own queue and takes from the bottom; idle workers steal from the top of other queues, so the oldest and usually largest piece of work moves. Threads outside the pool, and a worker whose queue is full, add to one shared queue under a spin lock. Any thread may wait on a counter, inside the pool or not.

Idle workers spin briefly and then sleep on one word with `address_wait`. Adding a job wakes one sleeper; a counter reaching zero wakes the threads waiting on counters. The sleep and wake follow one order (announce, read the word, look for work, sleep only if the word has not moved), so a wake can not be lost.

## Parallel loops

```cpp
jobs::parallel_for ( on, count, 1024, [ & ] ( const jobs::piece& part ) {

	for ( int64_t i = part.begin; i < part.end; i++ )
		out [ i ] = work ( in [ i ] );

} );
```

The range `0` to `count` is cut into pieces of `grain` items; the last piece may be shorter. A piece has an `index`, a `begin` and an `end`. The cut depends only on the count and the grain, never on the number of workers. The caller runs pieces too and returns when all have run. `piece_count` and `piece_at` give the same cut without running anything.

## Same results on every machine

The tick must give the same bits with one worker or sixteen. The pattern: each piece writes only into its own output slot, indexed by `part.index`, and the slots are merged in piece order after the loop, never in the order pieces finish. `parallel_reduce` is that pattern:

```cpp
float total = jobs::parallel_reduce ( on, count, 4096, 0.0f, [ & ] ( const jobs::piece& part ) {

	float sum = 0.0f;

	for ( int64_t i = part.begin; i < part.end; i++ )
		sum += values [ i ];

	return sum;

}, [ ] ( float a, float b ) {

	return a + b;

} );
```

Floating-point addition is not associative, so a float sum merged in completion order changes from run to run. Merged in piece order it is the same every time. Lists gathered per piece and joined in piece order also come out in one order. The self-test `parallel_results_are_identical_for_any_worker_count` runs one workload with 1, 2, 3, 8 and 16 workers and checks the outputs, the float sum and the gathered lists are byte-identical to a run with no pool.

## Task graph

```cpp
jobs::graph plan;
uint32_t positions = 1;
uint32_t speeds = 2;

plan.add ( move_things, &world, &speeds, 1, &positions, 1 );
plan.add ( draw_list, &world, &positions, 1, nullptr, 0 );
plan.run ( on );
```

Each task declares the resources it reads and the ones it writes, as numbers. `build` (called by `run` when needed) links the tasks in the order they were added: a task runs after the last earlier writer of anything it reads or writes, and a writer also runs after every earlier reader since that writer. Tasks with no conflict have no link and run at the same time. Because every conflict is ordered as declared, the results are the same for any number of workers. The world's system scheduler sits on this.

| Call | Does |
| --- | --- |
| `add ( entry, given, reads, read_count, writes, write_count )` | Adds a task and returns its index. A resource listed twice counts once. |
| `build ( )` | Works out the links. |
| `run ( pool, limit )` | Runs every task once and waits. False if the limit passed first. A built graph can be run again and again. |
| `edges ( )`, `before ( a, b )` | The number of links, and whether task `a` is ordered before task `b`. |
| `clear ( )` | Removes every task. |

## Measuring

`lathe --measure jobs` times a sum over 33,554,432 numbers with 1, 2, 4, 8 and 16 workers, once plain (bound by memory speed) and once with each number mixed first (bound by the processor). On a 16-thread machine in a release build:

| Workers | Plain sum | Speedup | Mixed sum | Speedup |
| --- | --- | --- | --- | --- |
| 1 | 5.75 ms | 1.00x | 93.66 ms | 1.00x |
| 2 | 4.28 ms | 1.34x | 47.02 ms | 1.99x |
| 4 | 3.55 ms | 1.62x | 24.14 ms | 3.88x |
| 8 | 3.45 ms | 1.67x | 13.04 ms | 7.18x |
| 16 | 3.36 ms | 1.71x | 12.09 ms | 7.74x |

## Tests

`src/tests/jobs_tests`: `jobs_queue_pops_newest_and_steals_oldest`, `jobs_queue_hands_each_job_out_once_while_stolen_from`, `jobs_pool_runs_every_job_once_at_any_size`, `jobs_start_jobs_and_wait_inside_jobs`, `jobs_come_from_threads_outside_the_pool`, `jobs_workers_sleep_when_idle_and_wake_promptly`, `jobs_pools_start_and_stop_again_and_again`, `jobs_survive_many_producers_and_stealers`, `parallel_for_covers_every_index_once`, `parallel_results_are_identical_for_any_worker_count`, `graph_orders_conflicting_tasks_as_declared`, `graph_runs_tasks_that_do_not_conflict_together`. A test whose jobs do not finish within ten seconds prints a failure and ends the program rather than hang.