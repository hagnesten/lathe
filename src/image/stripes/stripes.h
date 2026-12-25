#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define STRIPES_ACROSS 320
#define STRIPES_DOWN 180
#define STRIPES_WAYS 4
#define STRIPES_EDGES 10
#define STRIPES_STEP 0.1f
#define STRIPES_DARK 0.8f
#define STRIPES_EVEN 1.5f
#define STRIPES_SHARE 0.25f

namespace image {

	struct stripe_edge {

		int32_t at = 0;
		bool rises = false;

	};

	struct stripe_look {

		float share = 0.0f;
		int32_t way = 0;

	};

	bool stripes_find ( const uint8_t* rgba, int32_t width, int32_t height, stripe_look& out );

	void stripes_light ( const uint8_t* rgba, int32_t width, int32_t height, stock::list < float >& out );

	void stripes_walk ( const stock::list < float >& light, int32_t x, int32_t y, int32_t way, stock::list < uint8_t >& marked );

	void stripes_edges ( const stock::list < float >& along, stock::list < stripe_edge >& out );

	int32_t stripes_even ( const stock::list < stripe_edge >& edges, int32_t from );

	bool stripes_harmful ( const stripe_look& look );

}