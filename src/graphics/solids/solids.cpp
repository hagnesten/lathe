#include "graphics/solids/solids.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/text/text.h"

void graphics::solids_build ( solid_set& out ) {

	out.points.clear ( );
	out.indices.clear ( );

	void ( *makers [ SOLIDS_COUNT ] ) ( solid_set& ) = { solids_cube, solids_sphere, solids_plane, solids_cylinder, solids_cone, solids_card };

	for ( int32_t i = 0; i < SOLIDS_COUNT; i++ ) {

		out.ranges [ i ].first_index = out.indices.count ( );
		makers [ i ] ( out );
		out.ranges [ i ].index_count = out.indices.count ( ) - out.ranges [ i ].first_index;

	}

}

uint32_t graphics::solids_point ( solid_set& out, float x, float y, float z, float nx, float ny, float nz ) {

	solid_point made;

	made.position [ 0 ] = x;
	made.position [ 1 ] = y;
	made.position [ 2 ] = z;
	made.normal [ 0 ] = nx;
	made.normal [ 1 ] = ny;
	made.normal [ 2 ] = nz;
	out.points.push ( made );

	return static_cast < uint32_t > ( out.points.count ( ) - 1 );

}

void graphics::solids_triangle ( solid_set& out, uint32_t a, uint32_t b, uint32_t c ) {

	out.indices.push ( a );
	out.indices.push ( b );
	out.indices.push ( c );

}

void graphics::solids_quad ( solid_set& out, const float* corner, const float* across, const float* up, const float* normal ) {

	uint32_t a = solids_point ( out, corner [ 0 ], corner [ 1 ], corner [ 2 ], normal [ 0 ], normal [ 1 ], normal [ 2 ] );
	uint32_t b = solids_point ( out, corner [ 0 ] + across [ 0 ], corner [ 1 ] + across [ 1 ], corner [ 2 ] + across [ 2 ], normal [ 0 ], normal [ 1 ], normal [ 2 ] );
	uint32_t c = solids_point ( out, corner [ 0 ] + across [ 0 ] + up [ 0 ], corner [ 1 ] + across [ 1 ] + up [ 1 ], corner [ 2 ] + across [ 2 ] + up [ 2 ], normal [ 0 ], normal [ 1 ], normal [ 2 ] );
	uint32_t d = solids_point ( out, corner [ 0 ] + up [ 0 ], corner [ 1 ] + up [ 1 ], corner [ 2 ] + up [ 2 ], normal [ 0 ], normal [ 1 ], normal [ 2 ] );
	const float corners [ 4 ] [ 2 ] = { { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f } };
	uint32_t made [ 4 ] = { a, b, c, d };
	float length = stock::sqrt ( across [ 0 ] * across [ 0 ] + across [ 1 ] * across [ 1 ] + across [ 2 ] * across [ 2 ] );
	float side [ 3 ] = { normal [ 1 ] * across [ 2 ] - normal [ 2 ] * across [ 1 ], normal [ 2 ] * across [ 0 ] - normal [ 0 ] * across [ 2 ], normal [ 0 ] * across [ 1 ] - normal [ 1 ] * across [ 0 ] };
	float hand = side [ 0 ] * up [ 0 ] + side [ 1 ] * up [ 1 ] + side [ 2 ] * up [ 2 ] > 0.0f ? -1.0f : 1.0f;

	for ( int32_t k = 0; k < 4; k++ ) {

		solid_point& one = out.points [ static_cast < int32_t > ( made [ k ] ) ];

		one.uv [ 0 ] = corners [ k ] [ 0 ];
		one.uv [ 1 ] = corners [ k ] [ 1 ];

		for ( int32_t axis = 0; axis < 3; axis++ )
			one.tangent [ axis ] = length > 0.0f ? across [ axis ] / length : ( axis == 0 ? 1.0f : 0.0f );

		one.tangent [ 3 ] = hand;

	}

	solids_triangle ( out, a, b, c );
	solids_triangle ( out, a, c, d );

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

void graphics::solids_sphere ( solid_set& out ) {

	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t r = 0; r <= SOLIDS_RINGS; r++ ) {

		float theta = stock::pi_float * static_cast < float > ( r ) / static_cast < float > ( SOLIDS_RINGS );

		for ( int32_t s = 0; s <= SOLIDS_SEGMENTS; s++ ) {

			float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( SOLIDS_SEGMENTS );
			float nx = stock::sin ( theta ) * stock::cos ( phi );
			float ny = stock::cos ( theta );
			float nz = stock::sin ( theta ) * stock::sin ( phi );

			solids_point ( out, nx * 0.5f, ny * 0.5f, nz * 0.5f, nx, ny, nz );

		}

	}

	for ( int32_t r = 0; r < SOLIDS_RINGS; r++ ) {

		for ( int32_t s = 0; s < SOLIDS_SEGMENTS; s++ ) {

			uint32_t a = first + static_cast < uint32_t > ( r * ( SOLIDS_SEGMENTS + 1 ) + s );
			uint32_t b = a + SOLIDS_SEGMENTS + 1;

			solids_triangle ( out, a, a + 1, b );
			solids_triangle ( out, a + 1, b + 1, b );

		}

	}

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

void graphics::solids_cylinder ( solid_set& out ) {

	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t s = 0; s <= SOLIDS_SEGMENTS; s++ ) {

		float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( SOLIDS_SEGMENTS );
		float c = stock::cos ( phi );
		float n = stock::sin ( phi );

		solids_point ( out, c * 0.5f, -0.5f, n * 0.5f, c, 0.0f, n );
		solids_point ( out, c * 0.5f, 0.5f, n * 0.5f, c, 0.0f, n );

	}

	for ( int32_t s = 0; s < SOLIDS_SEGMENTS; s++ ) {

		uint32_t a = first + static_cast < uint32_t > ( s * 2 );

		solids_triangle ( out, a, a + 1, a + 2 );
		solids_triangle ( out, a + 1, a + 3, a + 2 );

	}

	for ( int32_t side = 0; side < 2; side++ ) {

		float y = side == 0 ? -0.5f : 0.5f;
		float ny = side == 0 ? -1.0f : 1.0f;
		uint32_t middle = solids_point ( out, 0.0f, y, 0.0f, 0.0f, ny, 0.0f );
		uint32_t rim = static_cast < uint32_t > ( out.points.count ( ) );

		for ( int32_t s = 0; s <= SOLIDS_SEGMENTS; s++ ) {

			float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( SOLIDS_SEGMENTS );

			solids_point ( out, stock::cos ( phi ) * 0.5f, y, stock::sin ( phi ) * 0.5f, 0.0f, ny, 0.0f );

		}

		for ( int32_t s = 0; s < SOLIDS_SEGMENTS; s++ ) {

			uint32_t at = rim + static_cast < uint32_t > ( s );

			if ( side == 0 )
				solids_triangle ( out, middle, at, at + 1 );
			else
				solids_triangle ( out, middle, at + 1, at );

		}

	}

}

void graphics::solids_cone ( solid_set& out ) {

	float slope = 1.0f / stock::sqrt ( 1.25f );
	uint32_t first = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t s = 0; s <= SOLIDS_SEGMENTS; s++ ) {

		float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( SOLIDS_SEGMENTS );
		float c = stock::cos ( phi );
		float n = stock::sin ( phi );

		solids_point ( out, c * 0.5f, -0.5f, n * 0.5f, c * slope, 0.5f * slope, n * slope );
		solids_point ( out, 0.0f, 0.5f, 0.0f, c * slope, 0.5f * slope, n * slope );

	}

	for ( int32_t s = 0; s < SOLIDS_SEGMENTS; s++ ) {

		uint32_t a = first + static_cast < uint32_t > ( s * 2 );

		solids_triangle ( out, a, a + 1, a + 2 );

	}

	uint32_t middle = solids_point ( out, 0.0f, -0.5f, 0.0f, 0.0f, -1.0f, 0.0f );
	uint32_t rim = static_cast < uint32_t > ( out.points.count ( ) );

	for ( int32_t s = 0; s <= SOLIDS_SEGMENTS; s++ ) {

		float phi = stock::pi_float * 2.0f * static_cast < float > ( s ) / static_cast < float > ( SOLIDS_SEGMENTS );

		solids_point ( out, stock::cos ( phi ) * 0.5f, -0.5f, stock::sin ( phi ) * 0.5f, 0.0f, -1.0f, 0.0f );

	}

	for ( int32_t s = 0; s < SOLIDS_SEGMENTS; s++ )
		solids_triangle ( out, middle, rim + static_cast < uint32_t > ( s ), rim + static_cast < uint32_t > ( s ) + 1 );

}

const char* graphics::solids_name ( solid shape ) {

	const char* names [ SOLIDS_COUNT ] = { "cube", "sphere", "plane", "cylinder", "cone", "card" };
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