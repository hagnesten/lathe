#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"

#define SHROUD_WIDE 160
#define SHROUD_HIGH 90
#define SHROUD_BOXES 64
#define SHROUD_LEAST 0.004f
#define SHROUD_FRONTS 3
#define SHROUD_SAFETY 1.001f

namespace graphics {

	struct shroud_box {

		stock::vector3 middle;
		stock::vector3 sides [ 3 ];
		float weight = 0.0f;

	};

	struct shroud_slope {

		float start = 0.0f;
		float across = 0.0f;
		float up = 0.0f;

	};

	struct shroud_edge {

		float fronts [ SHROUD_FRONTS ] [ SHROUD_WIDE + 1 ] = { };
		float entry [ SHROUD_WIDE + 1 ] = { };
		float leave [ SHROUD_WIDE + 1 ] = { };

	};

	struct shroud {

		bool on = false;
		uint64_t key = 0;
		stock::vector3 eye;
		stock::vector3 rows [ 3 ];
		float lengths [ 3 ] = { };
		stock::vector3 ahead;
		stock::vector3 across;
		stock::vector3 up;
		stock::vector3 clip_turns [ 2 ];
		float clip_places [ 2 ] = { };
		stock::list < float > cells;
		stock::list < shroud_box > boxes;
		int32_t drawn = 0;

	};

	bool shrouding_begin ( shroud& state, const float* matrix, const float* eye );

	float shrouding_weight ( const shroud& state, const shroud_box& box );

	void shrouding_offer ( shroud& state, shroud_box& box );

	void shrouding_offer_core ( shroud& state, const float* model, stock::vector3 low, stock::vector3 high );

	shroud_slope shrouding_slope ( const shroud& state, stock::vector3 turn, float scale );

	float shrouding_at ( const shroud_slope& of, int32_t column, int32_t row );

	bool shrouding_span ( const shroud& state, const shroud_box& box, int32_t* low, int32_t* high );

	void shrouding_edge ( const shroud_slope* fronts, int32_t front_count, const shroud_slope* backs, int32_t back_count, int32_t row, int32_t first, int32_t last, shroud_edge& out );

	bool shrouding_draw ( shroud& state, const shroud_box& box );

	void shrouding_fill ( shroud& state );

	bool shrouding_hides ( const shroud& state, const float* middle, float radius );

}