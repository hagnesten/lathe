#pragma once

#include "tests/suite/suite.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "os/threading/threads/threads.h"
#include "jobs/queue/queue.h"
#include "jobs/pool/pool.h"
#include "jobs/loops/loops.h"
#include "jobs/graph/graph.h"
#include "jobs/gang/gang.h"

#define JOBS_PROOF_LIMIT 10000000000ll
#define JOBS_PROOF_THREADS 8
#define JOBS_PROOF_RESOURCES 8
#define JOBS_PROOF_TASKS 48

namespace tests {

	struct jobs_shared {

		jobs::queue* line = nullptr;
		jobs::pool* on = nullptr;
		stock::list < stock::atomic < int32_t > > hits;
		stock::atomic < int32_t > closed;
		stock::atomic < int32_t > ready;
		stock::atomic < int32_t > wrong;
		stock::atomic < int64_t > total;
		stock::atomic < int64_t > stamp;

	};

	struct jobs_hand {

		jobs_shared* shared = nullptr;
		int32_t number = 0;
		int64_t from = 0;
		int64_t amount = 0;

	};

	struct jobs_tree {

		jobs::pool* on = nullptr;
		stock::atomic < int64_t >* leaves = nullptr;
		stock::atomic < int32_t >* wrong = nullptr;
		int32_t depth = 0;

	};

	struct jobs_spread {

		jobs::pool* on = nullptr;
		jobs_shared* shared = nullptr;
		int32_t children = 0;
		int32_t base = 0;

	};

	struct jobs_outcome {

		uint32_t values = 0;
		uint32_t sum = 0;
		uint32_t kept = 0;
		int32_t kept_count = 0;

	};

	struct graph_fake_state {

		int64_t values [ JOBS_PROOF_RESOURCES ] = { };
		stock::atomic < int32_t > readers [ JOBS_PROOF_RESOURCES ];
		stock::atomic < int32_t > writers [ JOBS_PROOF_RESOURCES ];
		stock::atomic < int32_t > clashes;
		stock::atomic < int32_t > inside;
		stock::atomic < int32_t > together;
		bool checked = true;

	};

	struct graph_fake {

		graph_fake_state* state = nullptr;
		int32_t index = 0;
		uint32_t reads [ 3 ] = { };
		int32_t read_count = 0;
		uint32_t writes [ 2 ] = { };
		int32_t write_count = 0;
		uint64_t seen = 0;

	};

	void jobs_finish ( jobs::pool& on, jobs::counter& until );

	bool jobs_until ( const stock::atomic < int32_t >& value, int32_t wanted );

	void jobs_hit ( void* given );

	void jobs_tree_node ( void* given );

	void jobs_spread_out ( void* given );

	jobs_outcome jobs_workload ( jobs::pool* on, const stock::list < float >& data );

	void graph_fake_run ( void* given );

	void graph_fakes_make ( stock::list < graph_fake >& fakes, graph_fake_state& state, uint64_t seed );

	void jobs_queue_pops_newest_and_steals_oldest ( check& report );

	void jobs_queue_hands_each_job_out_once_while_stolen_from ( check& report );

	void jobs_pool_runs_every_job_once_at_any_size ( check& report );

	void jobs_start_jobs_and_wait_inside_jobs ( check& report );

	void jobs_come_from_threads_outside_the_pool ( check& report );

	void jobs_workers_sleep_when_idle_and_wake_promptly ( check& report );

	void jobs_pools_start_and_stop_again_and_again ( check& report );

	void jobs_survive_many_producers_and_stealers ( check& report );

	void parallel_for_covers_every_index_once ( check& report );

	void parallel_results_are_identical_for_any_worker_count ( check& report );

	void gang_finishes_each_stage_before_the_next ( check& report );

	void graph_orders_conflicting_tasks_as_declared ( check& report );

	void graph_runs_tasks_that_do_not_conflict_together ( check& report );

	void jobs_tests ( suite& into );

}