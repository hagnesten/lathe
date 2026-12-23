#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "models/model/model.h"
#include "models/trees/growing/growing.h"
#include "models/trees/recipes/recipes.h"

#define TREE_BARK_NAME "bark"
#define TREE_LEAVES_NAME "leaves"
#define TREE_CUTOUT 0.5f
#define TREE_LEAVES_KEPT 200.0f
#define TREE_CARD_FOLD 60.0f
#define TREE_CARD_HANG 0.35f

namespace models {

	struct tree_saving {

		float leaves = 1.0f;
		int32_t cards = 0;
		float twigs = 1.0f;
		int32_t skip = 1;
		int32_t sides = 0;

	};

	struct tree_cover {

		const tree_recipe* by = nullptr;
		const tree_grown* grown = nullptr;
		tree_saving saving;
		float bark_around = 1.0f;
		bool bent = false;

	};

	bool trees_load ( const stock::text& path, model& out, stock::text& why );

	bool trees_file ( const stock::text& path, tree_recipe& out, stock::text& why );

	bool trees_make ( const tree_recipe& by, const tree_asked& asked, const stock::text& folder, model& out, stock::text& why );

	bool trees_mesh ( const tree_recipe& by, const tree_grown& grown, int32_t level, model& out, stock::text& why );

	void trees_side_files ( const stock::text& path, stock::list < stock::text >& out );

	bool trees_rests_on ( const stock::text& full, const stock::text& changed );

	tree_saving trees_saving ( int32_t level );

	void trees_wood ( const tree_cover& with, const tree_wood& wood, model& out );

	void trees_ring ( const tree_cover& with, const tree_wood& wood, const tree_ring& ring, float slope, int32_t sides, float far, model& out );

	void trees_tip ( const tree_cover& with, const tree_wood& wood, int32_t sides, model& out );

	void trees_leaf ( const tree_cover& with, const tree_leaf& leaf, model& out );

	model_sway trees_sway ( const tree_grown& in, const tree_wood& wood, float along, float height );

	bool trees_pictures ( const tree_recipe& by, const stock::text& folder, bool leaves, model& out, stock::text& why );

	int32_t trees_picture ( const char* name, const image::picture& painted, model& out );

	void trees_vertex ( model& out, stock::vector3 place, stock::vector3 normal, float u, float v, const model_sway& sway );

}