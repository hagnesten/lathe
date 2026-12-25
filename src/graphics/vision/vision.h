#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define VISION_KINDS 4
#define VISION_KNOB_BYTES 48
#define VISION_SHIFT 0.7f

namespace graphics {

	extern const char* const vision_shader_source;

	enum class vision_kind : int32_t {

		FULL,
		RED_WEAK,
		GREEN_WEAK,
		BLUE_WEAK

	};

	struct vision_filter {

		vision_kind kind = vision_kind::FULL;
		float strength = 1.0f;
		bool seen = false;

	};

	struct vision_box {

		vision_filter filter;
		int32_t place [ 4 ] = { 0, 0, 0, 0 };

	};

	struct vision_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::sampler filter;
		gpu::format target = gpu::format::UNDEFINED;
		gpu::texture picture;
		gpu::bind_set set;
		int32_t picture_binding = 0;
		int32_t filter_binding = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t passes = 0;
		bool tried = false;
		stock::text problem;

	};

	bool vision_wanted ( const vision_filter& filter );

	void vision_matrix ( const vision_filter& filter, float* out );

	void vision_apply ( const vision_filter& filter, const float* stored, float* out );

	bool vision_start ( vision_drawer& drawer, gpu::device on, gpu::format target );

	bool vision_ready ( vision_drawer& drawer, gpu::device on, gpu::format target, int32_t width, int32_t height );

	void vision_stop ( vision_drawer& drawer );

	bool vision_draw ( vision_drawer& drawer, gpu::commands list, gpu::texture into, const vision_box* boxes, int32_t count );

}