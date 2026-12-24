#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define SAMPLING_COUNTS 4

namespace graphics {

	struct sampled_pipeline {

		gpu::pipeline_desc desc;
		bool traced = false;
		gpu::pipeline made [ SAMPLING_COUNTS ];

	};

	int32_t sampling_of ( int32_t anti_aliasing );

	int32_t sampling_fit ( gpu::device on, int32_t samples );

	gpu::pipeline sampling_take ( gpu::device on, sampled_pipeline& from, int32_t samples );

	void sampling_drop ( gpu::device on, sampled_pipeline& from );

}