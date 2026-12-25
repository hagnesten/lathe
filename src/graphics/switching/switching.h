#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/threading/atomic/atomic.h"
#include "gpu/pipelines/pipelines.h"
#include "graphics/sampling/sampling.h"
#include "os/threading/threads/threads.h"

namespace graphics {

	struct mesh_drawer;

	struct switch_pipeline {

		gpu::pipeline_desc desc;
		gpu::pipeline_work work;
		bool built = false;

	};

	struct switching_state {

		os::thread thread;
		stock::list < switch_pipeline > work;
		stock::list < sampled_pipeline* > found;
		stock::atomic < int32_t > stopping;
		stock::atomic < int32_t > done;
		bool ready [ SAMPLING_COUNTS ] = { };
		int32_t samples = 0;
		int32_t shown = 0;
		bool busy = false;

	};

	bool switching_same ( const gpu::pipeline_desc& one, const gpu::pipeline_desc& other );

	bool switching_used ( const sampled_pipeline& which );

	void switching_find ( mesh_drawer& drawer );

	void switching_work ( void* given );

	void switching_halt ( mesh_drawer& drawer );

	int32_t switching_keep ( mesh_drawer& drawer );

	void switching_end ( mesh_drawer& drawer );

	bool switching_start ( mesh_drawer& drawer, sampled_pipeline* const* more, int32_t count, int32_t wanted );

	int32_t switching_samples ( mesh_drawer& drawer, sampled_pipeline* const* more, int32_t count, int32_t wanted );

}