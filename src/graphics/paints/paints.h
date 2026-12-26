#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/sampling/sampling.h"
#include "models/materials/materials.h"
#include "models/wires/weaving/weaving.h"
#include "shade/program/program.h"

#define PAINTS_MOST 256
#define PAINTS_PICTURES_MOST 8
#define PAINTS_BOUND_MOST 32
#define PAINTS_VALUE_BYTES_MOST 1024
#define PAINTS_CODE_BYTES_MOST 262144
#define PAINTS_SURFACE "built-in surface.shade"
#define HOLES_KINDS 3

namespace graphics {

	struct mesh_drawer;

	struct material_slot;

	extern const char* const paints_surface_source;

	extern const char* const paints_plain_source;

	struct paint_knob {

		stock::text name;
		int32_t offset = 0;
		int32_t count = 0;
		bool color = false;
		float usual [ 4 ] = { };

	};

	struct paint_picture {

		stock::text name;
		int32_t binding = 0;
		bool shown = true;
		stock::text usual;
		int32_t row_bytes = 0;

	};

	enum class paint_use : uint8_t {

		MESH,
		LIQUID,
		DECAL,
		GLAZE

	};

	enum class hole_kind : uint8_t {

		MESH,
		STANDING,
		SKINNED

	};

	struct paint_ask {

		stock::text code;
		stock::text shading;
		bool layered = false;
		bool holed = false;
		bool traced = false;
		bool walked = false;

	};

	struct paint_program {

		stock::text root;
		paint_ask asked;
		stock::list < stock::text > files;
		stock::list < stock::text > names;
		stock::list < paint_knob > knobs;
		stock::list < paint_picture > pictures;
		int32_t value_bytes = 0;
		int32_t value_binding = -1;
		stock::list < models::wire_usual > usual;
		stock::text woven_problem;
		uint64_t woven_at = 0;
		shade::result made;
		shade::result met;
		shade::result hole;
		bool timed = false;
		stock::text problem;

	};

	struct paint_pipeline {

		const sampled_pipeline* plain = nullptr;
		sampled_pipeline own;

	};

	struct paint_slot {

		paint_program program;
		gpu::shader pixel;
		gpu::shader met;
		gpu::shader hole;
		gpu::pipeline holes [ HOLES_KINDS ];
		gpu::bind_layout layout;
		stock::list < paint_pipeline > pipelines;
		uint64_t version = 0;
		stock::text problem;

	};

	bool paints_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source );

	void paints_say ( paint_program& out, const stock::text& named, const stock::text& built_in );

	bool paints_file_read ( paint_program& into, const stock::text& path, stock::text& source );

	bool paints_part ( void* given, const stock::text& path, stock::text& source );

	bool paints_weave ( paint_program& into, models::wire_use use, stock::text& source );

	void paints_usual ( paint_program& into );

	const stock::text& paints_picture ( const models::material& look, const paint_picture& of );

	bool paints_learn ( paint_program& into );

	paint_ask paints_ask ( const models::material& look );

	bool paints_same ( const paint_ask& one, const paint_ask& other );

	const stock::text& paints_named ( const paint_ask& of );

	stock::text paints_source ( const paint_ask& ask, paint_use as, const char* met );

	bool paints_compile ( const stock::text& root, const paint_ask& ask, paint_use as, paint_program& out );

	int32_t paints_file ( mesh_drawer& drawer, const models::material& look );

	bool paints_needed ( const models::material& look );

	int32_t paints_find ( const mesh_drawer& drawer, const models::material& look );

	int32_t paints_add ( mesh_drawer& drawer, paint_program& read );

	void paints_fill ( mesh_drawer& drawer, paint_slot& made, paint_program& read );

	void paints_drop ( mesh_drawer& drawer, paint_slot& from );

	int32_t paints_reload ( mesh_drawer& drawer, const stock::text& path );

	void paints_unmet ( mesh_drawer& drawer );

	void paints_end ( mesh_drawer& drawer );

	void paints_values ( const paint_program& of, const models::material& look, stock::list < uint8_t >& out );

	sampled_pipeline& paints_pipeline ( paint_slot& from, const sampled_pipeline& plain );

	gpu::pipeline paints_take ( mesh_drawer& drawer, int32_t paint, sampled_pipeline& plain );

	bool paints_use ( mesh_drawer& drawer, gpu::commands list, int32_t paint, sampled_pipeline& plain );

	gpu::bind_set paints_set ( mesh_drawer& drawer, material_slot& look, const gpu::texture* pictures, gpu::sampler filter );

}