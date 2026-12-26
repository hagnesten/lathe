#pragma once

#include "graphics/baked/shapes/shapes.h"
#include "graphics/solids/solids.h"
#include "gpu/handles/handles.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/names/names.h"

#define SHOWING_FILES_MOST 4
#define SHOWING_IDLE 120
#define SHOWING_NONE -1
#define SHOWING_CORNERS_MOST 0x00FFFFFF

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;

	struct shown_bake {

		stock::name file;
		uint64_t version = 0;
		uint64_t asked = 0;
		kept_light light;
		stock::list < stock::name > shapes;
		stock::list < bool > refused;
		int64_t corners = 0;
		gpu::buffer points;
		gpu::texture picture;
		bool failed = false;
		bool uploaded = false;

	};

	struct showing_state {

		stock::list < shown_bake > files;
		solid_set solids;
		uint64_t versions = 0;
		gpu::buffer no_points;
		gpu::buffer points;
		gpu::texture picture;
		stock::list < uint64_t > lamps;
		stock::list < baked_grid > grids;
		int64_t corners = 0;
		float strength = 0.0f;
		int32_t points_binding = -1;
		int32_t picture_binding = -1;

	};

	bool showing_begin ( mesh_drawer& drawer );

	void showing_end ( mesh_drawer& drawer );

	int32_t showing_find ( mesh_drawer& drawer, stock::name file );

	void showing_read ( mesh_drawer& drawer, stock::name file, shown_bake& out );

	void showing_take ( mesh_drawer& drawer, stock::name file, mesh_item& item );

	bool showing_model ( mesh_drawer& drawer, shown_bake& one, int32_t shape );

	bool showing_upload ( mesh_drawer& drawer, gpu::commands list );

	void showing_let_go ( mesh_drawer& drawer );

	void showing_drop ( mesh_drawer& drawer, shown_bake& one );

	void showing_pick ( mesh_drawer& drawer, stock::name file, float strength );

	bool showing_holds ( const showing_state& state, uint64_t lamp );

	bool showing_rests_on ( const mesh_drawer& drawer, const shown_bake& one, const stock::text& full );

	int32_t showing_reload ( mesh_drawer& drawer, const stock::text& full );

}