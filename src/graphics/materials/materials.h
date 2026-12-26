#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/names/names.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/finishes/finishes.h"
#include "graphics/paints/paints.h"
#include "graphics/wind/wind.h"
#include "models/materials/materials.h"

#define MESH_MATERIAL_PICTURES 5
#define MATERIALS_MOST 4096
#define MATERIALS_VALUE_BYTES 160
#define MATERIALS_BUFFER_BYTES ( MATERIALS_VALUE_BYTES + WIND_VALUE_BYTES )

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct solid_batch;

	struct picture_cache;

	struct material_values {

		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float surface [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.0f };
		float glow [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float tiling [ 4 ] = { 1.0f, 1.0f, 0.0f, 0.0f };
		float coat [ 4 ] = { };
		float cloth [ 4 ] = { };
		float through [ 4 ] = { };
		float soft [ 4 ] = { };
		float glass [ 4 ] = { };
		float strand [ 4 ] = { };

	};

	static_assert ( sizeof ( material_values ) == MATERIALS_VALUE_BYTES, "the values are read as ten float4 by the shaders" );

	struct material_buffer {

		material_values look;
		wind_values wind;

	};

	static_assert ( sizeof ( material_buffer ) == MATERIALS_BUFFER_BYTES, "the wind follows the values" );

	struct material_slot {

		stock::name path;
		models::material look;
		stock::name pictures [ MATERIAL_PICTURES ];
		stock::list < stock::text > files;
		gpu::buffer values;
		material_buffer told;
		int32_t paint = -1;
		int32_t shift = -1;
		gpu::buffer paint_values;
		int32_t paint_room = 0;
		gpu::buffer over_values;
		gpu::bind_set painted;
		uint64_t painted_version = 0;
		uint32_t painted_filter = 0;
		uint32_t painted_pictures [ PAINTS_BOUND_MOST ] = { };
		uint64_t shared_key = 0;
		uint64_t version = 0;
		uint64_t owned = 0;
		uint64_t wind_key = 0;
		float across = 0.0f;
		float sway = 0.0f;
		float flutter = 0.0f;
		finish_look finish;
		bool finished = false;
		stock::name origin;
		stock::list < models::material_shared > given;
		bool gathered = false;
		bool linked = false;
		bool sent = false;
		bool failed = false;
		stock::text problem;

	};

	void materials_values ( const models::material& look, material_values& out );

	int32_t materials_file ( mesh_drawer& drawer, stock::name path );

	bool materials_room ( mesh_drawer& drawer );

	void materials_add ( mesh_drawer& drawer, material_slot& made );

	void materials_fill ( mesh_drawer& drawer, material_slot& made );

	void materials_drop ( mesh_drawer& drawer, const material_slot& one );

	void materials_remove ( mesh_drawer& drawer, int32_t at );

	bool materials_same ( const mesh_drawer& drawer, const material_slot& one, const models::material& look );

	void materials_claim ( mesh_drawer& drawer );

	void materials_repack ( mesh_drawer& drawer );

	void materials_wear ( mesh_drawer& drawer, material_slot& one, const models::material& look );

	void materials_show ( mesh_drawer& drawer, stock::name path, const models::material& look );

	int32_t materials_slot ( const mesh_drawer& drawer, stock::name path );

	int32_t materials_at ( const mesh_drawer& drawer, stock::name path );

	const material_slot* materials_find ( const mesh_drawer& drawer, stock::name path );

	int32_t materials_paint ( const mesh_drawer& drawer, stock::name path );

	bool materials_shows ( int32_t picture );

	void materials_gather ( mesh_drawer& drawer );

	bool materials_names ( const mesh_drawer& drawer, const material_slot& look, stock::name picture );

	void materials_watch ( mesh_drawer& drawer, int32_t width, int32_t height );

	void materials_rename ( const mesh_drawer& drawer, int32_t paint, const picture_cache& cache, models::material& look );

	stock::name materials_owned ( mesh_drawer& drawer, stock::name path, const picture_cache& cache );

	bool materials_upload ( mesh_drawer& drawer, gpu::commands list );

	bool materials_send ( mesh_drawer& drawer, gpu::commands list, const void* from, int32_t size, gpu::buffer& into );

	int32_t materials_reload ( mesh_drawer& drawer, const stock::text& path );

	void materials_end ( mesh_drawer& drawer );

	bool materials_glass ( const mesh_drawer& drawer, stock::name path );

	int32_t materials_blend ( const mesh_drawer& drawer, const mesh_item& item );

	bool materials_wall ( const mesh_drawer& drawer, stock::name path );

	uint64_t materials_walls ( const mesh_drawer& drawer, const solid_batch& standing, stock::list < bool >& out );

	bool materials_mirrored ( const mesh_item& item );

	int32_t materials_sides ( const mesh_drawer& drawer, const mesh_item& item );

	void materials_pictures ( const mesh_drawer& drawer, const material_slot* from, gpu::texture* out );

	gpu::bind_set materials_set ( mesh_drawer& drawer, stock::name path, bool casters_only );

	bool materials_sets ( mesh_drawer& drawer, const solid_batch& of, bool casters_only );

}