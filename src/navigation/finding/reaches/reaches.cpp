#include "navigation/finding/reaches/reaches.h"
#include "navigation/meshes/queries/queries.h"

void navigation::reaches_fill ( const mesh_view& in, int32_t start, const float* costs, stock::list < uint8_t >& out ) {

	stock::list < int32_t > waiting;

	out.fill ( in.polygon_count, 0 );

	if ( start < 0 || start >= in.polygon_count )
		return;

	out [ start ] = 1;
	waiting.push ( start );

	for ( int32_t i = 0; i < waiting.count ( ); i++ ) {

		const mesh_polygon& one = in.polygons [ waiting [ i ] ];

		for ( int32_t l = 0; l < one.links_count; l++ ) {

			int32_t to = in.links [ one.links_first + l ].to;

			if ( to < 0 || to >= in.polygon_count || out [ to ] || !queries_passable ( in, costs, to ) )
				continue;

			out [ to ] = 1;
			waiting.push ( to );

		}

	}

}