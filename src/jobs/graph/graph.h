#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"

namespace jobs {

	struct graph;

	struct graph_task {

		job_entry entry = nullptr;
		void* given = nullptr;
		graph* owner = nullptr;
		int32_t index = 0;
		int32_t needs = 0;
		stock::list < uint32_t > reads;
		stock::list < uint32_t > writes;
		stock::list < int32_t > after;
		stock::atomic < int32_t > waiting;

	};

	struct graph_resource {

		uint32_t id = 0;
		int32_t writer = -1;
		stock::list < int32_t > readers;

	};

	struct graph {

		stock::list < graph_task > tasks;
		pool* on = nullptr;
		counter* done = nullptr;
		bool built = false;

		int32_t add ( job_entry entry, void* given, const uint32_t* reads, int32_t read_count, const uint32_t* writes, int32_t write_count );

		void build ( );

		bool run ( pool& with, int64_t nanoseconds = POOL_FOREVER );

		void clear ( );

		int32_t edges ( ) const;

		bool before ( int32_t first, int32_t second ) const;

		void link ( int32_t from, int32_t to );

	};

	graph_resource& graph_resource_find ( stock::list < graph_resource >& resources, uint32_t id );

	void graph_task_run ( void* given );

}