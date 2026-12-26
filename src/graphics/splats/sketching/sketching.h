#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "models/splats/cloud/cloud.h"

#define SKETCHING_FINER 2
#define SKETCHING_DOTS_MOST 300000
#define SKETCHING_EDGE 0.94f
#define SKETCHING_REACH 8.0f
#define SKETCHING_SOFT 0.25f

namespace graphics {

	struct sketch_view {

		stock::vector3 right;
		stock::vector3 up;
		stock::vector3 toward;
		float middle [ 2 ] = { };
		float scale = 1.0f;
		float wider = 1.0f;
		int32_t side = 0;

	};

	bool sketching_view ( const models::splat_cloud& cloud, int32_t side, sketch_view& out );

	bool sketching_draw ( const models::splat_cloud& cloud, int32_t side, image::picture& out );

	void sketching_dot ( const models::splat_cloud& cloud, const models::cloud_dot& dot, const sketch_view& view, stock::list < float >& into );

	bool sketching_settle ( const stock::list < float >& from, int32_t side, image::picture& out );

}