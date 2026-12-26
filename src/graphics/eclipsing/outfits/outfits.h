#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/palettes/palettes.h"
#include "graphics/repeats/repeats.h"
#include "graphics/sampling/sampling.h"

#define OUTFITS_PAINTING -1000000
#define OUTFITS_STORES_MOST 4

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;

	extern const char* const outfits_source;

	struct outfit_store {

		gpu::buffer values;
		gpu::bind_set set;
		uint64_t key = 0;
		uint64_t frame = 0;
		int32_t room = 0;

	};

	struct outfit_state {

		gpu::shader vertex;
		gpu::shader pixel;
		sampled_pipeline mesh;
		outfit_store stores [ OUTFITS_STORES_MOST ];
		gpu::bind_set set;
		stock::list < int32_t > runs;
		stock::list < int32_t > looks;
		stock::list < int32_t > places;
		stock::list < uint32_t > named;
		stock::list < material_buffer > sending;
		stock::list < gpu::view > views;
		bool ready = false;

	};

	bool outfits_begin ( mesh_drawer& drawer, stock::text& problem );

	void outfits_end ( gpu::device on, outfit_state& state );

	bool outfits_plain ( const mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of );

	bool outfits_beside ( const repeat_draw& a, const repeat_draw& b );

	int32_t outfits_look ( mesh_drawer& drawer, const mesh_item* items, const repeat_draw& of );

	void outfits_gather ( mesh_drawer& drawer, const mesh_item* items, const repeat_state& groups );

	bool outfits_send ( mesh_drawer& drawer, gpu::commands list );

	bool outfits_use ( mesh_drawer& drawer, gpu::commands list );

}