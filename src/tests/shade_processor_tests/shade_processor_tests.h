#pragma once

#include "tests/suite/suite.h"
#include "shade/program/program.h"
#include "shade/processor/state/state.h"

namespace tests {

	struct processor_test_texels {

		const float* values = nullptr;
		int32_t width = 0;
		int32_t height = 0;

	};

	extern const char* const processor_probe_source;

	void processor_texels_read ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel );

	bool processor_binding_of ( const shade::reflection& seen, const char* name, int32_t& set, int32_t& binding );

	void processor_probe_color ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel );

	void processor_probe_depth ( void* context, int32_t x, int32_t y, int32_t z, int32_t layer, int32_t mip, uint32_t* texel );

	void processor_probe_value ( int32_t x, int32_t y, int32_t mip, float* value );

	void processor_probe_bilinear ( float u, float v, int32_t mip, float* out );

	float processor_probe_uv ( int32_t quad, int32_t lane, int32_t axis );

	void processor_probe_bindings ( const shade::reflection& seen, shade::processor_bindings& bound );

	bool processor_probe_quad ( shade::processor_run& run, int32_t quad, shade::processor_stage_values* lanes );

	void processor_runs_the_compute_test_like_the_cpu ( check& report );

	void processor_runs_the_sprite_shaders ( check& report );

	void processor_samples_like_vulkan ( check& report );

	void processor_discarded_pixels_still_help_their_neighbors ( check& report );

	void processor_refuses_bad_modules_and_endless_loops ( check& report );

	void processor_draws_the_same_fast_and_step_by_step ( check& report );

	void shade_processor_tests ( suite& into );

}