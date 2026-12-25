#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

#define PAINTING_TONES 256

namespace models {

	struct painting_ink {

		uint8_t parts [ 4 ] = { 255, 255, 255, 255 };

	};

	bool painting_same ( const painting_ink& a, const painting_ink& b );

	stock::vector4 painting_light ( const float* shown, int32_t width );

	bool painting_apply ( model& made, const stock::list < painting_ink >& inks, const stock::list < int32_t >& point_of );

}