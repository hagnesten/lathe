#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/names/names.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/mirrors/mirrors.h"
#include "graphics/traced/sources/sources.h"

#define POST_BLOOM_LEVELS 6
#define GRADING_HUES 6
#define POST_KNOBS 32
#define POST_TONE_NONE 0
#define POST_TONE_NEUTRAL 1
#define POST_TONE_FILMIC 2
#define POST_TONE_TRUE_HUE 3
#define POST_ALIASED 0
#define POST_SAMPLES_2 1
#define POST_SAMPLES_4 2
#define POST_SAMPLES_8 3
#define POST_SUPERSAMPLE 4
#define POST_TEMPORAL 5
#define POST_SORTED 0
#define POST_MIXED 1
#define POST_SETS_MOST 64
#define POST_PICTURES 9
#define POST_MARKS 8
#define POST_FOCUS_PASSES 6
#define POST_STREAK_PASSES 4
#define POST_GLOW_PASSES 5
#define POST_SOFTENING_PASSES 4
#define POST_SPREADING_PASSES 2
#define POST_GLOW_MOST 64.0f
#define POST_NEUTRAL_START 0.76f
#define POST_NEUTRAL_FADE 0.15f

namespace graphics {

	extern const char* const post_shader_head;

	extern const char* const post_shader_source;

	struct exposure_settings {

		bool automatic = false;
		float least = -4.0f;
		float most = 4.0f;
		float low_share = 0.1f;
		float high_share = 0.9f;
		float brighten = 1.0f;
		float darken = 3.0f;
		float shadows = 0.0f;
		float highlights = 0.0f;
		float dim = 0.0f;
		float bright = 0.0f;
		float span = 6.0f;

	};

	struct grading_settings {

		bool on = false;
		float temperature = 6500.0f;
		float tint = 0.0f;
		float mix [ 3 ] [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
		float lift [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float gamma [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float gain [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float dark [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };
		float bright [ 4 ] = { 0.5f, 0.5f, 0.5f, 1.0f };
		float balance = 0.0f;
		float hues [ GRADING_HUES ] [ 3 ] = { { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f }, { 0.0f, 1.0f, 1.0f } };
		float table_share = 1.0f;
		stock::name table;

	};

	struct lens_settings {

		float bend = 0.0f;
		float wide = 0.0f;
		float fringe = 0.0f;
		float half_high = 0.0f;

	};

	struct focus_settings {

		float scale = 0.0f;
		float distance = 10.0f;
		float most = 0.03f;
		int32_t blades = 0;
		int32_t samples = 0;

	};

	struct streak_settings {

		float shutter = 0.0f;
		float camera = 1.0f;
		float most = 0.04f;
		int32_t steps = 16;

	};

	struct crease_settings {

		float strength = 0.0f;
		float reach = 0.5f;
		float bounce = 0.0f;
		float rays_reach = 0.0f;

	};

	struct post_settings {

		float exposure = 0.0f;
		int32_t tone = POST_TONE_NONE;
		float bloom = 0.0f;
		float bloom_threshold = 1.0f;
		float vignette = 0.0f;
		float saturation = 1.0f;
		float contrast = 1.0f;
		int32_t anti_aliasing = POST_SAMPLES_4;
		int32_t see_through = POST_SORTED;
		float smoothing = 0.0f;
		float sharpness = 0.0f;
		float grain = 0.0f;
		float grain_size = 1.0f;
		exposure_settings eye;
		grading_settings grading;
		lens_settings lens;
		focus_settings focus;
		streak_settings motion;
		crease_settings crease;
		mirror_settings mirror;
		spill_settings spill;
		float bloom_spread = 0.5f;
		float bloom_tint [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float dirt_strength = 0.0f;
		stock::name dirt;
		float bloom_shape_size = 1.0f;
		stock::name bloom_shape;

	};

	struct post_set {

		uint32_t pictures [ POST_PICTURES ] = { };
		gpu::bind_set set;

	};

	struct post_chain {

		gpu::texture levels [ POST_BLOOM_LEVELS ];
		int32_t widths [ POST_BLOOM_LEVELS ] = { };
		int32_t heights [ POST_BLOOM_LEVELS ] = { };
		int32_t count = 0;

	};

	struct post_light {

		gpu::texture light;
		gpu::texture glow;
		gpu::texture eye;
		gpu::texture around;
		gpu::texture grading;
		gpu::texture table;
		gpu::texture dirt;
		bool shaped = false;
		gpu::texture palettes;
		gpu::texture marks;

	};

	struct post_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader down;
		gpu::shader up;
		gpu::shader finish;
		gpu::shader over;
		gpu::shader meter;
		gpu::shader settle;
		gpu::shader spread;
		gpu::shader steady;
		gpu::shader enlarge;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline down_pipeline;
		gpu::pipeline up_pipeline;
		gpu::pipeline finish_pipeline;
		gpu::pipeline over_pipeline;
		gpu::pipeline meter_pipeline;
		gpu::pipeline settle_pipeline;
		gpu::pipeline spread_pipeline;
		gpu::pipeline steady_pipeline;
		gpu::pipeline enlarge_pipeline;
		gpu::shader focus_shaders [ POST_FOCUS_PASSES ];
		gpu::pipeline focus_pipelines [ POST_FOCUS_PASSES ];
		gpu::shader glow_shaders [ POST_GLOW_PASSES ];
		gpu::pipeline glow_pipelines [ POST_GLOW_PASSES ];
		gpu::shader lensing_shader;
		gpu::pipeline lensing_pipeline;
		gpu::shader softening_shaders [ POST_SOFTENING_PASSES ];
		gpu::pipeline softening_pipelines [ POST_SOFTENING_PASSES ];
		gpu::shader spreading_shaders [ POST_SPREADING_PASSES ];
		gpu::pipeline spreading_pipelines [ POST_SPREADING_PASSES ];
		gpu::shader streak_shaders [ POST_STREAK_PASSES ];
		gpu::pipeline streak_pipelines [ POST_STREAK_PASSES ];
		gpu::sampler filter;
		gpu::format light = gpu::format::RGBA16_FLOAT;
		int32_t bindings [ POST_PICTURES ] = { };
		int32_t filter_binding = 0;
		gpu::texture black;
		bool black_filled = false;
		stock::list < post_set > sets;
		int32_t passes = 0;
		stock::text problem;

	};

	bool post_begin ( post_drawer& drawer, gpu::device on, gpu::format light, gpu::format picture );

	void post_end ( post_drawer& drawer );

	gpu::pipeline_desc post_desc ( const post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name );

	gpu::pipeline post_pipeline ( post_drawer& drawer, gpu::shader pixel, gpu::format into, const gpu::blend_desc& blend, const char* name );

	bool post_chain_make ( post_drawer& drawer, post_chain& chain, int32_t width, int32_t height );

	void post_chain_drop ( post_drawer& drawer, post_chain& chain );

	gpu::bind_set post_set_for ( post_drawer& drawer, const gpu::texture* pictures );

	bool post_black ( post_drawer& drawer, gpu::commands list );

	bool post_fill ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, int32_t width, int32_t height, const gpu::texture* pictures, const float* knobs );

	bool post_pass ( post_drawer& drawer, gpu::commands list, gpu::pipeline pipeline, gpu::texture into, int32_t width, int32_t height, bool keep, const gpu::texture* pictures, const float* knobs, const char* name );

	void post_bright_knobs ( const post_settings& settings, gpu::texture eye, float* out );

	bool post_bloom ( post_drawer& drawer, gpu::commands list, gpu::texture light, gpu::texture eye, int32_t width, int32_t height, post_chain& chain, const post_settings& settings );

	bool post_finish ( post_drawer& drawer, gpu::commands list, const post_light& from, gpu::texture picture, int32_t width, int32_t height, double time, const post_settings& settings );

	bool post_over ( post_drawer& drawer, gpu::commands list, gpu::texture handles, gpu::texture picture, int32_t width, int32_t height );

	float post_bloom_step ( const post_settings& settings );

	void post_finish_knobs ( const post_settings& settings, float* out );

	void post_tone ( int32_t tone, const float* in, float* out );

	void post_true_hue ( float* color );

	bool post_plain ( const post_settings& settings );

}