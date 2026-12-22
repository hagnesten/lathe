#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/containers/list/list.h"

#define WEBP_OPAQUE 0xFF000000u

namespace image {

	enum class webp_transform_kind : int32_t {

		PREDICTION,
		COLOR,
		GREEN,
		PALETTE

	};

	struct webp_transform {

		webp_transform_kind kind = webp_transform_kind::PREDICTION;
		int32_t bits = 0;
		int32_t width = 0;
		stock::list < uint32_t > values;

	};

	bool webp_transform_read ( stock::inflate_bits& bits, int32_t width, int32_t height, webp_transform& out );

	void webp_transform_undo ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels );

	void webp_undo_prediction ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels );

	void webp_undo_color ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels );

	void webp_undo_palette ( const webp_transform& transform, int32_t height, stock::list < uint32_t >& pixels );

	uint32_t webp_guess ( int32_t mode, uint32_t left, const uint32_t* above );

	uint32_t webp_add ( uint32_t a, uint32_t b );

	uint32_t webp_average ( uint32_t a, uint32_t b );

	uint32_t webp_nearer ( uint32_t left, uint32_t above, uint32_t corner );

	uint32_t webp_slope ( uint32_t left, uint32_t above, uint32_t corner );

	uint32_t webp_half_slope ( uint32_t middle, uint32_t corner );

	int32_t webp_shift ( uint32_t factor, uint32_t channel );

}