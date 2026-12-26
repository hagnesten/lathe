#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define SOLIDS_COUNT 8
#define SOLIDS_SEGMENTS 32
#define SOLIDS_LEVELS 3
#define SOLIDS_POINT_BYTES 56
#define SOLIDS_POINT_TINT 48
#define SOLIDS_TINT_WHOLE 0x3C00
#define SOLIDS_CAPSULE_RADIUS 0.25f
#define SOLIDS_TORUS_RADIUS 0.375f
#define SOLIDS_TORUS_TUBE 0.125f

namespace graphics {

	enum class solid : int16_t {

		CUBE,
		SPHERE,
		PLANE,
		CYLINDER,
		CONE,
		CAPSULE,
		TORUS,
		CARD

	};

	struct solid_point {

		float position [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float uv [ 2 ] = { 0.0f, 0.0f };
		float tangent [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
		uint16_t tint [ 4 ] = { SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE, SOLIDS_TINT_WHOLE };

	};

	static_assert ( sizeof ( solid_point ) == SOLIDS_POINT_BYTES && __builtin_offsetof ( solid_point, tint ) == SOLIDS_POINT_TINT, "every mesh pipeline reads points of this shape" );

	struct solid_range {

		int32_t first_index = 0;
		int32_t index_count = 0;
		int32_t first_point = 0;
		int32_t point_count = 0;

	};

	struct solid_set {

		stock::list < solid_point > points;
		stock::list < uint32_t > indices;
		stock::list < uint32_t > corners;
		solid_range ranges [ SOLIDS_LEVELS ] [ SOLIDS_COUNT ];

	};

	void solids_build ( solid_set& out );

	bool solids_round ( solid shape );

	int32_t solids_segments ( int32_t level );

	float solids_flatness ( int32_t level );

	void solids_cube ( solid_set& out );

	void solids_sphere ( solid_set& out, int32_t segments );

	void solids_plane ( solid_set& out );

	void solids_disc ( solid_set& out, int32_t segments, float y, float ny );

	void solids_cylinder ( solid_set& out, int32_t segments );

	void solids_cone ( solid_set& out, int32_t segments );

	void solids_capsule ( solid_set& out, int32_t segments );

	void solids_torus ( solid_set& out, int32_t segments );

	void solids_card ( solid_set& out );

	void solids_weave ( solid_set& out, uint32_t first, int32_t rows, int32_t segments );

	void solids_quad ( solid_set& out, const float* corner, const float* across, const float* up, const float* normal );

	uint32_t solids_point ( solid_set& out, float x, float y, float z, float nx, float ny, float nz, float u, float v, float tx, float tz );

	void solids_triangle ( solid_set& out, uint32_t a, uint32_t b, uint32_t c );

	const char* solids_name ( solid shape );

	bool solids_find ( const char* name, solid& out );

}