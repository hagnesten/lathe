#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"

#define POST_BLOOM_LEVELS 6
#define POST_KNOB_BYTES 64
#define POST_TONE_NONE 0
#define POST_TONE_NEUTRAL 1
#define POST_TONE_FILMIC 2
#define POST_SETS_MOST 64
#define POST_GLOW_MOST 64.0f
#define POST_NEUTRAL_START 0.76f
#define POST_NEUTRAL_FADE 0.15f

namespace graphics {

	extern const char* const post_shader_source;

	struct post_settings {

		float exposure = 0.0f;
		int32_t tone = POST_TONE_NONE;
		float bloom = 0.0f;
		float bloom_threshold = 1.0f;
		float vignette = 0.0f;
		float saturation = 1.0f;
		float contrast = 1.0f;
		float smoothing = 0.0f;

	};

	struct post_set {

		uint32_t source = 0;
		uint32_t glow = 0;
		gpu::bind_set set;

	};

	struct post_chain {

		gpu::texture levels [ POST_BLOOM_LEVELS ];
		int32_t widths [ POST_BLOOM_LEVELS ] = { };
		int32_t heights [ POST_BLOOM_LEVELS ] = { };
		int32_t count = 0;

	};

	struct post_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader down;
		gpu::shader up;
		gpu::shader finish;
		gpu::shader over;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline down_pipeline;
		gpu::pipeline up_pipeline;
		gpu::pipeline finish_pipeline;
		gpu::pipeline over_pipeline;
		gpu::sampler filter;
		gpu::format light = gpu::format::RGBA16_FLOAT;
		int32_t source_binding = 0;
		int32_t glow_binding = 0;
		int32_t filter_binding = 0;
		stock::list < post_set > sets;
		int32_t passes = 0;
		stock::text problem;

	};

	bool post_begin ( post_drawer& drawer, gpu::device on, gpu::format light, gpu::format picture );

	void post_end ( post_drawer& drawer );

	gpu::pipeline post_pipeline ( post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name );

	bool post_chain_make ( post_drawer& drawer, post_chain& chain, int32_t width, int32_t height );

	void post_chain_drop ( post_drawer& drawer, post_chain& chain );

	gpu::bind_set post_set_for ( post_drawer& drawer, gpu::texture source, gpu::texture glow );

	bool post_pass ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, gpu::texture into, int32_t width, int32_t height, bool keep, gpu::texture source, gpu::texture glow, const float* knobs, const char* name );

	bool post_bloom ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, post_chain& chain, const post_settings& settings );

	bool post_finish ( post_drawer& drawer, gpu::commands list, gpu::texture light, gpu::texture glow, gpu::texture picture, int32_t width, int32_t height, const post_settings& settings );

	bool post_over ( post_drawer& drawer, gpu::commands list, gpu::texture handles, gpu::texture picture, int32_t width, int32_t height );

	void post_finish_knobs ( const post_settings& settings, float* out );

	void post_tone ( int32_t tone, const float* in, float* out );

	bool post_plain ( const post_settings& settings );

}