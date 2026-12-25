#pragma once

#include "graphics/air/painting/painting.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "image/picture/picture.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"

#define SURROUNDS_SIDE 128
#define SURROUNDS_FACES 6
#define SURROUNDS_MIPS 8
#define SURROUNDS_ROUGHS 5
#define SURROUNDS_LIT_MIP 3
#define SURROUNDS_PARTS 3
#define SURROUNDS_MOST 16
#define SURROUNDS_ROOM 4
#define SURROUNDS_SLOTS_MOST 32
#define SURROUNDS_BRUSHES 4
#define SURROUNDS_ROW_FLOATS 24
#define SURROUNDS_BOUNCES_MOST 8
#define SURROUNDS_PATIENCE 32
#define SURROUNDS_NEAR 0.02f
#define SURROUNDS_FAR 2000.0f

namespace graphics {

	struct mesh_drawer;

	struct mesh_light;

	struct scene_view;

	struct surround_item {

		uint64_t id = 0;
		float place [ 3 ] = { };
		float inward [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		float half [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float soft = 0.5f;
		float strength = 1.0f;
		float light = 1.0f;
		int32_t bounces = 2;
		bool live = false;
		stock::name picture;
		float turn = 0.0f;

	};

	struct surround_room {

		surround_item of;
		int32_t slot = 0;
		bool known = false;

	};

	struct surround_slot {

		uint64_t id = 0;
		uint64_t key = 0;
		int64_t used = 0;
		bool known = false;
		bool refused = false;
		bool busy = false;
		int32_t round = 0;
		gpu::view levels [ SURROUNDS_MIPS ];
		gpu::view roughs [ SURROUNDS_ROUGHS ];
		gpu::view lit;
		gpu::view whole;
		gpu::bind_set smaller [ SURROUNDS_MIPS ];
		gpu::bind_set spread;
		gpu::bind_set gathered;

	};

	struct surround_shelf {

		gpu::device on;
		gpu::shader vertex;
		air_brush brushes [ SURROUNDS_BRUSHES ];
		gpu::sampler filter;
		gpu::texture faces;
		gpu::texture depth;
		gpu::view sides [ SURROUNDS_FACES ];
		int32_t faces_slot = -1;
		gpu::bind_set seen;
		gpu::texture pictures;
		int32_t room = 0;
		stock::list < surround_slot > slots;
		stock::list < surround_room > rooms;
		int32_t current = -1;
		int32_t face = 0;
		int32_t turn = 0;
		int64_t uses = 0;
		int64_t drawn = 0;
		stock::text problem;

	};

	extern const char* const surrounds_source;

	bool surrounds_begin ( surround_shelf& shelf, gpu::device on );

	void surrounds_end ( surround_shelf& shelf );

	void surrounds_slot_drop ( surround_shelf& shelf, surround_slot& which );

	gpu::view surrounds_view ( const surround_shelf& shelf, int32_t layer, int32_t mip, int32_t mips );

	gpu::bind_set surrounds_set ( const surround_shelf& shelf, int32_t brush, gpu::view from );

	bool surrounds_slot_make ( surround_shelf& shelf, int32_t at );

	bool surrounds_grow ( mesh_drawer& drawer, int32_t room );

	int32_t surrounds_slot_of ( surround_shelf& shelf, uint64_t id );

	float surrounds_away ( const surround_item& one );

	int32_t surrounds_others ( const surround_shelf& shelf );

	bool surrounds_choose ( mesh_drawer& drawer, const stock::list < surround_item >& from, uint32_t sees );

	uint64_t surrounds_key ( const mesh_drawer& drawer, const scene_view& view, const surround_item& one );

	bool surrounds_face ( mesh_drawer& drawer, gpu::commands list, const scene_view& view, const surround_item& one, mesh_light& light );

	bool surrounds_paint ( surround_shelf& shelf, gpu::commands list, const surround_slot& slot, bool looked );

	void surrounds_turn ( image::picture& panorama, int32_t steps );

	bool surrounds_load ( mesh_drawer& drawer, gpu::commands list, const surround_item& one, int32_t at, int32_t steps, stock::text& problem );

	bool surrounds_pictured ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, surround_room& room, bool& went );

	bool surrounds_step ( mesh_drawer& drawer, gpu::commands list, const scene_view& view, mesh_light& light, int32_t which, bool& went );

	bool surrounds_draw ( mesh_drawer& drawer, gpu::commands list, scene_view& view );

	int64_t surrounds_bytes ( const mesh_light& light );

	void surrounds_write ( const mesh_drawer& drawer, const mesh_light& light, float* into );

}