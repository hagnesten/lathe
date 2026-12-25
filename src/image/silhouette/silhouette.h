#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "image/picture/picture.h"

#define SILHOUETTE_SOLID 128

namespace image {

	struct silhouette_window {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct silhouette_island {

		int32_t start = 0;
		int32_t pixels = 0;

	};

	void silhouette_label ( const picture& from, const silhouette_window& window, stock::list < int32_t >& labels, stock::list < silhouette_island >& islands );

	bool silhouette_trace ( const picture& from, const silhouette_window& window, stock::list < stock::vector2 >& out );

	void silhouette_walk ( const stock::list < int32_t >& labels, const silhouette_window& window, int32_t label, int32_t start, stock::list < stock::vector2 >& out );

	float silhouette_off ( stock::vector2 point, stock::vector2 from, stock::vector2 to );

	void silhouette_keep ( const stock::list < stock::vector2 >& points, int32_t from, int32_t to, float tolerance, stock::list < uint8_t >& kept );

	void silhouette_simplify ( const stock::list < stock::vector2 >& points, float tolerance, stock::list < stock::vector2 >& out );

}