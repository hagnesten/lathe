#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "gpu/pipelines/pipelines.h"
#include "graphics/liquids/liquids.h"
#include "graphics/paints/paints.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

namespace graphics {

	struct mesh_drawer;

	enum class prime_step : int32_t {

		CODE,
		READ,
		PIPELINES,
		BUILT

	};

	struct prime_pipeline {

		int32_t at = 0;
		int32_t samples = 0;
		bool liquid = false;
		gpu::pipeline_work work;

	};

	struct prime_job {

		stock::text root;
		stock::text code;
		bool layered = false;
		bool liquid = false;
		bool busy = false;
		bool again = false;
		prime_step step = prime_step::CODE;
		paint_program program;
		paint_program liquid_program;
		paint_slot made;
		liquid_look made_liquid;
		stock::list < prime_pipeline > pipelines;

	};

	struct prime_crew {

		os::thread thread;
		os::lock guard;
		os::signal work;
		os::signal rest;
		stock::list < prime_job* > jobs;
		bool stopping = false;
		stock::atomic < int32_t > finished;
		int32_t seen = 0;

	};

	bool priming_start ( prime_crew& crew );

	void priming_stop ( prime_crew& crew );

	void priming_ask ( mesh_drawer& drawer, const stock::text& code, bool layered );

	void priming_step ( mesh_drawer& drawer );

	void priming_finish ( mesh_drawer& drawer );

	void priming_end ( mesh_drawer& drawer );

	bool priming_waits ( const prime_job& job );

	void priming_make ( mesh_drawer& drawer, prime_job& job );

	void priming_plan ( mesh_drawer& drawer, prime_job& job, const sampled_pipeline& plain, const sampled_pipeline& own, int32_t at, bool liquid );

	void priming_show ( mesh_drawer& drawer, prime_job& job );

	void priming_drop ( mesh_drawer& drawer, prime_job& job );

	void priming_work ( void* given );

}