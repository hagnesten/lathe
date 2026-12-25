#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/binding/binding.h"
#include "models/model/model.h"
#include "models/usd/scene/scene.h"

#define SHAPES_AROUND 32
#define SHAPES_UP 16
#define SHAPES_UV_NAMES 4

namespace models {

	enum class spread : uint8_t {

		NONE,
		WHOLE,
		FACE,
		POINT,
		CORNER

	};

	struct shape_values {

		usd_value values;
		stock::list < int32_t > indices;
		spread over = spread::NONE;

		int32_t at ( int32_t point, int32_t corner, int32_t face ) const;

	};

	struct shape_ring {

		float around = 0.0f;
		float along = 0.0f;
		float out = 0.0f;
		float up = 0.0f;

	};

	bool shapes_values ( const usd_scene& in, const stage_prim& prim, const char* name, int32_t width, shape_values& out );

	stock::text shapes_uv_name ( const usd_scene& in, const stage_prim& prim, const stock::text& wanted );

	void shapes_clear ( usd_scene& in );

	int32_t shapes_tint ( gathering& shape, const shape_values& colors, int32_t color, const shape_values& opacity, int32_t open );

	bool shapes_faces ( usd_scene& in, int32_t prim, model& out, stock::text& why );

	void shapes_parts ( usd_scene& in, int32_t prim, int32_t faces, stock::list < int32_t >& looks, model& out );

	int32_t shapes_axis ( const usd_scene& in, const stage_prim& prim );

	void shapes_ring_point ( gathering& shape, const shape_ring& ring, int32_t step, int32_t axis );

	void shapes_turned ( gathering& shape, const stock::list < shape_ring >& rings, int32_t axis );

	void shapes_solid ( usd_scene& in, int32_t prim, model& out );

	bool shapes_build ( usd_scene& in, const scene_placed& placed, model& out, stock::text& why );

	const scene_placed* shapes_skeleton ( const usd_scene& in, int32_t prim );

	bool shapes_skin ( usd_scene& in, const scene_placed& placed, int32_t points, model& out, binding& made, stock::text& why );

	bool shapes_morphs ( usd_scene& in, scene_placed& placed, int32_t base, const stock::matrix4& at, bool bound, model& out, stock::text& why );

}