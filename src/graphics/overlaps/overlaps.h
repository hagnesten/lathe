#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define OVERLAPS_MOST 512
#define OVERLAPS_POSED 1.25f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct overlap_box {

		float low [ 2 ] = { 1.0e9f, 1.0e9f };
		float high [ 2 ] = { -1.0e9f, -1.0e9f };
		int32_t level = 0;
		bool glass = false;

	};

	void overlaps_box ( const mesh_drawer& drawer, const mesh_item& item, const float* matrix, overlap_box& out );

	bool overlaps_meet ( const overlap_box& a, const overlap_box& b );

	int32_t overlaps_level ( stock::list < overlap_box >& boxes );

	void overlaps_order ( mesh_drawer& drawer, const float* matrix );

}