#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"

#define MODEL_VERTICES_MOST 16777216
#define MODEL_FLAT_NORMAL 0.000001f

namespace models {

	struct model_vertex {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

	};

	struct model_part {

		int32_t first_index = 0;
		int32_t index_count = 0;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float metal = 0.0f;
		float rough = 0.5f;
		stock::text material;
		int32_t image = -1;
		int32_t bumps = -1;
		int32_t finish = -1;
		float bump_scale = 1.0f;

	};

	struct model_image {

		int32_t source = -1;
		stock::text name;
		stock::list < uint8_t > bytes;

	};

	struct model {

		stock::list < model_vertex > vertices;
		stock::list < uint32_t > indices;
		stock::list < model_part > parts;
		stock::list < model_image > images;
		float low [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float high [ 3 ] = { 0.0f, 0.0f, 0.0f };

	};

	void model_bounds ( model& made );

	void model_normals ( model& made, int32_t first_vertex, int32_t first_index );

	void model_tangents ( model& made, int32_t first_vertex, int32_t first_index );

	void model_place ( model& made, int32_t first_vertex, const stock::matrix4& world );

	bool model_valid ( const model& made, stock::text& why );

}