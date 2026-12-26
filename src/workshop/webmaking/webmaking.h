#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "animation/webs/webs.h"
#include "image/picture/picture.h"
#include "image/silhouette/silhouette.h"

#define WEBMAKING_SEEN 8
#define WEBMAKING_COARSER 1.5f
#define WEBMAKING_EDGE_MOST 512
#define WEBMAKING_POINTS_MOST 1024
#define WEBMAKING_SMALLEST 9
#define WEBMAKING_PARTS 8.0f
#define WEBMAKING_ISLANDS_MOST 64
#define WEBMAKING_ROWS 0.8660254f

namespace workshop {

	struct webmaking_wish {

		float tolerance = 2.0f;
		int32_t margin = 1;
		float spacing = 0.0f;
		float stretch = 1.0f;

	};

	void webmaking_spread ( stock::list < uint8_t >& cells, int32_t width, int32_t height, int32_t reach );

	bool webmaking_mask ( const image::picture& from, const image::silhouette_window& window, int32_t reach, image::picture& out );

	bool webmaking_island ( const stock::list < stock::vector2 >& traced, float tolerance, int32_t width, int32_t height, animation::web& out );

	void webmaking_divide ( animation::web& of, float spacing );

	float webmaking_edge ( const animation::web& of, const stock::list < animation::web_side >& sides, stock::vector2 at );

	void webmaking_fill ( animation::web& of, float spacing );

	bool webmaking_outline ( const image::picture& from, const image::silhouette_window& window, const webmaking_wish& wish, animation::web& out, stock::text& why );

}