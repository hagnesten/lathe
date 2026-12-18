#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/picture/picture.h"

namespace image {

	enum class edge : int32_t {

		CLEAR,
		CLAMP,
		WRAP,
		MIRROR

	};

	void flip_rows ( picture& changed );

	void flip_columns ( picture& changed );

	bool rotate ( const picture& from, int32_t quarter_turns, picture& into );

	bool crop ( const picture& from, int32_t x, int32_t y, int32_t wide, int32_t high, picture& into );

	bool paste ( picture& onto, const picture& from, int32_t x, int32_t y );

	int32_t edge_index ( int32_t at, int32_t size, edge how );

	bool pad ( const picture& from, int32_t left, int32_t top, int32_t right, int32_t bottom, edge how, picture& into );

}