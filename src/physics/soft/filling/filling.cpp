#include "physics/soft/filling/filling.h"
#include "physics/soft/squeezing/squeezing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void physics::filling_box ( stock::vector3 size, int32_t cells, fill_surface& out ) {

	const stock::vector3 ways [ 6 ] = { { 1.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, -1.0f } };

	float cell = stock::max ( size.x, stock::max ( size.y, size.z ) ) / static_cast < float > ( cells );

	out = fill_surface ( );

	for ( stock::vector3 way : ways ) {

		stock::vector3 across = stock::abs ( way.y ) > 0.5f ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::cross ( { 0.0f, 1.0f, 0.0f }, way );
		stock::vector3 up = stock::cross ( way, across );
		int32_t first = out.points.count ( );
		int32_t columns = filling_across ( stock::abs ( stock::dot ( across, size ) ), cell );
		int32_t rows = filling_across ( stock::abs ( stock::dot ( up, size ) ), cell );

		for ( int32_t row = 0; row <= rows; row++ ) {

			for ( int32_t column = 0; column <= columns; column++ ) {

				float u = static_cast < float > ( column ) / static_cast < float > ( columns );
				float v = static_cast < float > ( row ) / static_cast < float > ( rows );

				out.points.push ( ( way * 0.5f + across * ( u - 0.5f ) + up * ( 0.5f - v ) ) * size );
				out.pictures.push ( { u, v } );

			}

		}

		for ( int32_t row = 0; row < rows; row++ ) {

			for ( int32_t column = 0; column < columns; column++ ) {

				int32_t a = first + row * ( columns + 1 ) + column;
				int32_t c = a + columns + 1;
				const int32_t corners [ 6 ] = { a, c, c + 1, a, c + 1, a + 1 };

				out.corners.add ( corners, 6 );

			}

		}

	}

}

int32_t physics::filling_across ( float side, float cell ) {

	return stock::max ( stock::round_to_int32 ( side / cell + 0.49f ), 1 );

}

void physics::filling_ball ( stock::vector3 size, int32_t cells, fill_surface& out ) {

	filling_box ( { 1.0f, 1.0f, 1.0f }, stock::max ( cells, FILLING_SIDES ), out );

	for ( stock::vector3& point : out.points )
		point = stock::normalize ( point ) * 0.5f * size;

}

bool physics::filling_body ( const fill_surface& from, const jelly& how, soft_form& out, stock::text& why ) {

	fill_grid grid;
	bounds box;

	out = soft_form ( );

	for ( int32_t corner : from.corners )
		box = bounds_add ( box, from.points [ corner ] );

	stock::vector3 size = box.most - box.least;
	float longest = stock::max ( size.x, stock::max ( size.y, size.z ) );

	if ( from.corners.empty ( ) || !( longest > 0.0f ) ) {

		why = stock::text ( "the model has no surface to fill" );

		return false;

	}

	const float sides [ 3 ] = { size.x, size.y, size.z };

	grid.cell = longest / static_cast < float > ( how.cells );

	for ( int32_t axis = 0; axis < 3; axis++ )
		grid.wide [ axis ] = filling_across ( sides [ axis ], grid.cell );

	grid.from = ( box.least + box.most - stock::vector3 { static_cast < float > ( grid.wide [ 0 ] ), static_cast < float > ( grid.wide [ 1 ] ), static_cast < float > ( grid.wide [ 2 ] ) } * grid.cell ) * 0.5f;
	filling_mark ( from, grid );
	filling_flood ( grid );
	filling_cells ( grid, out );
	filling_rim ( out );
	filling_weigh ( how.mass, out );
	filling_skin ( from, grid, out );
	squeezing_pack ( out, how.stiffness, how.bulge );

	return true;

}

int32_t physics::filling_cube ( const fill_grid& grid, stock::vector3 at ) {

	stock::vector3 inside = ( at - grid.from ) / grid.cell;
	int32_t x = stock::clamp ( stock::floor_to_int32 ( inside.x ), 0, grid.wide [ 0 ] - 1 );
	int32_t y = stock::clamp ( stock::floor_to_int32 ( inside.y ), 0, grid.wide [ 1 ] - 1 );
	int32_t z = stock::clamp ( stock::floor_to_int32 ( inside.z ), 0, grid.wide [ 2 ] - 1 );

	return ( z * grid.wide [ 1 ] + y ) * grid.wide [ 0 ] + x;

}

void physics::filling_mark ( const fill_surface& from, fill_grid& grid ) {

	grid.cubes.resize ( grid.wide [ 0 ] * grid.wide [ 1 ] * grid.wide [ 2 ] );

	for ( int32_t i = 0; i + 2 < from.corners.count ( ); i += 3 ) {

		stock::vector3 a = from.points [ from.corners [ i ] ];
		stock::vector3 b = from.points [ from.corners [ i + 1 ] ] - a;
		stock::vector3 c = from.points [ from.corners [ i + 2 ] ] - a;
		float longest = stock::max ( stock::length ( b ), stock::max ( stock::length ( c ), stock::length ( b - c ) ) );
		int32_t steps = stock::to_int32 ( longest / grid.cell * 4.0f ) + 1;

		for ( int32_t u = 0; u <= steps; u++ )
			for ( int32_t v = 0; v <= steps - u; v++ )
				grid.cubes [ filling_cube ( grid, a + ( b * static_cast < float > ( u ) + c * static_cast < float > ( v ) ) / static_cast < float > ( steps ) ) ] = 1;

	}

}

void physics::filling_flood ( fill_grid& grid ) {

	const int32_t* wide = grid.wide;
	stock::list < int32_t > open;
	stock::list < uint8_t > outside;

	outside.resize ( grid.cubes.count ( ) );

	auto reach = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		if ( x < 0 || y < 0 || z < 0 || x >= wide [ 0 ] || y >= wide [ 1 ] || z >= wide [ 2 ] )
			return;

		int32_t cube = ( z * wide [ 1 ] + y ) * wide [ 0 ] + x;

		if ( grid.cubes [ cube ] || outside [ cube ] )
			return;

		outside [ cube ] = 1;
		open.push ( cube );

	};

	for ( int32_t z = 0; z < wide [ 2 ]; z++ )
		for ( int32_t y = 0; y < wide [ 1 ]; y++ )
			for ( int32_t x = 0; x < wide [ 0 ]; x++ )
				if ( x == 0 || y == 0 || z == 0 || x == wide [ 0 ] - 1 || y == wide [ 1 ] - 1 || z == wide [ 2 ] - 1 )
					reach ( x, y, z );

	while ( !open.empty ( ) ) {

		int32_t cube = open.back ( );
		int32_t x = cube % wide [ 0 ];
		int32_t y = cube / wide [ 0 ] % wide [ 1 ];
		int32_t z = cube / wide [ 0 ] / wide [ 1 ];

		open.pop ( );
		reach ( x - 1, y, z );
		reach ( x + 1, y, z );
		reach ( x, y - 1, z );
		reach ( x, y + 1, z );
		reach ( x, y, z - 1 );
		reach ( x, y, z + 1 );

	}

	for ( int32_t i = 0; i < grid.cubes.count ( ); i++ )
		grid.cubes [ i ] = outside [ i ] ? 0 : 1;

}

void physics::filling_cells ( fill_grid& grid, soft_form& out ) {

	const int32_t* wide = grid.wide;
	const int32_t splits [ 2 ] [ 5 ] [ 4 ] = { { { 0, 3, 5, 6 }, { 1, 0, 3, 5 }, { 2, 0, 3, 6 }, { 4, 0, 5, 6 }, { 7, 3, 5, 6 } }, { { 1, 2, 4, 7 }, { 0, 1, 2, 4 }, { 3, 1, 2, 7 }, { 5, 1, 4, 7 }, { 6, 2, 4, 7 } } };

	grid.nodes.fill ( ( wide [ 0 ] + 1 ) * ( wide [ 1 ] + 1 ) * ( wide [ 2 ] + 1 ), -1 );

	for ( int32_t i = 0; i < grid.cubes.count ( ); i++ ) {

		int32_t at [ 3 ] = { i % wide [ 0 ], i / wide [ 0 ] % wide [ 1 ], i / wide [ 0 ] / wide [ 1 ] };
		int32_t corners [ 8 ] = { };

		grid.firsts.push ( out.cells.count ( ) );

		if ( !grid.cubes [ i ] )
			continue;

		for ( int32_t c = 0; c < 8; c++ ) {

			int32_t x = at [ 0 ] + ( c & 1 );
			int32_t y = at [ 1 ] + ( c >> 1 & 1 );
			int32_t z = at [ 2 ] + ( c >> 2 );
			int32_t& node = grid.nodes [ ( z * ( wide [ 1 ] + 1 ) + y ) * ( wide [ 0 ] + 1 ) + x ];

			if ( node < 0 ) {

				node = out.rest.count ( );
				out.rest.push ( grid.from + stock::vector3 { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) } * grid.cell );

			}

			corners [ c ] = node;

		}

		for ( const int32_t* one : splits [ ( at [ 0 ] + at [ 1 ] + at [ 2 ] ) % 2 ] )
			filling_cell ( corners [ one [ 0 ] ], corners [ one [ 1 ] ], corners [ one [ 2 ] ], corners [ one [ 3 ] ], out );

	}

}

bool physics::filling_cell ( int32_t a, int32_t b, int32_t c, int32_t d, soft_form& out ) {

	soft_cell made;
	stock::vector3 x = out.rest [ b ] - out.rest [ a ];
	stock::vector3 y = out.rest [ c ] - out.rest [ a ];
	stock::vector3 z = out.rest [ d ] - out.rest [ a ];
	float six = stock::dot ( x, stock::cross ( y, z ) );

	if ( six < 0.0f ) {

		stock::swap ( c, d );
		stock::swap ( y, z );
		six = -six;

	}

	if ( six <= FILLING_VOLUME_LEAST )
		return false;

	made.points [ 0 ] = a;
	made.points [ 1 ] = b;
	made.points [ 2 ] = c;
	made.points [ 3 ] = d;
	made.back [ 0 ] = stock::cross ( y, z ) / six;
	made.back [ 1 ] = stock::cross ( z, x ) / six;
	made.back [ 2 ] = stock::cross ( x, y ) / six;
	made.volume = six / 6.0f;
	out.cells.push ( made );

	return true;

}

void physics::filling_weigh ( float mass, soft_form& out ) {

	stock::list < float > masses;
	float volume = 0.0f;

	masses.resize ( out.rest.count ( ) );

	for ( const soft_cell& one : out.cells )
		volume += one.volume;

	for ( const soft_cell& one : out.cells )
		for ( int32_t point : one.points )
			masses [ point ] += mass * one.volume / ( volume * 4.0f ) * forms_treat ( out, &point, 1, &soft_treat::heavy );

	out.light.clear ( );

	for ( float one : masses )
		out.light.push ( one > 0.0f ? 1.0f / one : 0.0f );

}

physics::soft_spot physics::filling_spot ( const fill_grid& grid, const soft_form& form, stock::vector3 at ) {

	soft_spot best;
	float most = -FRAMES_HUGE;
	int32_t cube = filling_cube ( grid, at );
	int32_t last = cube + 1 < grid.firsts.count ( ) ? grid.firsts [ cube + 1 ] : form.cells.count ( );

	for ( int32_t i = grid.firsts [ cube ]; i < last; i++ ) {

		const soft_cell& one = form.cells [ i ];
		stock::vector3 inside = at - form.rest [ one.points [ 0 ] ];
		float shares [ 4 ] = { 0.0f, stock::dot ( one.back [ 0 ], inside ), stock::dot ( one.back [ 1 ], inside ), stock::dot ( one.back [ 2 ], inside ) };

		shares [ 0 ] = 1.0f - shares [ 1 ] - shares [ 2 ] - shares [ 3 ];

		float least = stock::min ( stock::min ( shares [ 0 ], shares [ 1 ] ), stock::min ( shares [ 2 ], shares [ 3 ] ) );

		if ( least <= most )
			continue;

		most = least;

		for ( int32_t c = 0; c < 4; c++ ) {

			best.points [ c ] = one.points [ c ];
			best.shares [ c ] = shares [ c ];

		}

	}

	return best;

}

void physics::filling_rim ( soft_form& out ) {

	const int32_t corners [ 4 ] [ 3 ] = { { 1, 2, 3 }, { 0, 3, 2 }, { 0, 1, 3 }, { 0, 2, 1 } };
	stock::list < fill_side > sides;

	auto before = [ ] ( const fill_side& a, const fill_side& b ) {

		for ( int32_t c = 0; c < 2; c++ )
			if ( a.order [ c ] != b.order [ c ] )
				return a.order [ c ] < b.order [ c ];

		return a.order [ 2 ] < b.order [ 2 ];

	};

	for ( const soft_cell& one : out.cells ) {

		for ( const int32_t* side : corners ) {

			fill_side& made = sides.emplace ( );

			for ( int32_t c = 0; c < 3; c++ )
				made.points [ c ] = made.order [ c ] = one.points [ side [ c ] ];

			if ( made.order [ 0 ] > made.order [ 1 ] )
				stock::swap ( made.order [ 0 ], made.order [ 1 ] );

			if ( made.order [ 1 ] > made.order [ 2 ] )
				stock::swap ( made.order [ 1 ], made.order [ 2 ] );

			if ( made.order [ 0 ] > made.order [ 1 ] )
				stock::swap ( made.order [ 0 ], made.order [ 1 ] );

		}

	}

	stock::sort_stable ( sides, before );

	for ( int32_t i = 0; i < sides.count ( ); i++ ) {

		if ( i + 1 < sides.count ( ) && !before ( sides [ i ], sides [ i + 1 ] ) ) {

			i++;

			continue;

		}

		out.faces.push ( { { sides [ i ].points [ 0 ], sides [ i ].points [ 1 ], sides [ i ].points [ 2 ] } } );

	}

}

void physics::filling_touch ( const fill_surface& from, const fill_grid& grid, const stock::list < int32_t >& touches, soft_form& out ) {

	stock::list < fill_edge > edges;

	auto before = [ ] ( const fill_edge& a, const fill_edge& b ) {

		return a.ends [ 0 ] != b.ends [ 0 ] ? a.ends [ 0 ] < b.ends [ 0 ] : a.ends [ 1 ] < b.ends [ 1 ];

	};

	auto parts = [ & ] ( float length ) {

		return stock::max ( stock::round_to_int32 ( length / grid.cell + 0.4f ), 1 );

	};

	for ( int32_t i = 0; i + 2 < from.corners.count ( ); i += 3 ) {

		stock::vector3 corners [ 3 ];
		float longest = 0.0f;

		for ( int32_t c = 0; c < 3; c++ )
			corners [ c ] = from.points [ from.corners [ i + c ] ];

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t a = touches [ from.corners [ i + c ] ];
			int32_t b = touches [ from.corners [ i + ( c + 1 ) % 3 ] ];
			stock::vector3 next = corners [ ( c + 1 ) % 3 ];

			longest = stock::max ( longest, stock::length ( next - corners [ c ] ) );
			edges.push ( a < b ? fill_edge { { a, b }, corners [ c ], next } : fill_edge { { b, a }, next, corners [ c ] } );

		}

		int32_t steps = parts ( longest );

		for ( int32_t u = 1; u < steps; u++ )
			for ( int32_t v = 1; v < steps - u; v++ )
				out.touches.push ( filling_spot ( grid, out, ( corners [ 0 ] * static_cast < float > ( steps - u - v ) + corners [ 1 ] * static_cast < float > ( u ) + corners [ 2 ] * static_cast < float > ( v ) ) / static_cast < float > ( steps ) ) );

	}

	stock::sort_stable ( edges, before );

	for ( int32_t i = 0; i < edges.count ( ); i++ ) {

		const fill_edge& one = edges [ i ];
		int32_t steps = parts ( stock::length ( one.to - one.from ) );

		if ( i > 0 && !before ( edges [ i - 1 ], one ) )
			continue;

		for ( int32_t k = 1; k < steps; k++ )
			out.touches.push ( filling_spot ( grid, out, stock::lerp ( one.from, one.to, static_cast < float > ( k ) / static_cast < float > ( steps ) ) ) );

	}

}

void physics::filling_skin ( const fill_surface& from, const fill_grid& grid, soft_form& out ) {

	stock::list < int32_t > order;
	stock::list < stock::vector3 > normals;
	stock::list < int32_t > touches;
	soft_look& look = out.look;
	int32_t first = 0;
	int32_t welds = 0;

	auto before = [ & ] ( int32_t a, int32_t b ) {

		stock::vector3 p = from.points [ a ];
		stock::vector3 q = from.points [ b ];

		return p.x != q.x ? p.x < q.x : p.y != q.y ? p.y < q.y : p.z < q.z;

	};

	normals.resize ( from.points.count ( ) );

	for ( int32_t i = 0; i + 2 < from.corners.count ( ); i += 3 ) {

		stock::vector3 a = from.points [ from.corners [ i ] ];
		stock::vector3 across = stock::cross ( from.points [ from.corners [ i + 1 ] ] - a, from.points [ from.corners [ i + 2 ] ] - a );

		for ( int32_t c = 0; c < 3; c++ )
			normals [ from.corners [ i + c ] ] = normals [ from.corners [ i + c ] ] + across;

	}

	for ( int32_t i = 0; i < from.points.count ( ); i++ )
		order.push ( i );

	stock::sort_stable ( order, before );
	touches.resize ( from.points.count ( ) );
	look.welds.fill ( from.points.count ( ), -1 );
	look.spots.resize ( from.points.count ( ) );
	look.pictures = from.pictures;
	look.pictures.resize ( from.points.count ( ) );
	look.corners = from.corners;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t point = order [ i ];

		normals [ point ] = stock::normalize ( normals [ point ] );

		if ( i == 0 || before ( order [ i - 1 ], point ) ) {

			first = i;
			out.touches.push ( filling_spot ( grid, out, from.points [ point ] ) );

		}

		touches [ point ] = out.touches.count ( ) - 1;
		look.spots [ point ] = out.touches.back ( );

		for ( int32_t k = first; k < i && look.welds [ point ] < 0; k++ )
			if ( stock::dot ( normals [ order [ k ] ], normals [ point ] ) > FILLING_CREASE )
				look.welds [ point ] = look.welds [ order [ k ] ];

		if ( look.welds [ point ] < 0 )
			look.welds [ point ] = welds++;

	}

	filling_touch ( from, grid, touches, out );

}