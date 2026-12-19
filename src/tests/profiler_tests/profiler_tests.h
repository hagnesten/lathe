#pragma once

#include "tests/suite/suite.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tools/profiler/frames/frames.h"
#include "world/schedule/schedule.h"

#define PROFILER_TESTS_THREADS 3

namespace tests {

	struct profiler_crew {

		stock::atomic < int32_t > go;
		stock::atomic < int32_t > done;

	};

	struct profiler_spin {

		int64_t nanoseconds = 0;

	};

	struct profiler_earlier {

		bool operator ( ) ( int64_t a, int64_t b ) const {

			return a < b;

		}

	};

	void profiler_wait ( int64_t nanoseconds );

	void profiler_worker ( void* given );

	void profiler_system ( world::system_context& context );

	const tools::profile_mark* profiler_find ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name, int32_t skip );

	int32_t profiler_find_index ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name );

	int32_t profiler_count ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name );

	void profiler_marks_nest_and_time_across_threads ( check& report );

	void profiler_records_systems_each_tick ( check& report );

	void profiler_ring_wraps_pauses_and_resumes ( check& report );

	void profiler_tests ( suite& into );

}