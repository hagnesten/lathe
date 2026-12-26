#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/batches/batches.h"
#include "graphics/materials/materials.h"
#include "graphics/sampling/sampling.h"

#define PALETTES_LOOKS_MOST BATCH_MATERIALS_MOST
#define PALETTES_PICTURES_MOST ( PALETTES_LOOKS_MOST * MESH_MATERIAL_PICTURES )
#define PALETTES_ROOM_LEAST 64
#define PALETTES_STORES_MOST 4

namespace graphics {

	struct mesh_drawer;

	extern const char* const palettes_single_source;

	extern const char* const palettes_chosen_source;

	extern const char* const palettes_table_source;

	extern const char* const palettes_pixel_source;

	static_assert ( PALETTES_PICTURES_MOST == 5120, "the shaders declare this many pictures" );

	static_assert ( MATERIALS_BUFFER_BYTES == 192, "a look is read as twelve float4 by the shaders" );

	struct palette_store {

		uint64_t batch = 0;
		uint64_t frame = 0;
		uint64_t sent = 0;
		gpu::buffer values;
		gpu::bind_set set;
		int32_t room = 0;
		int32_t count = 0;
		uint32_t filter = 0;
		stock::list < uint32_t > pictures;

	};

	struct palette_state {

		gpu::shader vertex;
		gpu::shader pixel;
		gpu::bind_layout layout;
		sampled_pipeline mesh;
		int32_t looks_slot = -1;
		int32_t pictures_slot = -1;
		int32_t filter_slot = -1;
		bool ready = false;
		bool apart = false;
		palette_store stores [ PALETTES_STORES_MOST ];
		stock::list < material_buffer > sending;
		stock::list < gpu::view > views;
		stock::list < bool > merged;
		int32_t looks_sent = 0;
		int32_t sets_made = 0;

	};

	bool palettes_begin ( mesh_drawer& drawer, gpu::format color, gpu::format depth );

	void palettes_end ( mesh_drawer& drawer );

	palette_store* palettes_find ( palette_state& state, const solid_batch& of );

	bool palettes_send ( mesh_drawer& drawer, gpu::commands list, const solid_batch& of );

	int32_t palettes_merge ( mesh_drawer& drawer, const solid_batch& of );

	gpu::bind_set palettes_set ( mesh_drawer& drawer, const solid_batch& of );

}