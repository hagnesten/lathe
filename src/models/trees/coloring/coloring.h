#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "models/trees/recipes/recipes.h"

#define TREE_PICTURE 256
#define TREE_PICTURE_EDGE 0.012f
#define TREE_STEM_WIDE 0.008f
#define TREE_SHOOTS 4
#define TREE_SHOOTS_BELOW 0.3f
#define TREE_BUMP_DEEP 5.0f

namespace models {

	struct tree_sprig_leaf {

		float x = 0.0f;
		float y = 0.0f;
		float along_x = 0.0f;
		float along_y = 1.0f;
		float length = 0.0f;
		float mix = 0.0f;
		float bright = 1.0f;

	};

	struct tree_sprig_stem {

		float x = 0.0f;
		float y = 0.0f;
		float along_x = 0.0f;
		float along_y = 1.0f;
		float length = 0.0f;
		float wide = TREE_STEM_WIDE;

	};

	struct tree_sprig {

		stock::list < tree_sprig_stem > stems;
		stock::list < tree_sprig_leaf > leaves;

	};

	bool coloring_leaf ( const tree_recipe& by, image::picture& out );

	void coloring_sprig ( const tree_recipe& by, tree_sprig& out );

	void coloring_shoots ( const tree_recipe& by, tree_sprig& out );

	float coloring_room ( const tree_recipe& by, const tree_sprig_leaf& leaf );

	void coloring_stem_paint ( const tree_recipe& by, const tree_sprig_stem& stem, stock::list < float >& inks );

	void coloring_leaf_paint ( const tree_recipe& by, const tree_sprig_leaf& leaf, stock::list < float >& inks );

	float coloring_leaf_wide ( tree_leaf_shape shape, float along );

	bool coloring_bark ( const tree_recipe& by, image::picture& color, image::picture& bumps );

	float coloring_bark_high ( const tree_recipe& by, float x, float y, float& dark );

	float coloring_noise ( float x, float y, int32_t across, int32_t up, uint32_t seed );

	float coloring_clouds ( float x, float y, int32_t across, int32_t up, uint32_t seed );

	float coloring_plates ( float x, float y, int32_t across, int32_t up, uint32_t seed );

	uint32_t coloring_hash ( int32_t x, int32_t y, uint32_t seed );

	float coloring_drawn ( int32_t x, int32_t y, uint32_t seed );

	uint8_t coloring_byte ( float value );

}