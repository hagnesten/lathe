#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "image/blocks/astc/squares/squares.h"
#include "image/blocks/modes/modes.h"

namespace image {

	enum class block_kind : int32_t {

		COLOR,
		COLOR_CUT,
		COLOR_ALPHA,
		ONE,
		TWO,
		BRIGHT,
		BRIGHT_BELOW,
		FINE,
		HALVES,
		HALVES_ALPHA,
		SQUARES,
		COUNT

	};

	int32_t packing_block_bytes ( block_kind kind );

	int64_t packing_bytes ( block_kind kind, int32_t width, int32_t height );

	bool packing_is_bright ( block_kind kind );

	void packing_block ( const picture& from, block_kind kind, effort care, const square_shapes& shapes, int32_t x, int32_t y, uint8_t* out );

	void packing_rows ( const picture& from, block_kind kind, effort care, int32_t first, int32_t count, uint8_t* out );

	bool packing_pack ( const picture& from, block_kind kind, effort care, stock::list < uint8_t >& out );

	void packing_unblock ( const uint8_t* from, block_kind kind, uint16_t* rgba );

}