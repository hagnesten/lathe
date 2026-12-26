#pragma once

#include "graphics/air/scattering/scattering.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "shade/program/program.h"
#include "stock/strings/text/text.h"

#define AIR_PANORAMA_WIDE 256
#define AIR_PANORAMA_MIPS 8
#define AIR_ROUGH_WIDE 128
#define AIR_ROUGH_LEVELS 5
#define AIR_TERMS 27
#define AIR_BRUSHES 3
#define AIR_KNOBS 32
#define AIR_LIT_WIDE 32

namespace graphics {

	struct air_brush {

		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		int32_t picture = 0;
		int32_t filter = 0;

	};

	struct air_painter {

		gpu::device on;
		gpu::shader vertex;
		air_brush brushes [ AIR_BRUSHES ];
		gpu::sampler filter;
		gpu::texture atlas;
		gpu::texture panorama;
		gpu::texture rough;
		gpu::view levels [ AIR_PANORAMA_MIPS ];
		gpu::view roughs [ AIR_ROUGH_LEVELS ];
		gpu::bind_set sources [ AIR_PANORAMA_MIPS + 1 ];
		air_tables tables;
		air_look shown;
		float sun [ 3 ] = { };
		float lit [ AIR_TERMS ] = { };
		int32_t paints = 0;
		stock::text problem;

	};

	extern const char* const air_source;

	bool air_brush_make ( gpu::device on, gpu::shader corners, const shade::result& vertex, const char* source, const char* entry, air_brush& out, stock::text& problem );

	void air_brush_end ( gpu::device on, const air_brush& which );

	void air_rough_knobs ( int32_t level, int32_t wide, float* out );

	bool air_begin ( air_painter& painter, gpu::device on );

	bool air_pictures_make ( air_painter& painter );

	void air_end ( air_painter& painter );

	void air_knobs ( const air_look& look, const float* sun, float* out );

	bool air_changed ( const air_painter& painter, const air_look& look, const float* sun );

	void air_lit_make ( const air_tables& from, const air_look& look, const float* sun, float* out );

	bool air_brush_draw ( const air_brush& brush, gpu::commands list, gpu::view into, int32_t width, gpu::bind_set source, const float* knobs );

	bool air_paint ( air_painter& painter, gpu::commands list, const air_look& look, const float* sun );

}