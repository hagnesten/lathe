#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "models/finishing/finishing.h"
#include "models/materials/materials.h"
#include "shade/program/program.h"

#define FINISHES_PICTURES ( 6 + FINISHING_STICKERS )
#define FINISHES_VALUE_BYTES 208
#define FINISHES_BUDGET ( 256ll << 20 )
#define FINISHES_FRAME_MOST 16
#define FINISHES_VALUE_ALIGNMENT 256
#define FINISHES_EDGE_LEAST 0.001f
#define FINISHES_SPECKS_APART 256u

namespace graphics {

	struct mesh_drawer;

	struct material_slot;

	extern const char* const finishes_shader_source;

	struct finish_values {

		float base_color [ 4 ] = { };
		float base [ 4 ] = { };
		float paint_color [ 4 ] = { };
		float paint [ 4 ] = { };
		float across [ 4 ] = { };
		float down [ 4 ] = { };
		float worn [ 4 ] = { };
		float places [ FINISHING_STICKERS ] [ 4 ] = { };
		float scrapes [ 4 ] = { };
		float stuck [ 4 ] = { };

	};

	static_assert ( sizeof ( finish_values ) == FINISHES_VALUE_BYTES, "a finish is read as float4 values by its shader" );

	struct finish_look {

		models::finishing asked;
		models::material paint;
		gpu::texture color;
		gpu::texture surface;
		int64_t bytes = 0;
		uint64_t used = 0;
		bool wanted = false;

	};

	struct finish_drawer {

		gpu::shader vertex;
		gpu::shader pixel;
		gpu::shader shrink_pixel;
		gpu::bind_layout layouts [ 4 ];
		gpu::pipeline pipeline;
		gpu::pipeline shrink;
		int32_t pictures [ FINISHES_PICTURES ] = { };
		int32_t repeat = 0;
		int32_t clamp = 0;
		int32_t values = 0;
		int64_t bytes = 0;
		int64_t budget = FINISHES_BUDGET;
		int32_t baked = 0;

	};

	bool finishes_begin ( mesh_drawer& drawer, gpu::format color );

	gpu::pipeline finishes_pipeline ( mesh_drawer& drawer, gpu::shader pixel, gpu::format color );

	void finishes_end ( mesh_drawer& drawer );

	void finishes_fill ( mesh_drawer& drawer, material_slot& made );

	void finishes_drop ( mesh_drawer& drawer, finish_look& look );

	void finishes_forget ( mesh_drawer& drawer, gpu::texture which );

	int64_t finishes_bytes ( int32_t size );

	bool finishes_make_room ( mesh_drawer& drawer, int64_t bytes );

	int32_t finishes_oldest ( const mesh_drawer& drawer );

	void finishes_gather ( mesh_drawer& drawer, const material_slot& one );

	void finishes_values ( const material_slot& from, bool worn, finish_values& out );

	bool finishes_bake ( mesh_drawer& drawer, gpu::commands list );

	bool finishes_make ( mesh_drawer& drawer, material_slot& one, int32_t size );

	gpu::bind_set finishes_set ( mesh_drawer& drawer, const gpu::view* pictures, const gpu::upload_slice& values );

	bool finishes_paint ( mesh_drawer& drawer, gpu::commands list, material_slot& one, int32_t size );

	bool finishes_pass ( mesh_drawer& drawer, gpu::commands list, const finish_look& into, int32_t mip, int32_t size, gpu::pipeline by, gpu::bind_set from );

	bool finishes_shrink ( mesh_drawer& drawer, gpu::commands list, const finish_look& of, int32_t mip, int32_t size, const gpu::upload_slice& values );

}