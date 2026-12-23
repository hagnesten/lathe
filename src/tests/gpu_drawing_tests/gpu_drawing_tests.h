#pragma once

#include "tests/suite/suite.h"
#include "gpu/drawing/drawing.h"
#include "program/triangle/triangle.h"

#define GPU_TEST_KEPT_HEAD 32

namespace tests {

	struct gpu_triangle_kit {

		gpu::shader vertex;
		gpu::shader pixel;
		gpu::pipeline drawn;
		gpu::texture target;
		gpu::buffer readback;

	};

	bool gpu_triangle_kit_make ( gpu::device on, gpu_triangle_kit& kit, int32_t size );

	void gpu_triangle_kit_drop ( gpu::device on, gpu_triangle_kit& kit );

	bool gpu_triangle_picture ( gpu::device on, gpu_triangle_kit& kit, const program::triangle_corners& corners, int32_t size, uint8_t* pixels );

	uint32_t gpu_texture_layout ( gpu::texture picture );

	void gpu_pictures_can_be_read_before_anything_is_drawn_into_them ( check& report );

	void gpu_triangle_lands_with_clip_space_y_up ( check& report );

	void gpu_vertex_colors_blend_across_the_triangle ( check& report );

	void gpu_area_pass_check ( gpu::device on, check& report );

	void gpu_passes_over_an_area_leave_the_rest ( check& report );

	void gpu_drawing_refuses_misuse ( check& report );

	void gpu_surface_presents_frames_to_a_hidden_window ( check& report );

	void gpu_pipelines_are_found_again ( check& report );

	void gpu_kept_pipelines_are_checked ( check& report );

	void gpu_drawing_tests ( suite& into );

}