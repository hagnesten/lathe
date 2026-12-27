#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/pipelines/pipelines.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define BUILDING_THREADS_MOST 8
#define BUILDING_CORES_LEFT 2
#define BUILDING_REST 8000000ll

namespace gpu {

	struct device_record;

	struct build_crew {

		os::thread threads [ BUILDING_THREADS_MOST ];
		int32_t thread_count = 0;
		os::lock guard;
		os::signal work;
		os::signal rest;
		stock::list < pipeline_work* > jobs;
		int32_t waiting = 0;
		bool stopping = false;
		wait_step resting = nullptr;

	};

	bool building_start ( device_record& record, wait_step resting );

	void building_stop ( device_record& record );

	void building_add ( build_crew& crew, pipeline_work* work );

	int32_t building_waiting ( build_crew* crew );

	void building_settle ( build_crew& crew, const pipeline_work* until );

	void building_take ( device_record& record, pipeline_record& into );

	void building_run ( void* given );

}