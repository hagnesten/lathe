#include "physics/soft/weaving/weaving.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void physics::weaving_sheet ( stock::vector2 size, int32_t columns, int32_t rows, const fabric& how, soft_form& out ) {

	out = soft_form ( );

	for ( int32_t row = 0; row <= rows; row++ ) {

		for ( int32_t column = 0; column <= columns; column++ ) {

			float u = static_cast < float > ( column ) / static_cast < float > ( columns );
			float v = static_cast < float > ( row ) / static_cast < float > ( rows );
			soft_spot& spot = out.look.spots.emplace ( );

			spot.points [ 0 ] = out.rest.count ( );
			out.look.welds.push ( out.rest.count ( ) );
			out.rest.push ( { ( u - 0.5f ) * size.x, ( 0.5f - v ) * size.y, 0.0f } );
			out.look.pictures.push ( { u, v } );

		}

	}

	for ( int32_t row = 0; row < rows; row++ ) {

		for ( int32_t column = 0; column < columns; column++ ) {

			int32_t a = row * ( columns + 1 ) + column;
			int32_t b = a + 1;
			int32_t c = a + columns + 1;
			int32_t d = c + 1;

			if ( ( row + column ) % 2 == 0 ) {

				out.faces.push ( { { a, c, d } } );
				out.faces.push ( { { a, d, b } } );

			} else {

				out.faces.push ( { { a, c, b } } );
				out.faces.push ( { { b, c, d } } );

			}

		}

	}

	for ( const soft_face& face : out.faces )
		out.look.corners.add ( face.points, 3 );

	weaving_finish ( how, true, out );

}

bool physics::weaving_model ( const stock::vector3* points, const stock::vector2* pictures, int32_t count, const int32_t* corners, int32_t triangles, const fabric& how, soft_form& out, stock::text& why ) {

	stock::list < int32_t > order;
	stock::list < int32_t > where;

	auto refuse = [ & ] ( const char* reason ) {

		out = soft_form ( );
		why = stock::text ( reason );

		return false;

	};

	auto before = [ & ] ( int32_t a, int32_t b ) {

		stock::vector3 p = points [ a ];
		stock::vector3 q = points [ b ];

		return p.x != q.x ? p.x < q.x : p.y != q.y ? p.y < q.y : p.z < q.z;

	};

	out = soft_form ( );
	where.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		order.push ( i );

	stock::sort_stable ( order, before );

	for ( int32_t i = 0; i < count; i++ )
		where [ order [ i ] ] = i > 0 && !before ( order [ i - 1 ], order [ i ] ) ? where [ order [ i - 1 ] ] : order [ i ];

	for ( int32_t i = 0; i < count; i++ ) {

		soft_spot& spot = out.look.spots.emplace ( );

		if ( where [ i ] == i )
			out.rest.push ( points [ i ] );

		order [ i ] = where [ i ] == i ? out.rest.count ( ) - 1 : order [ where [ i ] ];
		spot.points [ 0 ] = order [ i ];
		out.look.welds.push ( order [ i ] );
		out.look.pictures.push ( pictures ? pictures [ i ] : stock::vector2 ( ) );

	}

	if ( out.rest.count ( ) > FORMS_POINTS_MOST )
		return refuse ( "a model made into cloth has at most 65536 points" );

	for ( int32_t t = 0; t < triangles; t++ ) {

		soft_face face;

		for ( int32_t c = 0; c < 3; c++ )
			face.points [ c ] = order [ corners [ t * 3 + c ] ];

		if ( weaving_area ( out, face ) <= WEAVING_AREA_LEAST )
			continue;

		out.faces.push ( face );
		out.look.corners.add ( corners + t * 3, 3 );

	}

	if ( out.faces.empty ( ) )
		return refuse ( "the model has no surface to make cloth of" );

	weaving_finish ( how, false, out );

	return true;

}

void physics::weaving_torn ( const soft_form& whole, const soft_rips& rips, const fabric& how, bool woven, soft_form& out ) {

	tearing_apply ( whole, rips, out );
	weaving_finish ( how, woven, out );

}

void physics::weaving_finish ( const fabric& how, bool woven, soft_form& of ) {

	stock::list < weaving_edge > edges;
	stock::list < soft_fold > folds;
	stock::list < float > masses;

	masses.resize ( of.rest.count ( ) );
	of.light.clear ( );
	of.links.clear ( );

	for ( const soft_face& face : of.faces )
		for ( int32_t point : face.points )
			masses [ point ] += weaving_area ( of, face ) * how.weight / 3.0f * forms_treat ( of, &point, 1, &soft_treat::heavy );

	for ( float mass : masses )
		of.light.push ( mass > 0.0f ? 1.0f / mass : 0.0f );

	weaving_edges ( of, edges );

	for ( const weaving_edge& edge : edges ) {

		stock::vector3 along = of.rest [ edge.ends [ 1 ] ] - of.rest [ edge.ends [ 0 ] ];
		float length = stock::length ( along );
		bool slants = woven && stock::min ( stock::abs ( along.x ), stock::abs ( along.y ) ) > length * WEAVING_SLANT;
		soft_link& link = of.links.emplace ( );

		link.points [ 0 ] = edge.ends [ 0 ];
		link.points [ 1 ] = edge.ends [ 1 ];
		link.rest = length;
		link.firm = WEAVING_PULL / stock::max ( slants ? how.shear : how.stretch, WEAVING_GIVE_LEAST ) * forms_treat ( of, edge.ends, 2, &soft_treat::firm );
		link.strong = stock::min ( forms_treat ( of, edge.ends, 1, &soft_treat::strong ), forms_treat ( of, edge.ends + 1, 1, &soft_treat::strong ) );
		link.give = length * length / ( link.firm * edge.area );

		if ( edge.far [ 1 ] >= 0 && how.bend > 0.0f )
			folds.push ( weaving_fold ( of, edge, how.bend * forms_treat ( of, edge.ends, 2, &soft_treat::bend ) ) );

	}

	forms_pack_links ( of );
	forms_pack_folds ( folds, of );

}

void physics::weaving_edges ( const soft_form& of, stock::list < weaving_edge >& out ) {

	stock::list < weaving_side > sides;

	out.clear ( );

	for ( int32_t f = 0; f < of.faces.count ( ); f++ ) {

		const soft_face& face = of.faces [ f ];

		for ( int32_t c = 0; c < 3; c++ ) {

			uint64_t a = static_cast < uint64_t > ( face.points [ c ] );
			uint64_t b = static_cast < uint64_t > ( face.points [ ( c + 1 ) % 3 ] );

			sides.push ( { stock::min ( a, b ) << 32 | stock::max ( a, b ), f, face.points [ ( c + 2 ) % 3 ] } );

		}

	}

	stock::sort_stable ( sides, [ ] ( const weaving_side& a, const weaving_side& b ) {

		return a.key < b.key;

	} );

	for ( int32_t i = 0; i < sides.count ( ); i++ ) {

		const weaving_side& side = sides [ i ];

		if ( i > 0 && sides [ i - 1 ].key == side.key ) {

			if ( out.back ( ).far [ 1 ] < 0 )
				out.back ( ).far [ 1 ] = side.far;

		} else {

			weaving_edge& made = out.emplace ( );

			made.ends [ 0 ] = static_cast < int32_t > ( side.key >> 32 );
			made.ends [ 1 ] = static_cast < int32_t > ( side.key & 0xFFFFFFFFu );
			made.far [ 0 ] = side.far;

		}

		out.back ( ).area += weaving_area ( of, of.faces [ side.face ] );

	}

}

float physics::weaving_area ( const soft_form& of, const soft_face& face ) {

	stock::vector3 a = of.rest [ face.points [ 0 ] ];

	return stock::length ( stock::cross ( of.rest [ face.points [ 1 ] ] - a, of.rest [ face.points [ 2 ] ] - a ) ) * 0.5f;

}

physics::soft_fold physics::weaving_fold ( const soft_form& of, const weaving_edge& edge, float bend ) {

	soft_fold made;
	stock::vector3 a = of.rest [ edge.ends [ 0 ] ];
	stock::vector3 b = of.rest [ edge.ends [ 1 ] ];
	stock::vector3 c = of.rest [ edge.far [ 0 ] ];
	stock::vector3 d = of.rest [ edge.far [ 1 ] ];
	float at_a [ 2 ] = { weaving_cotangent ( b - a, c - a ), weaving_cotangent ( b - a, d - a ) };
	float at_b [ 2 ] = { weaving_cotangent ( a - b, c - b ), weaving_cotangent ( a - b, d - b ) };

	made.points [ 0 ] = edge.ends [ 0 ];
	made.points [ 1 ] = edge.ends [ 1 ];
	made.points [ 2 ] = edge.far [ 0 ];
	made.points [ 3 ] = edge.far [ 1 ];
	made.shares [ 0 ] = at_b [ 0 ] + at_b [ 1 ];
	made.shares [ 1 ] = at_a [ 0 ] + at_a [ 1 ];
	made.shares [ 2 ] = -at_a [ 0 ] - at_b [ 0 ];
	made.shares [ 3 ] = -at_a [ 1 ] - at_b [ 1 ];
	made.rest = stock::length ( ( a - d ) * made.shares [ 0 ] + ( b - d ) * made.shares [ 1 ] + ( c - d ) * made.shares [ 2 ] );
	made.give = edge.area / stock::max ( bend, WEAVING_BEND_LEAST );

	return made;

}

float physics::weaving_cotangent ( stock::vector3 a, stock::vector3 b ) {

	return stock::dot ( a, b ) / stock::max ( stock::length ( stock::cross ( a, b ) ), WEAVING_AREA_LEAST );

}