#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/curves/curves.h"

#define BENDING_SEEN 128

namespace workshop {

	struct curve_seen {

		world::curve shown;
		int32_t selected = -1;
		bool small = false;
		float top = 1.0f;
		float bottom = 0.0f;
		float edge [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float back [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float grid [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
		float line [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float mark [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct curve_editing {

		stock::text key;
		int32_t selected = -1;
		int32_t dragging = -1;
		bool moved = false;
		float top = 1.0f;
		float bottom = 0.0f;
		curve_seen seen [ BENDING_SEEN ];
		int32_t seen_count = 0;

	};

	stock::text bending_values ( const world::curve& from );

	void bending_start ( world::curve& into );

	int32_t bending_add ( world::curve& into, float at, float level );

	void bending_remove ( world::curve& into, int32_t index );

	float bending_top ( const world::curve& from );

	float bending_bottom ( const world::curve& from );

	float bending_round ( float value );

}