#pragma once

#include "tests/suite/suite.h"
#include "tests/gpu_drawing_tests/gpu_drawing_tests.h"
#include "graphics/graph/graph.h"

namespace tests {

	struct graph_triangle_job {

		gpu_triangle_kit* kit = nullptr;
		program::triangle_corners corners;

	};

	struct graph_copy_job {

		graphics::graph_texture source;
		gpu::buffer to;
		int32_t size = 0;

	};

	void graph_log_work ( graphics::graph_context& context, void* data );

	void graph_triangle_work ( graphics::graph_context& context, void* data );

	void graph_copy_work ( graphics::graph_context& context, void* data );

	gpu::texture graph_output_make ( gpu::device on, int32_t size );

	bool graph_run_frame ( graphics::graph& frame, gpu::device on, uint64_t& ticket );

	void graph_culls_passes_nothing_uses ( check& report );

	void graph_reuses_memory_between_lifetimes ( check& report );

	void graph_picks_load_and_store_choices ( check& report );

	void graph_refuses_bad_orders ( check& report );

	void graph_draws_through_a_transient_texture ( check& report );

	void graph_tests ( suite& into );

}