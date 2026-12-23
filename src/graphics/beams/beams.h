#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/polygons/polygons.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/lighting/lighting.h"
#include "graphics/shines/shines.h"

#define BEAMS_BINS 64
#define BEAMS_HEAD_ROWS 33
#define BEAMS_INSTANCE_ROWS 7
#define BEAMS_INSTANCE_BYTES 112
#define BEAMS_BINDINGS 4
#define BEAMS_SETS_MOST 64
#define BEAMS_PICTURED 4.0f
#define BEAMS_CODED 8.0f
#define BEAMS_SLACK 0.001f

namespace graphics {

	extern const char* const beam_source;

	struct beam_outline {

		int32_t first = 0;
		int32_t count = 0;
		stock::polygon_box box;

	};

	struct beam_edge {

		stock::vector2 from;
		stock::vector2 to;
		int32_t bin = 0;
		int32_t bins = 0;

	};

	struct beam_instance {

		float rows [ BEAMS_INSTANCE_ROWS ] [ 4 ] = { };

	};

	struct beam_span {

		gpu::texture surface;
		gpu::texture picture;
		int32_t code = SHINES_NONE;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct beam_set {

		uint32_t surface = 0;
		uint32_t picture = 0;
		gpu::bind_set set;

	};

	struct beam_drawer {

		gpu::device on;
		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::sampler filter;
		int32_t slots [ BEAMS_BINDINGS ] = { };
		instance_memory instances;
		instance_memory rows;
		int64_t offset = 0;
		uint32_t rows_bound = 0;
		stock::list < beam_set > sets;
		stock::list < beam_instance > placed;
		stock::list < beam_span > spans;
		stock::list < float > written;
		stock::list < stock::vector2 > points;
		stock::list < beam_outline > outlines;
		stock::list < beam_edge > edges;
		shine_shelf codes;
		stock::text problem;

	};

	bool beams_begin ( beam_drawer& drawer, gpu::device on );

	void beams_end ( beam_drawer& drawer );

	void beams_clear ( beam_drawer& drawer );

	void beams_outline ( beam_drawer& drawer, const stock::vector2* points, int32_t count );

	float beams_turn ( stock::vector2 toward );

	void beams_edge_bins ( const flat_light& light, float reach, beam_edge& edge );

	int32_t beams_rows ( beam_drawer& drawer, const flat_light& light, stock::polygon_box shown );

	bool beams_add ( beam_drawer& drawer, const flat_light& light, gpu::texture surface, gpu::texture picture, stock::polygon_box shown );

	gpu::bind_set beams_set ( beam_drawer& drawer, gpu::texture surface, gpu::texture picture );

	void beams_forget ( beam_drawer& drawer, gpu::texture surface );

	bool beams_prepare ( beam_drawer& drawer );

	bool beams_draw ( beam_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count );

}