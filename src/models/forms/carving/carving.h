#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/forms/space/space.h"
#include "models/forms/facing/facing.h"

#define CARVE_DEPTH_MOST 512
#define CARVE_SIDES_MOST 65536
#define CARVE_NONE -1

namespace models {

	struct carve_plane {

		form_point facing;
		double away = 0.0;

	};

	struct carve_side {

		stock::list < form_corner > corners;
		carve_plane plane;

	};

	struct carve_node {

		carve_plane plane;
		int32_t ahead = CARVE_NONE;
		int32_t behind = CARVE_NONE;
		stock::list < carve_side > sides;

	};

	struct carve_tree {

		stock::list < carve_node > nodes;
		double close = 0.0;
		int32_t held = 0;

	};

	struct carve_split {

		stock::list < carve_side > level;
		stock::list < carve_side > level_back;
		stock::list < carve_side > ahead;
		stock::list < carve_side > behind;

	};

	bool carve ( const form_mesh& from, const form_mesh& with, bool keep_shared, form_mesh& out );

	bool carve_flat ( const form_mesh& from, const carve_plane& plane, form_mesh& out );

	void carve_sides ( const form_mesh& from, stock::list < carve_side >& out );

	void carve_mesh ( const stock::list < carve_side >& from, form_mesh& out );

	void carve_turn_side ( carve_side& side );

	void carve_cut ( const carve_plane& plane, const carve_side& side, double close, carve_split& out );

	bool carve_add ( carve_tree& tree, int32_t node, const stock::list < carve_side >& sides, int32_t depth );

	void carve_turn ( carve_tree& tree );

	void carve_clip ( const carve_tree& tree, int32_t node, const stock::list < carve_side >& sides, stock::list < carve_side >& out );

	void carve_clip_all ( carve_tree& tree, const carve_tree& with );

	void carve_all ( const carve_tree& tree, stock::list < carve_side >& out );

}