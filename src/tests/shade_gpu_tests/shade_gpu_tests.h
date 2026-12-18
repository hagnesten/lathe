#pragma once

#include "tests/suite/suite.h"
#include "gpu/pipelines/pipelines.h"
#include "shade/program/program.h"

#define SHADE_GPU_THREADS 128
#define SHADE_GPU_REALS 32
#define SHADE_GPU_WHOLES 16

namespace tests {

	struct shade_gpu_settings {

		float affine [ 3 ] [ 4 ] = { };
		float matrix [ 4 ] [ 4 ] = { };
		float scale = 0.0f;
		uint32_t count = 0;
		uint32_t padding [ 2 ] = { };

	};

	struct sprite_point_data {

		float position [ 2 ] = { };
		float uv [ 2 ] = { };
		float tint [ 4 ] = { };

	};

	extern const char* const shade_gpu_compute_source;

	bool shade_gpu_compile ( const char* source, const char* entry, const shade::option* options, int32_t option_count, shade::result& into );

	gpu::shader shade_gpu_shader ( gpu::device on, const shade::result& compiled );

	bool shade_gpu_layouts ( gpu::device on, const shade::reflection* const* stages, int32_t stage_count, gpu::bind_layout* layouts );

	void shade_gpu_inputs ( int32_t index, float* value );

	void shade_gpu_settings_fill ( shade_gpu_settings& into );

	void shade_gpu_expected ( int32_t index, const shade_gpu_settings& settings, double* reals, uint32_t* wholes );

	bool shade_gpu_loose ( int32_t index );

	void shade_compute_matches_the_cpu ( check& report );

	void shade_sprites_draw_with_compiled_shaders ( check& report );

	void shade_probe_matches_the_processor ( check& report );

	void shade_gpu_tests ( suite& into );

}