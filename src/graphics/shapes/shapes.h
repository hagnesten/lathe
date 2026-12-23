#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/stencils/stencils.h"

#define SHAPE_INSTANCE_BYTES 56
#define SHAPE_DRAW_DATA 96

namespace graphics {

	extern const char* const shape_shader_source;

	enum class shape_kind : int32_t {

		BOX,
		ELLIPSE

	};

	enum class shape_fill : int32_t {

		SOLID,
		LINEAR,
		RADIAL

	};

	enum class line_cap : int32_t {

		BUTT,
		SQUARE,
		ROUND

	};

	enum class shape_sorting : int32_t {

		SUBMISSION,
		ORDER

	};

	struct shape {

		shape_kind kind = shape_kind::BOX;
		float center [ 2 ] = { 0.0f, 0.0f };
		float size [ 2 ] = { 1.0f, 1.0f };
		float angle = 0.0f;
		float radius = 0.0f;
		float outline = 0.0f;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		shape_fill fill = shape_fill::SOLID;
		float second [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float gradient [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		int32_t layer = 0;
		float order = 0.0f;

	};

	struct shape_instance {

		float center [ 2 ] = { 0.0f, 0.0f };
		float half_size [ 2 ] = { 0.0f, 0.0f };
		float angle = 0.0f;
		float radius = 0.0f;
		float outline = 0.0f;
		uint32_t kind = 0;
		uint8_t color [ 4 ] = { 0, 0, 0, 0 };
		uint8_t second [ 4 ] = { 0, 0, 0, 0 };
		float gradient [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };

	};

	struct shape_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		stencil_gate gate;
		instance_memory instances;
		int64_t offset = 0;
		stock::list < shape > requests;
		stock::list < uint64_t > keys;
		stock::list < int32_t > sorted;
		shape_sorting sorting = shape_sorting::SUBMISSION;
		int32_t draws = 0;
		stock::text problem;

	};

	bool shapes_begin ( shape_drawer& drawer, gpu::device on, gpu::format target );

	void shapes_end ( shape_drawer& drawer );

	void shapes_add ( shape_drawer& drawer, const shape& one );

	void shapes_clear ( shape_drawer& drawer );

	void shapes_sort ( shape_drawer& drawer );

	shape shape_rectangle ( float x, float y, float width, float height, const float* color );

	shape shape_circle ( float x, float y, float radius, const float* color );

	shape shape_line ( float x0, float y0, float x1, float y1, float width, line_cap cap, const float* color );

	void shape_instance_fill ( const shape& one, shape_instance& into );

	bool shapes_draw ( shape_drawer& drawer, gpu::commands list, const float* camera, float pixel_width, float pixel_height );

	bool shapes_prepare ( shape_drawer& drawer );

	bool shapes_draw_span ( shape_drawer& drawer, gpu::commands list, const float* camera, float pixel_width, float pixel_height, int32_t first, int32_t count, const stencil_cut* cut = nullptr );

}