#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/creases/creases.h"
#include "graphics/sampling/sampling.h"
#include "graphics/traced/around/around.h"
#include "graphics/traced/sources/sources.h"

#define MEETING_LIFT 0.0003f
#define MEETING_OWN 7

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	struct relighting_drawer;

	struct relighting_picture;

	extern const char* const meeting_rays_source;

	extern const char* const meeting_trace_source;

	extern const char* const meeting_marks_source;

	struct meeting_knobs {

		float right [ 4 ] = { };
		float up [ 4 ] = { };
		float deep_by [ 4 ] = { };
		float view [ 4 ] = { };
		float eye [ 4 ] = { };
		float size [ 4 ] = { };
		float row [ 4 ] = { };
		float sun [ 4 ] = { };

	};

	struct meeting_view {

		const float* view_projection = nullptr;
		const float* eye = nullptr;
		const mesh_light* light = nullptr;
		const crease_picture* surfaces = nullptr;
		const mirror_picture* before = nullptr;
		gpu::texture gloss;
		bool matte = false;
		bool shade = false;
		bool lamps = false;
		uint32_t fresh = 0;
		float reach = 0.0f;
		float rough = 0.0f;
		float spill = 0.0f;
		uint64_t turn = 0;
		uint64_t camera = 0;
		relighting_drawer* relighting = nullptr;
		relighting_picture* relit = nullptr;

	};

	struct meeting_drawer {

		gpu::device on;
		gpu::shader trace;
		gpu::shader marks_vertex;
		gpu::shader marks_pixel;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::shader sky;
		gpu::shader lend;
		gpu::bind_layout trace_layouts [ 4 ];
		gpu::bind_layout marks_layouts [ 4 ];
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline trace_pipeline;
		gpu::pipeline marks_pipeline;
		gpu::pipeline lend_pipeline;
		sampled_pipeline sky_pipeline;
		sampled_pipeline plain;
		int32_t trace_bindings [ 6 ] = { };
		int32_t marks_bindings [ 2 ] = { };
		int32_t own_bindings [ MEETING_OWN ] = { };
		stock::text problem;

	};

	struct meeting_picture {

		gpu::texture hits;
		gpu::texture ways;
		gpu::texture marks;
		gpu::texture light;
		int32_t width = 0;
		int32_t height = 0;
		int32_t step = 1;

	};

	bool meeting_begin ( meeting_drawer& drawer, const mesh_drawer& meshes );

	void meeting_end ( meeting_drawer& drawer );

	bool meeting_make ( meeting_drawer& drawer, int32_t width, int32_t height, int32_t step, meeting_picture& out );

	void meeting_drop ( meeting_drawer& drawer, meeting_picture& which );

	bool meeting_gloss_begin ( gpu::commands list, meeting_drawer& drawer, const crease_picture& surfaces, gpu::texture& into );

	bool meeting_draw ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into );

	void meeting_knobs_fill ( const meeting_view& view, const meeting_picture& into, meeting_knobs& knobs );

	bool meeting_trace ( meeting_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into );

	bool meeting_marks ( meeting_drawer& drawer, const mesh_drawer& meshes, gpu::commands list, int64_t offset, const meeting_picture& into );

	bool meeting_lend ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, int64_t offset, const float* constants, const meeting_picture& from, const relighting_picture& into );

	bool meeting_shade ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, int64_t offset, const float* constants, const meeting_picture& into );

	gpu::pipeline meeting_take ( meeting_drawer& drawer, mesh_drawer& meshes, int32_t paint );

	gpu::bind_set meeting_set ( const meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, int64_t offset, const meeting_picture& of, const relighting_picture* relit );

}