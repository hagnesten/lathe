#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	struct avc_sides {

		bool left = false;
		bool above = false;
		bool corner = false;
		bool right = false;

	};

	struct avc_edges {

		int32_t line [ 25 ] = { };

		int32_t* middle ( );

	};

	void avc_edges_take ( avc_edges& to, const uint16_t* at, int32_t stride, int32_t side, const avc_sides& open );

	void avc_edges_soften ( avc_edges& in, const avc_sides& open );

	void avc_guess_block ( uint16_t* to, int32_t stride, int32_t side, int32_t mode, avc_edges& in, const avc_sides& open, int32_t half );

	int32_t avc_guess_slanted ( const int32_t* m, int32_t side, int32_t mode, int32_t x, int32_t y );

	int32_t avc_three ( const int32_t* at, int32_t step );

	void avc_guess_flat ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, int32_t value );

	void avc_guess_sloped ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, int32_t most );

	void avc_guess_copied ( uint16_t* to, int32_t stride, int32_t wide, int32_t high, bool down );

	int32_t avc_sum_left ( const uint16_t* at, int32_t stride, int32_t count );

	int32_t avc_sum_above ( const uint16_t* at, int32_t stride, int32_t count );

}