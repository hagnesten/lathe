#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define SOLIDS_COUNT 6
#define SOLIDS_SEGMENTS 32
#define SOLIDS_RINGS 16
#define SOLIDS_POINT_BYTES 48

namespace graphics {

	enum class solid : int32_t {

		CUBE,
		SPHERE,
		PLANE,
		CYLINDER,
		CONE,
		CARD

	};

	struct solid_point {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };

	};

	struct solid_range {

		int32_t first_index = 0;
		int32_t index_count = 0;

	};

	struct solid_set {

		stock::list < solid_point > points;
		stock::list < uint32_t > indices;
		solid_range ranges [ SOLIDS_COUNT ];

	};

	void solids_build ( solid_set& out );

	void solids_cube ( solid_set& out );

	void solids_sphere ( solid_set& out );

	void solids_plane ( solid_set& out );

	void solids_cylinder ( solid_set& out );

	void solids_cone ( solid_set& out );

	void solids_card ( solid_set& out );

	void solids_quad ( solid_set& out, const float* corner, const float* across, const float* up, const float* normal );

	uint32_t solids_point ( solid_set& out, float x, float y, float z, float nx, float ny, float nz );

	void solids_triangle ( solid_set& out, uint32_t a, uint32_t b, uint32_t c );

	const char* solids_name ( solid shape );

	bool solids_find ( const char* name, solid& out );

}