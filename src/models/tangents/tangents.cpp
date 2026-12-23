#include "models/tangents/tangents.h"
#include "stock/math/scalar/scalar.h"

void models::tangents_add ( const tangent_corner* corners ) {

	const float* a = corners [ 0 ].position;
	const float* b = corners [ 1 ].position;
	const float* c = corners [ 2 ].position;
	stock::vector3 first = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	stock::vector3 second = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float u1 = corners [ 1 ].uv [ 0 ] - corners [ 0 ].uv [ 0 ];
	float v1 = corners [ 1 ].uv [ 1 ] - corners [ 0 ].uv [ 1 ];
	float u2 = corners [ 2 ].uv [ 0 ] - corners [ 0 ].uv [ 0 ];
	float v2 = corners [ 2 ].uv [ 1 ] - corners [ 0 ].uv [ 1 ];
	float area = u1 * v2 - u2 * v1;

	if ( !( stock::abs ( area ) > TANGENTS_FLAT ) )
		return;

	float turned = area < 0.0f ? -1.0f : 1.0f;
	stock::vector3 across = ( first * v2 - second * v1 ) * turned;
	stock::vector3 down = ( second * u1 - first * u2 ) * turned;

	for ( int32_t k = 0; k < 3; k++ ) {

		corners [ k ].sum->across = corners [ k ].sum->across + across;
		corners [ k ].sum->down = corners [ k ].sum->down + down;

	}

}

void models::tangents_close ( const float* normal, const tangent_sum& sum, float* out ) {

	stock::vector3 n = { normal [ 0 ], normal [ 1 ], normal [ 2 ] };
	stock::vector3 level = sum.across - n * stock::dot ( n, sum.across );

	if ( !( stock::length ( level ) > TANGENTS_LEVEL * stock::length ( sum.across ) ) )
		level = stock::cross ( n, stock::abs ( n.x ) < 0.9f ? stock::cross ( { 1.0f, 0.0f, 0.0f }, n ) : stock::cross ( { 0.0f, 1.0f, 0.0f }, n ) );

	level = stock::normalize ( level );
	out [ 0 ] = level.x;
	out [ 1 ] = level.y;
	out [ 2 ] = level.z;
	out [ 3 ] = stock::dot ( stock::cross ( n, level ), sum.down ) > 0.0f ? -1.0f : 1.0f;

}