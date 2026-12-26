#pragma once

#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/essentials/integers/integers.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"
#include "graphics/eclipsing/reaching/reaching.h"

#define SHELF_CELL 128
#define SHELF_SMALL 2048
#define SHELF_LARGE 4096
#define SHELF_SMALL_AREA 4194304ll
#define SHELF_LARGEST 1024
#define SHELF_FACES 6
#define SHELF_POSED_REACH 2.0f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_lamp;

	struct mesh_light;

	struct solid_batch;

	struct lamp_tile {

		float matrix [ 16 ] = { };
		float place [ 4 ] = { };

	};

	struct shelf_spot {

		uint64_t owner = 0;
		int32_t left = 0;
		int32_t top = 0;
		int32_t size = 0;
		uint64_t used = 0;
		uint64_t standing_from = 0;
		uint64_t standing = 0;
		shadow_kept drawn;

	};

	struct shelf_caster {

		float middle [ 3 ] = { };
		float radius = 0.0f;
		uint32_t layers = 0;
		uint64_t key = 0;

	};

	struct lamp_shelf {

		gpu::texture color;
		gpu::texture depth;
		int32_t made = 0;
		int32_t size = 0;
		int32_t shift = 0;
		stock::list < shelf_spot > spots;
		stock::list < int32_t > cells;
		stock::lookup owners;
		stock::list < int32_t > taken;
		stock::list < shelf_caster > casters;
		uint64_t pass = 0;

	};

	uint64_t shelves_owner ( const mesh_lamp& lamp, int32_t at, int32_t face );

	int32_t shelves_wanted ( const mesh_lamp& lamp, const float* eye, float sharp );

	int64_t shelves_area ( const mesh_light& light, const float* eye, float sharp, int32_t largest, int32_t shift );

	void shelves_resize ( lamp_shelf& shelf, int32_t size );

	void shelves_free ( lamp_shelf& shelf, int32_t spot );

	int32_t shelves_place ( lamp_shelf& shelf, uint64_t owner, int32_t size );

	void shelves_lay ( lamp_shelf& shelf, mesh_light& light, const float* eye, float sharp );

	float shelves_reach ( const mesh_drawer& drawer, const mesh_item& item, float* middle );

	bool shelves_ready ( mesh_drawer& drawer );

	void shelves_casters ( mesh_drawer& drawer, const mesh_light& light, const mesh_item* items, int32_t count );

	void shelves_standing ( const mesh_drawer& drawer, const mesh_light& light, const mesh_lamp& lamp, const solid_batch& standing, uint64_t* keys );

	bool shelves_draw ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const float* view_projection, const float* eye, float pixels_high, const solid_batch* standing, const mesh_item* items, int32_t count );

	void shelves_drop ( mesh_drawer& drawer );

}