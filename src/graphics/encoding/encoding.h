#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "gpu/surfaces/surfaces.h"

#define ENCODING_KNOB_BYTES 16
#define ENCODING_SCRGB_WHITE 80.0f
#define ENCODING_PQ_PEAK 10000.0f
#define ENCODING_WHITE_GUESS 200.0f

namespace graphics {

	extern const char* const encoding_shader_source;

	struct encoding_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::sampler filter;
		gpu::format target = gpu::format::UNDEFINED;
		int32_t picture_binding = 0;
		int32_t filter_binding = 0;
		uint32_t bound = 0;
		gpu::bind_set set;
		int32_t passes = 0;
		stock::text problem;

	};

	bool encoding_begin ( encoding_drawer& drawer, gpu::device on, gpu::format target );

	void encoding_end ( encoding_drawer& drawer );

	bool encoding_draw ( encoding_drawer& drawer, gpu::commands list, gpu::texture picture, gpu::texture into, int32_t width, int32_t height, gpu::color_range range, float white );

	void encoding_knobs ( gpu::color_range range, float white, float* out );

	void encoding_reference ( gpu::color_range range, float white, const float* stored, float* out );

	float encoding_linear ( float stored );

	float encoding_pq ( float nits );

	void encoding_wide_gamut ( const float* rec709, float* rec2020 );

}