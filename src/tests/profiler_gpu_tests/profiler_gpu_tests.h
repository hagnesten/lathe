#pragma once

#include "tests/suite/suite.h"
#include "tools/profiler/frames/frames.h"
#include "graphics/canvas/canvas.h"

namespace tests {

	bool profiler_has_pass ( const tools::profile_capture& capture, const tools::profile_frame& frame, const char* name );

	bool profiler_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void profiler_marks_asset_loads ( check& report );

	void profiler_times_passes_on_the_reference_renderer ( check& report );

	void profiler_times_passes_on_vulkan ( check& report );

	void profiler_gpu_tests ( suite& into );

}