#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/behind/behind.h"
#include "graphics/creases/creases.h"
#include "graphics/sampling/sampling.h"
#include "graphics/traced/around/around.h"
#include "graphics/traced/sources/sources.h"

#define MEETING_LIFT 0.0003f
#define MEETING_OWN 7
#define MEETING_CLEAR_LAYERS 4
#define MEETING_CLEAR_ITEMS 10
#define MEETING_TRACE_ITEMS 7

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	struct relighting_drawer;

	struct relighting_picture;

	extern const char* const meeting_rays_source;

	extern const char* const meeting_trace_source;

	extern const char* const meeting_clear_source;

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

	struct meeting_rows {

		gpu::buffer data;
		int64_t offset = 0;
		int64_t size = 0;
		int64_t first = 0;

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
		gpu::shader clear_trace;
		gpu::shader marks_vertex;
		gpu::shader marks_pixel;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::shader sky;
		gpu::shader lend;
		gpu::bind_layout trace_layouts [ 4 ];
		gpu::bind_layout clear_layouts [ 4 ];
		gpu::bind_layout marks_layouts [ 4 ];
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline trace_pipeline;
		gpu::pipeline clear_pipeline;
		gpu::pipeline marks_pipeline;
		gpu::pipeline lend_pipeline;
		sampled_pipeline sky_pipeline;
		sampled_pipeline plain;
		sampled_pipeline over;
		int32_t trace_bindings [ MEETING_TRACE_ITEMS ] = { };
		int32_t clear_bindings [ MEETING_CLEAR_ITEMS ] = { };
		int32_t marks_bindings [ 2 ] = { };
		int32_t own_bindings [ MEETING_OWN ] = { };
		stock::text problem;

	};

	struct meeting_picture {

		gpu::texture hits;
		gpu::texture ways;
		gpu::texture marks;
		gpu::texture light;
		gpu::texture clear_hits;
		behind_picture under;
		int32_t width = 0;
		int32_t height = 0;
		int32_t step = 1;

	};

	bool meeting_begin ( meeting_drawer& drawer, const mesh_drawer& meshes );

	void meeting_end ( meeting_drawer& drawer );

	bool meeting_make ( meeting_drawer& drawer, int32_t width, int32_t height, int32_t step, meeting_picture& out );

	void meeting_drop ( meeting_drawer& drawer, meeting_picture& which );

	bool meeting_gloss_make ( meeting_drawer& drawer, int32_t width, int32_t height, gpu::texture& into );

	bool meeting_gloss_begin ( gpu::commands list, meeting_drawer& drawer, const crease_picture& surfaces, gpu::texture into );

	bool meeting_draw ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into );

	bool meeting_clear ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, const around_state& clear, behind_drawer& behind, gpu::commands list, const meeting_view& view, meeting_picture& into );

	bool meeting_clear_room ( meeting_drawer& drawer, behind_drawer& behind, bool glassy, meeting_picture& into );

	bool meeting_clear_trace ( meeting_drawer& drawer, const mesh_drawer& meshes, const around_state& clear, gpu::commands list, const meeting_view& view, int64_t offset, const meeting_picture& into, int32_t layer );

	bool meeting_clear_shade ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& clear, gpu::commands list, gpu::bind_set set, const float* constants, const meeting_picture& into );

	bool meeting_looks ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, gpu::bind_set set, sampled_pipeline& plain );

	bool meeting_lights ( mesh_drawer& meshes, const around_state& around, const meeting_view& view, int64_t& offset, float* constants );

	void meeting_knobs_fill ( const meeting_view& view, const meeting_picture& into, meeting_knobs& knobs );

	bool meeting_trace ( meeting_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const meeting_picture& into, const meeting_rows* rows = nullptr );

	bool meeting_marks ( meeting_drawer& drawer, const mesh_drawer& meshes, gpu::commands list, int64_t offset, gpu::texture hits, const meeting_picture& into );

	bool meeting_lend ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, int64_t offset, const float* constants, const meeting_picture& from, const relighting_picture& into );

	bool meeting_shade ( meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, gpu::commands list, const meeting_view& view, int64_t offset, const float* constants, const meeting_picture& into );

	gpu::pipeline meeting_take ( meeting_drawer& drawer, mesh_drawer& meshes, int32_t paint, sampled_pipeline& plain );

	gpu::bind_set meeting_set ( const meeting_drawer& drawer, mesh_drawer& meshes, const around_state& around, const around_state* clear, int64_t offset, const meeting_picture& of, const relighting_picture* relit );

}