#include "graphics/lamps/lamps.h"
#include "graphics/meshes/meshes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

static_assert ( LAMPS_ACROSS == 24 && LAMPS_DOWN == 14 && LAMPS_DEEP == 32, "mesh_lamp_cell and mesh_lamp_listed count the same cells" );

void graphics::lamps_plane ( const float* view_projection, int32_t axis, float at, float* out ) {

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = view_projection [ i * 4 + axis ] - at * view_projection [ i * 4 + 3 ];

	out [ 4 ] = stock::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] );

}

bool graphics::lamps_beside ( const float* planes, const float* place, float reach ) {

	const float* low = planes;
	const float* high = planes + 5;
	float inside = low [ 0 ] * place [ 0 ] + low [ 1 ] * place [ 1 ] + low [ 2 ] * place [ 2 ] + low [ 3 ];
	float outside = high [ 0 ] * place [ 0 ] + high [ 1 ] * place [ 1 ] + high [ 2 ] * place [ 2 ] + high [ 3 ];

	return inside + reach * low [ 4 ] >= 0.0f && outside - reach * high [ 4 ] <= 0.0f;

}

void graphics::lamps_touch ( lamp_grid& grid, const mesh_lamp& lamp ) {

	float range = lamp.range * 1.001f + 0.001f;
	float middle = lamp.position [ 0 ] * grid.ahead [ 0 ] + lamp.position [ 1 ] * grid.ahead [ 1 ] + lamp.position [ 2 ] * grid.ahead [ 2 ] + grid.ahead [ 3 ];

	for ( int32_t slice = 0; slice < LAMPS_DEEP; slice++ ) {

		float nearest = slice == 0 ? middle : stock::max ( middle, grid.edges [ slice ] * 0.9999f - 0.0001f );

		if ( slice < LAMPS_DEEP - 1 )
			nearest = stock::min ( nearest, grid.edges [ slice + 1 ] * 1.0001f + 0.0001f );

		float off = nearest - middle;

		if ( stock::abs ( off ) > range )
			continue;

		float reach = stock::sqrt ( range * range - off * off );
		float place [ 3 ] = { };
		bool across [ LAMPS_ACROSS ] = { };

		for ( int32_t i = 0; i < 3; i++ )
			place [ i ] = lamp.position [ i ] + grid.ahead [ i ] * off;

		for ( int32_t x = 0; x < LAMPS_ACROSS; x++ )
			across [ x ] = lamps_beside ( grid.columns [ x ], place, reach );

		for ( int32_t y = 0; y < LAMPS_DOWN; y++ ) {

			if ( !lamps_beside ( grid.rows [ y ], place, reach ) )
				continue;

			for ( int32_t x = 0; x < LAMPS_ACROSS; x++ )
				if ( across [ x ] )
					grid.touched.push ( ( slice * LAMPS_DOWN + y ) * LAMPS_ACROSS + x );

		}

	}

}
void graphics::lamps_sort ( const float* view_projection, const float* eye, const stock::list < mesh_lamp >& lamps, lamp_grid& grid ) {

	const float* m = view_projection;
	float near = 1.0e9f;
	float far = LAMPS_NEAR * 2.0f;
	float size = stock::sqrt ( m [ 3 ] * m [ 3 ] + m [ 7 ] * m [ 7 ] + m [ 11 ] * m [ 11 ] );
	grid.flat = size < 1.0e-6f;

	int32_t row = grid.flat ? 2 : 3;

	if ( grid.flat )
		size = -stock::sqrt ( m [ 2 ] * m [ 2 ] + m [ 6 ] * m [ 6 ] + m [ 10 ] * m [ 10 ] );

	for ( int32_t i = 0; i < 3; i++ )
		grid.ahead [ i ] = m [ i * 4 + row ] / size;

	grid.ahead [ 3 ] = -( eye [ 0 ] * grid.ahead [ 0 ] + eye [ 1 ] * grid.ahead [ 1 ] + eye [ 2 ] * grid.ahead [ 2 ] );

	for ( int32_t x = 0; x <= LAMPS_ACROSS; x++ )
		lamps_plane ( m, 0, static_cast < float > ( x ) * 2.0f / static_cast < float > ( LAMPS_ACROSS ) - 1.0f, grid.columns [ x ] );

	for ( int32_t y = 0; y <= LAMPS_DOWN; y++ )
		lamps_plane ( m, 1, static_cast < float > ( y ) * 2.0f / static_cast < float > ( LAMPS_DOWN ) - 1.0f, grid.rows [ y ] );

	for ( const mesh_lamp& lamp : lamps ) {

		float ahead = lamp.position [ 0 ] * grid.ahead [ 0 ] + lamp.position [ 1 ] * grid.ahead [ 1 ] + lamp.position [ 2 ] * grid.ahead [ 2 ] + grid.ahead [ 3 ];

		near = stock::min ( near, ahead - lamp.range );
		far = stock::max ( far, ahead + lamp.range );

	}

	grid.start = stock::clamp ( near, 0.0f, far - LAMPS_NEAR );
	grid.steps = static_cast < float > ( LAMPS_DEEP ) / ( grid.flat ? far - grid.start : stock::log2 ( far / LAMPS_NEAR ) );

	for ( int32_t s = 0; s <= LAMPS_DEEP; s++ )
		grid.edges [ s ] = grid.flat ? grid.start + static_cast < float > ( s ) / grid.steps : LAMPS_NEAR * stock::exp2 ( static_cast < float > ( s ) / grid.steps );

	int32_t most = stock::min ( lamps.count ( ), MESH_LAMPS_MOST );

	grid.touched.clear ( );
	grid.ends.clear ( );
	grid.starts.fill ( LAMPS_CELLS + 1, 0 );

	while ( grid.ends.count ( ) < most ) {

		int32_t before = grid.touched.count ( );

		lamps_touch ( grid, lamps [ grid.ends.count ( ) ] );

		if ( grid.touched.count ( ) > LAMPS_LISTED_MOST ) {

			grid.touched.cut ( before );

			break;

		}

		grid.ends.push ( grid.touched.count ( ) );

	}

	for ( int32_t cell : grid.touched )
		grid.starts [ cell + 1 ]++;

	for ( int32_t c = 0; c < LAMPS_CELLS; c++ )
		grid.starts [ c + 1 ] += grid.starts [ c ];

	grid.listed.resize ( grid.touched.count ( ) );

	for ( int32_t i = grid.ends.count ( ) - 1, at = grid.touched.count ( ) - 1; i >= 0; i-- )
		for ( int32_t first = i == 0 ? 0 : grid.ends [ i - 1 ]; at >= first; at-- )
			grid.listed [ --grid.starts [ grid.touched [ at ] + 1 ] ] = i;

	for ( int32_t c = 0; c < LAMPS_CELLS; c++ )
		grid.starts [ c ] = grid.starts [ c + 1 ];

	grid.starts [ LAMPS_CELLS ] = grid.touched.count ( );

}

int64_t graphics::lamps_bytes ( const lamp_grid& grid ) {

	return grid.touched.empty ( ) ? 0 : static_cast < int64_t > ( LAMPS_CELLS * 2 + ( grid.listed.count ( ) + 3 ) / 4 * 4 ) * 4;

}

void graphics::lamps_write ( const lamp_grid& grid, float* out ) {

	if ( grid.touched.empty ( ) )
		return;

	for ( int32_t c = 0; c < LAMPS_CELLS; c++ ) {

		out [ c * 2 ] = static_cast < float > ( grid.starts [ c ] );
		out [ c * 2 + 1 ] = static_cast < float > ( grid.starts [ c + 1 ] - grid.starts [ c ] );

	}

	for ( int32_t i = 0; i < grid.listed.count ( ); i++ )
		out [ LAMPS_CELLS * 2 + i ] = static_cast < float > ( grid.listed [ i ] );

}