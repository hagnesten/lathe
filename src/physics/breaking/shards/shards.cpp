#include "physics/breaking/shards/shards.h"
#include "physics/geometry/outlines/outlines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"

bool physics::shards_build ( const fill_surface& from, const shard_rule& how, shard_set& out, stock::text& why ) {

	stock::list < shard_face > whole;
	stock::list < stock::vector3 > seeds;
	stock::list < int32_t > names;

	out = shard_set ( );
	shards_faces ( from, whole );

	for ( const shard_face& face : whole )
		for ( const shard_corner& corner : face.corners )
			out.box = bounds_add ( out.box, corner.at );

	if ( whole.empty ( ) ) {

		why = stock::text ( "the shape has no surface to break" );

		return false;

	}

	shards_seeds ( out.box, how, seeds );

	for ( int32_t i = 0; i < seeds.count ( ); i++ ) {

		shard_piece made;

		shards_cell ( whole, seeds, i, 0, made.faces );

		if ( !shards_finish ( made ) )
			continue;

		made.number = out.pieces.count ( );
		out.volume += made.volume;
		out.pieces.push ( stock::move ( made ) );
		names.push ( i );

	}

	for ( shard_piece& piece : out.pieces ) {

		stock::list < float > shared;

		shared.resize ( seeds.count ( ) );

		for ( shard_face& face : piece.faces )
			if ( face.side != SHARDS_OUTSIDE )
				shared [ face.side ] += stock::length ( stock::cross ( face.corners [ 1 ].at - face.corners [ 0 ].at, face.corners [ 2 ].at - face.corners [ 0 ].at ) ) * 0.5f;

		for ( shard_face& face : piece.faces )
			if ( face.side != SHARDS_OUTSIDE )
				face.side = names.find ( face.side );

		for ( int32_t k = 0; k < names.count ( ); k++ )
			if ( shared [ names [ k ] ] > SHARDS_TOUCHING * stock::length_squared ( out.box.most - out.box.least ) )
				piece.next.push ( k );

	}

	if ( out.pieces.empty ( ) )
		why = stock::text ( "the shape is too thin to break" );

	return !out.pieces.empty ( );

}

void physics::shards_faces ( const fill_surface& from, stock::list < shard_face >& out ) {

	stock::list < int32_t > order;
	stock::list < stock::vector3 > flat;
	stock::list < stock::vector3 > normals;

	for ( int32_t i = 0; i + 2 < from.corners.count ( ); i += 3 ) {

		stock::vector3 a = from.points [ from.corners [ i ] ];
		stock::vector3 across = stock::cross ( from.points [ from.corners [ i + 1 ] ] - a, from.points [ from.corners [ i + 2 ] ] - a );

		for ( int32_t c = 0; c < 3; c++ ) {

			order.push ( i + c );
			flat.push ( across );
			normals.push ( { } );

		}

	}

	auto place = [ & ] ( int32_t corner ) {

		return from.points [ from.corners [ corner ] ];

	};

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return shards_before ( place ( a ), place ( b ) );

	} );

	for ( int32_t first = 0; first < order.count ( ); ) {

		int32_t last = first;

		while ( last < order.count ( ) && place ( order [ last ] ) == place ( order [ first ] ) )
			last++;

		for ( int32_t i = first; i < last; i++ )
			for ( int32_t k = first; k < last; k++ )
				if ( stock::dot ( stock::normalize ( flat [ order [ i ] ] ), stock::normalize ( flat [ order [ k ] ] ) ) > SHARDS_CREASE )
					normals [ order [ i ] ] = normals [ order [ i ] ] + flat [ order [ k ] ];

		first = last;

	}

	out.clear ( );

	for ( int32_t i = 0; i + 2 < from.corners.count ( ); i += 3 ) {

		shard_face& made = out.emplace ( );

		made.look = i / 3 < from.looks.count ( ) ? from.looks [ i / 3 ] : 0;

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t point = from.corners [ i + c ];

			made.corners [ c ] = { from.points [ point ], stock::normalize ( normals [ i + c ] ), point < from.pictures.count ( ) ? from.pictures [ point ] : stock::vector2 ( ) };

		}

	}

}

void physics::shards_seeds ( const bounds& box, const shard_rule& how, stock::list < stock::vector3 >& out ) {

	stock::random_state luck = stock::random_seeded ( how.seed, 0 );
	stock::vector3 size = box.most - box.least;
	int32_t count = stock::clamp ( how.pieces, 1, SHARDS_MOST );
	float crowd = stock::clamp ( how.crowd, 0.0f, 1.0f );

	out.clear ( );

	while ( out.count ( ) < count ) {

		stock::vector3 best;
		float most = -1.0f;

		for ( int32_t i = 0; i < SHARDS_TRIES; i++ ) {

			stock::vector3 at;
			float least = stock::float_most;

			at.x = box.least.x + size.x * stock::random_unit ( luck );
			at.y = box.least.y + size.y * stock::random_unit ( luck );
			at.z = box.least.z + size.z * stock::random_unit ( luck );

			for ( stock::vector3 other : out )
				least = stock::min ( least, stock::length_squared ( other - at ) );

			if ( least > most ) {

				most = least;
				best = at;

			}

		}

		out.push ( best );

	}

	for ( stock::vector3& at : out ) {

		float near = stock::random_unit ( luck );

		at = how.hit + ( at - how.hit ) * ( 1.0f - crowd * ( 1.0f - near * near ) );

	}

}

void physics::shards_cell ( const stock::list < shard_face >& whole, const stock::list < stock::vector3 >& seeds, int32_t which, int32_t sides, stock::list < shard_face >& out ) {

	stock::list < int32_t > order;
	stock::vector3 middle = seeds [ which ];

	for ( int32_t k = 0; k < seeds.count ( ); k++ )
		if ( k != which )
			order.push ( k );

	stock::sort_stable ( order, [ & ] ( int32_t a, int32_t b ) {

		return stock::length_squared ( seeds [ a ] - middle ) < stock::length_squared ( seeds [ b ] - middle );

	} );

	out = whole;

	for ( int32_t k : order ) {

		stock::vector3 apart = seeds [ k ] - middle;
		float far = stock::length ( apart );
		float reach = 0.0f;

		for ( const shard_face& face : out )
			for ( const shard_corner& corner : face.corners )
				reach = stock::max ( reach, stock::length ( corner.at - middle ) );

		if ( far * 0.5f > reach || !( far > 0.0f ) )
			break;

		shards_cut ( out, apart / far, stock::dot ( apart / far, ( seeds [ k ] + middle ) * 0.5f ), sides + k );

	}

}

void physics::shards_cut ( stock::list < shard_face >& faces, stock::vector3 normal, float offset, int32_t side ) {

	stock::list < shard_face > kept;
	stock::list < shard_edge > edges;

	for ( const shard_face& face : faces ) {

		shard_corner corners [ 4 ];
		float above [ 3 ] = { };
		int32_t count = 0;
		shard_edge edge;
		bool crossed = false;

		for ( int32_t c = 0; c < 3; c++ )
			above [ c ] = stock::dot ( normal, face.corners [ c ].at ) - offset;

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t next = ( c + 1 ) % 3;

			if ( above [ c ] <= 0.0f )
				corners [ count++ ] = face.corners [ c ];

			if ( ( above [ c ] <= 0.0f ) == ( above [ next ] <= 0.0f ) )
				continue;

			corners [ count ] = shards_between ( face.corners [ c ], face.corners [ next ], above [ c ], above [ next ] );
			crossed = true;

			if ( above [ c ] <= 0.0f )
				edge.to = corners [ count ].at;
			else
				edge.from = corners [ count ].at;

			count++;

		}

		for ( int32_t c = 1; c + 1 < count; c++ )
			kept.push ( { { corners [ 0 ], corners [ c ], corners [ c + 1 ] }, face.side, face.look } );

		if ( crossed && !( edge.from == edge.to ) )
			edges.push ( edge );

	}

	shards_cap ( edges, normal, side, kept );
	stock::swap ( faces, kept );

}

physics::shard_corner physics::shards_between ( const shard_corner& a, const shard_corner& b, float above_a, float above_b ) {

	if ( above_a == 0.0f )
		return a;

	if ( above_b == 0.0f )
		return b;

	if ( shards_before ( b.at, a.at ) )
		return shards_between ( b, a, above_b, above_a );

	float share = above_a / ( above_a - above_b );

	return { stock::lerp ( a.at, b.at, share ), stock::normalize ( stock::lerp ( a.normal, b.normal, share ) ), stock::lerp ( a.picture, b.picture, share ) };

}

void physics::shards_cap ( stock::list < shard_edge >& edges, stock::vector3 normal, int32_t side, stock::list < shard_face >& out ) {

	stock::list < shard_loop > loops;
	stock::list < shard_loop > holes;
	stock::vector3 across = stock::any_perpendicular ( normal );
	stock::vector3 up = stock::cross ( normal, across );

	shards_loops ( edges, across, up, loops );

	for ( int32_t i = 0; i < loops.count ( ); i++ )
		if ( loops [ i ].area < 0.0f )
			holes.push ( loops [ i ] );

	for ( shard_loop& loop : loops ) {

		stock::list < int32_t > left;

		if ( !( loop.area > 0.0f ) )
			continue;

		shards_bridge ( loop, holes );

		for ( int32_t i = 0; i < loop.points.count ( ); i++ )
			left.push ( i );

		while ( left.count ( ) >= 3 ) {

			int32_t at = outlines_ear ( loop.points, left );
			const int32_t corners [ 3 ] = { left [ ( at + left.count ( ) - 1 ) % left.count ( ) ], left [ at ], left [ ( at + 1 ) % left.count ( ) ] };
			shard_face made;

			made.side = side;

			for ( int32_t c = 0; c < 3; c++ )
				made.corners [ c ] = { loop.places [ corners [ c ] ], normal, loop.points [ corners [ c ] ] };

			out.push ( made );
			left.remove ( at );

		}

	}

}

void physics::shards_loops ( stock::list < shard_edge >& edges, stock::vector3 across, stock::vector3 up, stock::list < shard_loop >& out ) {

	stock::list < uint8_t > used;

	stock::sort_stable ( edges, [ ] ( const shard_edge& a, const shard_edge& b ) {

		return shards_before ( a.from, b.from );

	} );

	used.resize ( edges.count ( ) );

	for ( int32_t first = 0; first < edges.count ( ); first++ ) {

		shard_loop made;
		int32_t at = first;

		while ( at >= 0 && !used [ at ] ) {

			stock::vector3 to = edges [ at ].to;

			used [ at ] = 1;
			made.places.push ( edges [ at ].from );
			made.points.push ( { stock::dot ( across, edges [ at ].from ), stock::dot ( up, edges [ at ].from ) } );

			int32_t next = stock::count_below ( edges, [ & ] ( const shard_edge& edge ) {

				return shards_before ( edge.from, to );

			} );

			while ( next < edges.count ( ) && edges [ next ].from == to && used [ next ] )
				next++;

			at = next < edges.count ( ) && edges [ next ].from == to ? next : -1;

		}

		if ( made.points.count ( ) < 3 )
			continue;

		made.area = outlines_area ( made.points );
		out.push ( stock::move ( made ) );

	}

}

void physics::shards_bridge ( shard_loop& into, stock::list < shard_loop >& holes ) {

	while ( true ) {

		float least = stock::float_most;
		int32_t hole = -1;
		int32_t from = 0;
		int32_t to = 0;

		for ( int32_t h = 0; h < holes.count ( ); h++ ) {

			if ( !shards_within ( into, holes [ h ].points [ 0 ] ) )
				continue;

			for ( int32_t i = 0; i < into.points.count ( ); i++ ) {

				for ( int32_t k = 0; k < holes [ h ].points.count ( ); k++ ) {

					float apart = stock::length_squared ( into.points [ i ] - holes [ h ].points [ k ] );

					if ( apart >= least )
						continue;

					least = apart;
					hole = h;
					from = i;
					to = k;

				}

			}

		}

		if ( hole < 0 )
			return;

		shard_loop made;
		const shard_loop& other = holes [ hole ];

		auto take = [ & ] ( const shard_loop& loop, int32_t first, int32_t count ) {

			for ( int32_t i = 0; i < count; i++ ) {

				int32_t at = ( first + i ) % loop.points.count ( );

				made.points.push ( loop.points [ at ] );
				made.places.push ( loop.places [ at ] );

			}

		};

		take ( into, 0, from + 1 );
		take ( other, to, other.points.count ( ) + 1 );
		take ( into, from, into.points.count ( ) - from );
		made.area = into.area + other.area;
		into = stock::move ( made );
		holes.remove ( hole );

	}

}

bool physics::shards_within ( const shard_loop& loop, stock::vector2 point ) {

	bool inside = false;

	for ( int32_t i = 0; i < loop.points.count ( ); i++ ) {

		stock::vector2 a = loop.points [ i ];
		stock::vector2 b = loop.points [ ( i + 1 ) % loop.points.count ( ) ];

		if ( ( a.y > point.y ) != ( b.y > point.y ) && point.x < a.x + ( b.x - a.x ) * ( point.y - a.y ) / ( b.y - a.y ) )
			inside = !inside;

	}

	return inside;

}

bool physics::shards_finish ( shard_piece& of ) {

	stock::list < stock::vector3 > points;
	stock::text why;
	hull made;
	float six = 0.0f;

	of.solids.clear ( );

	if ( of.faces.empty ( ) )
		return false;

	stock::vector3 middle = of.faces [ 0 ].corners [ 0 ].at;

	for ( const shard_face& face : of.faces ) {

		six += stock::dot ( face.corners [ 0 ].at - middle, stock::cross ( face.corners [ 1 ].at - middle, face.corners [ 2 ].at - middle ) );

		for ( const shard_corner& corner : face.corners )
			points.push ( corner.at );

	}

	stock::sort_stable ( points, shards_before );

	int32_t kept = 0;

	for ( int32_t i = 0; i < points.count ( ); i++ )
		if ( kept == 0 || !( points [ kept - 1 ] == points [ i ] ) )
			points [ kept++ ] = points [ i ];

	of.volume = six / 6.0f;

	if ( !( of.volume > 0.0f ) || !hulls_wrap ( points.data ( ), kept, made, why ) )
		return false;

	of.box = made.box;
	of.center = made.centroid;
	of.solids.push ( stock::move ( made ) );

	return true;

}

bool physics::shards_before ( stock::vector3 a, stock::vector3 b ) {

	return a.x != b.x ? a.x < b.x : a.y != b.y ? a.y < b.y : a.z < b.z;

}