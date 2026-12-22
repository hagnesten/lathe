#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

#define PAINTING_TRIANGLES_MOST 4194304
#define PAINTING_CELL 2

namespace models {

	struct painting_ink {

		uint8_t parts [ 4 ] = { 255, 255, 255, 255 };

	};

	bool painting_same ( const painting_ink& a, const painting_ink& b );

	bool painting_apply ( model& made, const stock::list < painting_ink >& inks, const stock::list < int32_t >& point_of );

}