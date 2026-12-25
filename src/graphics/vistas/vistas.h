#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"

#define VISTAS_ACROSS 16
#define VISTAS_DOWN 9
#define VISTAS_HEIGHT 10.0f
#define VISTAS_NEAR 0.1f
#define VISTAS_FIELD 60.0f
#define VISTAS_CORNERS_MOST 10
#define VISTAS_SIDES 5
#define VISTAS_KEY { -0.25f, 0.8f, 0.55f }
#define VISTAS_TOWARD { 0.55f, 0.42f, 0.75f }

namespace graphics {

	enum class vista_way : uint8_t {

		AROUND,
		FACING,
		LEVEL,
		SEAT

	};

	struct vista_seat {

		int32_t piece = -1;
		float field = VISTAS_FIELD;
		float near = VISTAS_NEAR;
		float height = 0.0f;
		float shift [ 2 ] = { 0.0f, 0.0f };
		float behind [ 4 ] = { 0.09f, 0.1f, 0.12f, 1.0f };

	};

	struct vista_sky {

		int32_t piece = -1;
		float top [ 4 ] = { 0.22f, 0.4f, 0.75f, 1.0f };
		float horizon [ 4 ] = { 0.65f, 0.74f, 0.85f, 1.0f };
		float ground [ 4 ] = { 0.25f, 0.23f, 0.21f, 1.0f };
		float intensity = 1.0f;

	};

	struct vista {

		vista_way way = vista_way::AROUND;
		vista_seat seat;
		vista_seat level = { .height = VISTAS_HEIGHT, .behind = { 0.0f, 0.0f, 0.0f, 0.0f } };
		vista_sky sky;
		int32_t sun = -1;
		stock::vector3 from;
		stock::quaternion turn;
		stock::vector3 toward = VISTAS_TOWARD;
		stock::vector3 key = VISTAS_KEY;

	};

	struct vista_corner {

		stock::vector3 at;
		stock::vector3 normal;
		float uv [ 2 ] = { 0.0f, 0.0f };
		stock::vector4 tint = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	bool vistas_take ( const stock::lines_document& from, int32_t line, int32_t piece, vista& into );

	bool vistas_first ( int32_t piece, int32_t& kept );

	bool vistas_numbers ( const stock::lines_document& from, int32_t line, float* out, int32_t count );

	void vistas_sit ( const stock::transform& place, vista& into );

	stock::vector3 vistas_seen ( const vista& view, const stock::vector3& at );

	float vistas_slope ( const vista_seat& seat );

	int32_t vistas_cut ( const vista& view, const vista_corner* const ( &corners ) [ 3 ], vista_corner* out );

	vista_corner vistas_between ( const vista_corner& a, const vista_corner& b, float share );

	void vistas_project ( const vista& view, int32_t side, vista_corner& one );

	void vistas_behind ( const vista& view, float across, float down, float* out );

}