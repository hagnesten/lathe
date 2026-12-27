#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define SAMPLING_COUNTS 5
#define SAMPLING_PAIR 16
#define SAMPLING_WAYS 3

namespace graphics {

	enum class sampling_way : int32_t {

		PLAIN,
		EDGES,
		LAYERS

	};

	struct sampled_pipeline {

		gpu::pipeline_desc desc;
		bool traced = false;
		gpu::pipeline made [ SAMPLING_WAYS ] [ SAMPLING_COUNTS ];

	};

	int32_t sampling_of ( int32_t anti_aliasing );

	int32_t sampling_fit ( gpu::device on, int32_t samples );

	int32_t sampling_slot ( int32_t samples );

	int32_t sampling_points ( int32_t samples );

	void sampling_shape ( gpu::pipeline_desc& desc, int32_t samples );

	void sampling_turn ( gpu::device on, sampling_way way, gpu::pipeline_desc& desc );

	gpu::pipeline sampling_take ( gpu::device on, sampled_pipeline& from, int32_t samples, sampling_way way = sampling_way::PLAIN );

	void sampling_drop ( gpu::device on, sampled_pipeline& from );

}