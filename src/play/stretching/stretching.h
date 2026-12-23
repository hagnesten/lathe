#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"
#include "sdk/lathe/lathe.h"

#define STRETCHING_PIECES_MOST 256
#define STRETCHING_LEAST 0.001f

namespace play {

	struct stretching_piece {

		float low = 0.0f;
		float high = 0.0f;
		float from = 0.0f;
		float share = 1.0f;
		bool middle = false;

	};

	void stretching_pictures ( const world::world& in, const drawing_item& item, const drawing_frame& view, stock::list < code::module_picture >& out );

	void stretching_lay ( float size, float art, float first, float last, uint32_t fill, stock::list < stretching_piece >& out );

	void stretching_settle ( stock::list < stretching_piece >& pieces, float start, float size );

}