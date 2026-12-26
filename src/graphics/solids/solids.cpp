#include "graphics/solids/solids.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/text/text.h"

void graphics::solids_build ( solid_set& out ) {

	out.points.clear ( );
	out.indices.clear ( );
	out.corners.clear ( );

	void ( *makers [ SOLIDS_COUNT ] ) ( solid_set& ) = { solids_cube, nullptr, solids_plane, nullptr, nullptr, nullptr, nullptr, solids_card };
	void ( *round_makers [ SOLIDS_COUNT ] ) ( solid_set&, int32_t ) = { nullptr, solids_sphere, nullptr, solids_cylinder, solids_cone, solids_capsule, solids_torus, nullptr };

	for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ ) {

		for ( int32_t i = 0; i < SOLIDS_COUNT; i++ ) {

			bool round = solids_round ( static_cast < solid > ( i ) );
			solid_range& range = out.ranges [ level ] [ i ];

			if ( level > 0 && !round ) {

				range = out.ranges [ 0 ] [ i ];

				continue;

			}

			range.first_index = out.indices.count ( );
			range.first_point = out.points.count ( );

			if ( round )
				round_makers [ i ] ( out, solids_segments ( level ) );
			else
				makers [ i ] ( out );

			range.index_count = out.indices.count ( ) - range.first_index;
			range.point_count = out.points.count ( ) - range.first_point;

			for ( int32_t c = range.first_index; c < out.indices.count ( ); c++ )
				out.corners.push ( out.indices [ c ] - static_cast < uint32_t > ( range.first_point ) );

		}

	}

}

bool graphics::solids_round ( solid shape ) {

	return shape != solid::CUBE && shape != solid::PLANE && shape != solid::CARD;

}

int32_t graphics::solids_segments ( int32_t level ) {

	return SOLIDS_SEGMENTS >> level;

}

float graphics::solids_flatness ( int32_t level ) {

	return 1.0f - stock::cos ( stock::pi_float / static_cast < float > ( solids_segments ( level ) ) );

}

uint32_t graphics::solids_point ( solid_set& out, float x, float y, float z, float nx, float ny, float nz, float u, float v, float tx, float tz ) {

	solid_point made;

	made.position [ 0 ] = x;
	made.position [ 1 ] = y;
	made.position [ 2 ] = z;
	made.normal [ 0 ] = nx;
	made.normal [ 1 ] = ny;
	made.normal [ 2 ] = nz;
	made.uv [ 0 ] = u;
	made.uv [ 1 ] = v;
	made.tangent [ 0 ] = tx;
	made.tangent [ 2 ] = tz;
	made.tangent [ 3 ] = 1.0f;
	out.points.push ( made );

	return static_cast < uint32_t > ( out.points.count ( ) - 1 );

}

void graphics::solids_triangle ( solid_set& out, uint32_t a, uint32_t b, uint32_t c ) {

	out.indices.push ( a );
	out.indices.push ( b );
	out.indices.push ( c );

}

void graphics::solids_quad ( solid_set& out, const float* corner, const float* across, const float* up, const float* normal ) {

	const float corners [ 4 ] [ 2 ] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( const float ( &at ) [ 2 ] : corners )
		solids_point ( out, corner [ 0 ] + across [ 0 ] * at [ 0 ] + up [ 0 ] * at [ 1 ], corner [ 1 ] + across [ 1 ] * at [ 0 ] + up [ 1 ] * at [ 1 ], corner [ 2 ] + across [ 2 ] * at [ 0 ] + up [ 2 ] * at [ 1 ], normal [ 0 ], normal [ 1 ], normal [ 2 ], at [ 0 ], 1.0f - at [ 1 ], across [ 0 ], across [ 2 ] );

	solids_triangle ( out, first, first + 1, first + 2 );
	solids_triangle ( out, first, first + 2, first + 3 );

}

void graphics::solids_cube ( solid_set& out ) {

	const float faces [ 6 ] [ 4 ] [ 3 ] = {
		{ { 0.5f, -0.5f, 0.5f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
		{ { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f }, { -1.0f, 0.0f, 0.0f } },
		{ { -0.5f, 0.5f, 0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } },
		{ { -0.5f, -0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, -1.0f, 0.0f } },
		{ { -0.5f, -0.5f, 0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ { 0.5f, -0.5f, -0.5f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } }
	};

	for ( int32_t f = 0; f < 6; f++ )
		solids_quad ( out, faces [ f ] [ 0 ], faces [ f ] [ 1 ], faces [ f ] [ 2 ], faces [ f ] [ 3 ] );

}

void graphics::solids_sphere ( solid_set& out, int32_t segments ) {

	int32_t rings = segments / 2;
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t r = 0; r <= rings; r++ ) {

		float theta = stock::pi_float * static_cast < float > ( r ) / static_cast < float > ( rings );

		for ( int32_t s = 0; s <= segments; s++ ) {

			float share = static_cast < float > ( s ) / static_cast < float > ( segments );
			float phi = stock::pi_float * 2.0f * share;
			float nx = stock::sin ( theta ) * stock::cos ( phi );
			float ny = stock::cos ( theta );
			float nz = stock::sin ( theta ) * stock::sin ( phi );

			solids_point ( out, nx * 0.5f, ny * 0.5f, nz * 0.5f, nx, ny, nz, 1.0f - share, theta / stock::pi_float, stock::sin ( phi ), -stock::cos ( phi ) );

		}

	}

	solids_weave ( out, first, rings, segments );

}

void graphics::solids_weave ( solid_set& out, uint32_t first, int32_t rows, int32_t segments ) {

	for ( int32_t r = 0; r < rows; r++ ) {

		for ( int32_t s = 0; s < segments; s++ ) {

			uint32_t a = first + static_cast < uint32_t > ( r * ( segments + 1 ) + s );
			uint32_t b = a + segments + 1;

			solids_triangle ( out, a, a + 1, b );
			solids_triangle ( out, a + 1, b + 1, b );

		}

	}

}

void graphics::solids_capsule ( solid_set& out, int32_t segments ) {

	const float straight = 1.0f - SOLIDS_CAPSULE_RADIUS * 2.0f;
	int32_t half = segments / 4;
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t r = 0; r <= half * 2 + 1; r++ ) {

		bool top = r <= half;
		float theta = stock::pi_float * 0.5f * static_cast < float > ( top ? r : r - 1 ) / static_cast < float > ( half );
		float middle = top ? 0.5f - SOLIDS_CAPSULE_RADIUS : SOLIDS_CAPSULE_RADIUS - 0.5f;
		float down = ( theta * SOLIDS_CAPSULE_RADIUS + ( top ? 0.0f : straight ) ) / ( stock::pi_float * SOLIDS_CAPSULE_RADIUS + straight );

		for ( int32_t s = 0; s <= segments; s++ ) {

			float share = static_cast < float > ( s ) / static_cast < float > ( segments );
			float phi = stock::pi_float * 2.0f * share;
			float nx = stock::sin ( theta ) * stock::cos ( phi );
			float ny = stock::cos ( theta );
			float nz = stock::sin ( theta ) * stock::sin ( phi );

			solids_point ( out, nx * SOLIDS_CAPSULE_RADIUS, middle + ny * SOLIDS_CAPSULE_RADIUS, nz * SOLIDS_CAPSULE_RADIUS, nx, ny, nz, 1.0f - share, down, stock::sin ( phi ), -stock::cos ( phi ) );

		}

	}

	solids_weave ( out, first, half * 2 + 1, segments );

}

void graphics::solids_torus ( solid_set& out, int32_t segments ) {

	int32_t sides = segments / 2;
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t t = 0; t <= sides; t++ ) {

		float around = stock::pi_float * 2.0f * static_cast < float > ( t ) / static_cast < float > ( sides );
		float outward = stock::cos ( around );
		float ny = -stock::sin ( around );
		float reach = SOLIDS_TORUS_RADIUS + outward * SOLIDS_TORUS_TUBE;

		for ( int32_t s = 0; s <= segments; s++ ) {

			float share = static_cast < float > ( s ) / static_cast < float > ( segments );
			float phi = stock::pi_float * 2.0f * share;
			float c = stock::cos ( phi );
			float n = stock::sin ( phi );

			solids_point ( out, c * reach, ny * SOLIDS_TORUS_TUBE, n * reach, c * outward, ny, n * outward, 1.0f - share, static_cast < float > ( t ) / static_cast < float > ( sides ), n, -c );

		}

	}

	solids_weave ( out, first, sides, segments );

}

void graphics::solids_plane ( solid_set& out ) {

	const float corner [ 3 ] = { -0.5f, 0.0f, 0.5f };
	const float across [ 3 ] = { 1.0f, 0.0f, 0.0f };
	const float up [ 3 ] = { 0.0f, 0.0f, -1.0f };
	const float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };

	solids_quad ( out, corner, across, up, normal );

}

void graphics::solids_card ( solid_set& out ) {

	const float corner [ 3 ] = { -0.5f, -0.5f, 0.0f };
	const float across [ 3 ] = { 1.0f, 0.0f, 0.0f };
	const float up [ 3 ] = { 0.0f, 1.0f, 0.0f };
	const float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };

	solids_quad ( out, corner, across, up, normal );

}

void graphics::solids_disc ( solid_set& out, int32_t segments, float y, float ny ) {

	uint32_t middle = solids_point ( out, 0.0f, y, 0.0f, 0.0f, ny, 0.0f, 0.5f, 0.5f, 1.0f, 0.0f );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( segments );
		float c = stock::cos ( phi ) * 0.5f;
		float n = stock::sin ( phi ) * 0.5f;

		solids_point ( out, c, y, n, 0.0f, ny, 0.0f, 0.5f + c, 0.5f + n * ny, 1.0f, 0.0f );

	}

	for ( uint32_t s = 1; s <= static_cast < uint32_t > ( segments ); s++ )
		solids_triangle ( out, middle, middle + ( ny < 0.0f ? s : s + 1 ), middle + ( ny < 0.0f ? s + 1 : s ) );

}

void graphics::solids_cylinder ( solid_set& out, int32_t segments ) {

	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float share = static_cast < float > ( s ) / static_cast < float > ( segments );
		float phi = stock::pi_float * 2.0f * share;
		float c = stock::cos ( phi );
		float n = stock::sin ( phi );

		solids_point ( out, c * 0.5f, -0.5f, n * 0.5f, c, 0.0f, n, 1.0f - share, 1.0f, n, -c );
		solids_point ( out, c * 0.5f, 0.5f, n * 0.5f, c, 0.0f, n, 1.0f - share, 0.0f, n, -c );

	}

	for ( int32_t s = 0; s < segments; s++ ) {

		uint32_t a = first + static_cast < uint32_t > ( s * 2 );

		solids_triangle ( out, a, a + 1, a + 2 );
		solids_triangle ( out, a + 1, a + 3, a + 2 );

	}

	solids_disc ( out, segments, -0.5f, -1.0f );
	solids_disc ( out, segments, 0.5f, 1.0f );

}

void graphics::solids_cone ( solid_set& out, int32_t segments ) {

	float slope = 1.0f / stock::sqrt ( 1.25f );
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float share = static_cast < float > ( s ) / static_cast < float > ( segments );
		float phi = stock::pi_float * 2.0f * share;
		float c = stock::cos ( phi );
		float n = stock::sin ( phi );

		solids_point ( out, c * 0.5f, -0.5f, n * 0.5f, c * slope, 0.5f * slope, n * slope, 1.0f - share, 1.0f, n, -c );
		solids_point ( out, 0.0f, 0.5f, 0.0f, c * slope, 0.5f * slope, n * slope, 1.0f - share, 0.0f, n, -c );

	}

	for ( int32_t s = 0; s < segments; s++ ) {

		uint32_t a = first + static_cast < uint32_t > ( s * 2 );

		solids_triangle ( out, a, a + 1, a + 2 );

	}

	solids_disc ( out, segments, -0.5f, -1.0f );

}

const char* graphics::solids_name ( solid shape ) {

	const char* names [ SOLIDS_COUNT ] = { "cube", "sphere", "plane", "cylinder", "cone", "capsule", "torus", "card" };
	int32_t at = static_cast < int32_t > ( shape );

	return at >= 0 && at < SOLIDS_COUNT ? names [ at ] : "cube";

}

bool graphics::solids_find ( const char* name, solid& out ) {

	for ( int32_t i = 0; i < SOLIDS_COUNT; i++ ) {

		if ( name && stock::equal ( name, solids_name ( static_cast < solid > ( i ) ) ) ) {

			out = static_cast < solid > ( i );

			return true;

		}

	}

	return false;

}