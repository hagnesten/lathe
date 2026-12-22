#include "physics/geometry/hulls/hulls.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

constinit const physics::hull_edge physics::hulls_box_edges [ 24 ] = {

	{ 1, 11, 0, 0 }, { 2, 23, 4, 0 }, { 3, 12, 6, 0 }, { 0, 16, 2, 0 },
	{ 5, 18, 1, 1 }, { 6, 14, 3, 1 }, { 7, 21, 7, 1 }, { 4, 9, 5, 1 },
	{ 9, 19, 0, 2 }, { 10, 7, 1, 2 }, { 11, 20, 5, 2 }, { 8, 0, 4, 2 },
	{ 13, 2, 2, 3 }, { 14, 22, 6, 3 }, { 15, 5, 7, 3 }, { 12, 17, 3, 3 },
	{ 17, 3, 0, 4 }, { 18, 15, 2, 4 }, { 19, 4, 3, 4 }, { 16, 8, 1, 4 },
	{ 21, 10, 4, 5 }, { 22, 6, 5, 5 }, { 23, 13, 7, 5 }, { 20, 1, 6, 5 }

};

double physics::hulls_cell_length ( const hull_cell& cell ) {

	double x = static_cast < double > ( cell.x );
	double y = static_cast < double > ( cell.y );
	double z = static_cast < double > ( cell.z );

	return stock::sqrt ( x * x + y * y + z * z );

}

bool physics::hulls_triangle_plane ( const hull_cell* cells, float step, hull_triangle& face ) {

	const hull_cell& a = cells [ face.corners [ 0 ] ];
	const hull_cell& b = cells [ face.corners [ 1 ] ];
	const hull_cell& c = cells [ face.corners [ 2 ] ];
	hull_cell first = { b.x - a.x, b.y - a.y, b.z - a.z };
	hull_cell second = { c.x - a.x, c.y - a.y, c.z - a.z };
	hull_cell third = { c.x - b.x, c.y - b.y, c.z - b.z };

	face.way = { first.y * second.z - first.z * second.y, first.z * second.x - first.x * second.z, first.x * second.y - first.y * second.x };

	double size = hulls_cell_length ( face.way );

	if ( !( size > 0.0 ) )
		return false;

	double longest = stock::max ( hulls_cell_length ( first ), stock::max ( hulls_cell_length ( second ), hulls_cell_length ( third ) ) );

	face.normal = { static_cast < float > ( static_cast < double > ( face.way.x ) / size ), static_cast < float > ( static_cast < double > ( face.way.y ) / size ), static_cast < float > ( static_cast < double > ( face.way.z ) / size ) };
	face.scale = static_cast < double > ( step ) / size;
	face.width = static_cast < float > ( size / longest ) * step;

	return true;

}

int64_t physics::hulls_triangle_side ( const hull_cell* cells, const hull_triangle& face, int32_t point ) {

	const hull_cell& from = cells [ face.corners [ 0 ] ];
	const hull_cell& to = cells [ point ];

	return ( to.x - from.x ) * face.way.x + ( to.y - from.y ) * face.way.y + ( to.z - from.z ) * face.way.z;

}

float physics::hulls_triangle_above ( const hull_cell* cells, const hull_triangle& face, int32_t point ) {

	return static_cast < float > ( static_cast < double > ( hulls_triangle_side ( cells, face, point ) ) * face.scale );

}

int32_t physics::hulls_triangle_with_edge ( const stock::list < hull_triangle >& faces, int32_t from, int32_t to ) {

	for ( int32_t f = 0; f < faces.count ( ); f++ ) {

		const hull_triangle& face = faces [ f ];

		if ( !face.alive )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			if ( face.corners [ k ] == from && face.corners [ ( k + 1 ) % 3 ] == to )
				return f;

	}

	return -1;

}

bool physics::hulls_build ( const stock::vector3* points, int32_t count, hull& out, stock::text& why, int32_t corners_most ) {

	out = hull ( );

	if ( !points || count < 4 ) {

		why = stock::text ( "a hull needs at least four points" );

		return false;

	}

	if ( count > HULLS_INPUT_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a hull is built from at most " ).number ( HULLS_INPUT_MOST ).add ( " points" ).get ( ) );

		return false;

	}

	bounds box;
	float reach = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 p = points [ i ];

		if ( !stock::is_finite ( p.x ) || !stock::is_finite ( p.y ) || !stock::is_finite ( p.z ) ) {

			why = stock::text ( "a point is not a finite number" );

			return false;

		}

		box = bounds_add ( box, p );

	}

	reach = stock::max ( stock::abs ( box.least.x ), stock::abs ( box.most.x ) ) + stock::max ( stock::abs ( box.least.y ), stock::abs ( box.most.y ) ) + stock::max ( stock::abs ( box.least.z ), stock::abs ( box.most.z ) );

	float size = stock::length ( box.most - box.least );
	float tolerance = stock::max ( 3.0f * stock::float_epsilon * reach, size * HULLS_LEVEL );

	if ( !( size > tolerance ) ) {

		why = stock::text ( "all the points are the same" );

		return false;

	}

	int32_t low [ 3 ] = { };
	int32_t high [ 3 ] = { };

	for ( int32_t i = 1; i < count; i++ ) {

		const float values [ 3 ] = { points [ i ].x, points [ i ].y, points [ i ].z };

		for ( int32_t a = 0; a < 3; a++ ) {

			const float lows [ 3 ] = { points [ low [ a ] ].x, points [ low [ a ] ].y, points [ low [ a ] ].z };
			const float highs [ 3 ] = { points [ high [ a ] ].x, points [ high [ a ] ].y, points [ high [ a ] ].z };

			if ( values [ a ] < lows [ a ] )
				low [ a ] = i;

			if ( values [ a ] > highs [ a ] )
				high [ a ] = i;

		}

	}

	const float extents [ 3 ] = { box.most.x - box.least.x, box.most.y - box.least.y, box.most.z - box.least.z };
	int32_t axis = extents [ 1 ] > extents [ 0 ] ? 1 : 0;

	axis = extents [ 2 ] > extents [ axis ] ? 2 : axis;

	int32_t first = low [ axis ];
	int32_t second = high [ axis ];
	stock::vector3 line = stock::normalize ( points [ second ] - points [ first ] );
	int32_t third = -1;
	float farthest = tolerance;

	for ( int32_t i = 0; i < count; i++ ) {

		float away = stock::length ( stock::cross ( points [ i ] - points [ first ], line ) );

		if ( away > farthest ) {

			farthest = away;
			third = i;

		}

	}

	if ( third < 0 ) {

		why = stock::text ( "the points lie on one line" );

		return false;

	}

	stock::vector3 flat = stock::normalize ( stock::cross ( points [ second ] - points [ first ], points [ third ] - points [ first ] ) );
	int32_t fourth = -1;

	farthest = tolerance;

	for ( int32_t i = 0; i < count; i++ ) {

		float away = stock::abs ( stock::dot ( points [ i ] - points [ first ], flat ) );

		if ( away > farthest ) {

			farthest = away;
			fourth = i;

		}

	}

	if ( fourth < 0 ) {

		why = stock::text ( "the points lie in one plane" );

		return false;

	}

	stock::list < hull_triangle > faces;
	stock::list < uint8_t > used;
	stock::list < hull_cell > cells;
	float step = extents [ axis ] / HULLS_STEPS;
	const int32_t start [ 4 ] [ 3 ] = { { first, second, third }, { first, fourth, second }, { second, fourth, third }, { third, fourth, first } };
	const int32_t across [ 4 ] = { fourth, third, first, second };

	used.fill ( count, 0 );
	cells.reserve ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		stock::vector3 from = ( points [ i ] - box.least ) / step;

		cells.push ( { stock::round_to_int64 ( from.x ), stock::round_to_int64 ( from.y ), stock::round_to_int64 ( from.z ) } );

	}

	used [ first ] = 1;
	used [ second ] = 1;
	used [ third ] = 1;
	used [ fourth ] = 1;

	for ( int32_t f = 0; f < 4; f++ ) {

		hull_triangle made;

		made.corners [ 0 ] = start [ f ] [ 0 ];
		made.corners [ 1 ] = start [ f ] [ 1 ];
		made.corners [ 2 ] = start [ f ] [ 2 ];

		if ( !hulls_triangle_plane ( cells.data ( ), step, made ) || hulls_triangle_side ( cells.data ( ), made, across [ f ] ) == 0 ) {

			why = stock::text ( "the points lie in one plane" );

			return false;

		}

		if ( hulls_triangle_side ( cells.data ( ), made, across [ f ] ) > 0 ) {

			stock::swap ( made.corners [ 1 ], made.corners [ 2 ] );
			hulls_triangle_plane ( cells.data ( ), step, made );

		}

		faces.push ( made );

	}

	stock::list < int32_t > visible;
	stock::list < int32_t > horizon;

	for ( int32_t round = 4; round < corners_most; round++ ) {

		int32_t eye = -1;
		float best = tolerance;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( used [ i ] )
				continue;

			float highest = -FRAMES_HUGE;

			for ( const hull_triangle& face : faces ) {

				if ( !face.alive )
					continue;

				float above = hulls_triangle_above ( cells.data ( ), face, i );

				highest = stock::max ( highest, above );

				if ( above > best ) {

					best = above;
					eye = i;

				}

			}

			if ( highest <= tolerance )
				used [ i ] = 1;

		}

		if ( eye < 0 )
			break;

		used [ eye ] = 1;
		visible.clear ( );
		horizon.clear ( );

		for ( int32_t f = 0; f < faces.count ( ); f++ )
			if ( faces [ f ].alive && hulls_triangle_side ( cells.data ( ), faces [ f ], eye ) > 0 )
				visible.push ( f );

		for ( int32_t f : visible ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = faces [ f ].corners [ k ];
				int32_t b = faces [ f ].corners [ ( k + 1 ) % 3 ];
				int32_t other = hulls_triangle_with_edge ( faces, b, a );

				if ( other < 0 ) {

					why = stock::text ( "the hull came apart while it was built" );

					return false;

				}

				if ( !visible.has ( other ) ) {

					horizon.push ( a );
					horizon.push ( b );

				}

			}

		}

		for ( int32_t f : visible )
			faces [ f ].alive = false;

		for ( int32_t h = 0; h + 1 < horizon.count ( ); h += 2 ) {

			hull_triangle made;

			made.corners [ 0 ] = horizon [ h ];
			made.corners [ 1 ] = horizon [ h + 1 ];
			made.corners [ 2 ] = eye;

			if ( !hulls_triangle_plane ( cells.data ( ), step, made ) ) {

				why = stock::text ( "a face of the hull has no area" );

				return false;

			}

			faces.push ( made );

		}

		if ( faces.count ( ) > HULLS_INPUT_MOST * 8 ) {

			stock::list < hull_triangle > kept;

			for ( const hull_triangle& face : faces )
				if ( face.alive )
					kept.push ( face );

			faces = stock::move ( kept );

		}

	}

	stock::list < int32_t > group;
	stock::list < int32_t > members;
	stock::list < int32_t > border;
	stock::list < int32_t > loops;
	stock::list < int32_t > sizes;

	group.fill ( faces.count ( ), -1 );

	for ( int32_t turn = 0; turn < faces.count ( ) * 2; turn++ ) {

		int32_t seed = turn % faces.count ( );
		bool sliver = faces [ seed ].width <= tolerance * HULLS_SLIVER;

		if ( !faces [ seed ].alive || group [ seed ] >= 0 || ( sliver && turn < faces.count ( ) ) )
			continue;

		const hull_triangle& base = faces [ seed ];

		members.clear ( );
		members.push ( seed );
		group [ seed ] = seed;

		for ( int32_t m = 0; m < members.count ( ); m++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = faces [ members [ m ] ].corners [ k ];
				int32_t b = faces [ members [ m ] ].corners [ ( k + 1 ) % 3 ];
				int32_t other = hulls_triangle_with_edge ( faces, b, a );

				if ( other < 0 || group [ other ] >= 0 || ( faces [ other ].width > tolerance * HULLS_SLIVER && stock::dot ( faces [ other ].normal, base.normal ) < HULLS_MERGE_COSINE ) )
					continue;

				bool flat = true;

				for ( int32_t c = 0; c < 3; c++ )
					flat = flat && stock::abs ( hulls_triangle_above ( cells.data ( ), base, faces [ other ].corners [ c ] ) ) <= tolerance * 4.0f;

				if ( !flat )
					continue;

				group [ other ] = seed;
				members.push ( other );

			}

		}

		border.clear ( );

		for ( int32_t member : members ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = faces [ member ].corners [ k ];
				int32_t b = faces [ member ].corners [ ( k + 1 ) % 3 ];
				int32_t other = hulls_triangle_with_edge ( faces, b, a );

				if ( other < 0 || group [ other ] != seed ) {

					border.push ( a );
					border.push ( b );

				}

			}

		}

		int32_t edges = border.count ( ) / 2;
		int32_t mark = loops.count ( );
		int32_t at = 0;
		bool closed = false;

		for ( int32_t step = 0; step < edges; step++ ) {

			loops.push ( border [ at * 2 ] );

			int32_t next = -1;

			for ( int32_t e = 0; e < edges && next < 0; e++ )
				if ( border [ e * 2 ] == border [ at * 2 + 1 ] )
					next = e;

			if ( next < 0 )
				break;

			at = next;

			if ( at == 0 ) {

				closed = step == edges - 1;

				break;

			}

		}

		if ( closed && members.count ( ) > 0 ) {

			sizes.push ( loops.count ( ) - mark );

			continue;

		}

		loops.cut ( mark );

		for ( int32_t member : members ) {

			for ( int32_t c = 0; c < 3; c++ )
				loops.push ( faces [ member ].corners [ c ] );

			sizes.push ( 3 );

		}

	}

	stock::list < stock::vector3 > all;

	all.add ( points, count );

	if ( !hulls_from_loops ( all, loops, sizes, out, why ) )
		return false;

	out.tolerance = tolerance;

	return true;

}

bool physics::hulls_wrap ( const stock::vector3* points, int32_t count, hull& out, stock::text& why ) {

	constexpr int32_t around = 2 * HULLS_WRAP_STEPS + 1;
	stock::list < stock::vector3 > ways;
	stock::list < stock::vector3 > ends;
	stock::list < float > reaches;

	for ( int32_t i = 0; i < around * around * around; i++ ) {

		int32_t x = i % around - HULLS_WRAP_STEPS;
		int32_t y = i / around % around - HULLS_WRAP_STEPS;
		int32_t z = i / around / around - HULLS_WRAP_STEPS;

		if ( stock::abs ( x ) + stock::abs ( y ) + stock::abs ( z ) == HULLS_WRAP_STEPS )
			ways.push ( { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) } );

	}

	if ( count <= ways.count ( ) )
		return hulls_build ( points, count, out, why, HULLS_WRAP_CORNERS );

	ends.fill ( ways.count ( ), points [ 0 ] );
	reaches.fill ( ways.count ( ), -FRAMES_HUGE );

	for ( int32_t i = 0; i < count; i++ ) {

		for ( int32_t w = 0; w < ways.count ( ); w++ ) {

			float reach = stock::dot ( ways [ w ], points [ i ] );

			if ( reach > reaches [ w ] ) {

				reaches [ w ] = reach;
				ends [ w ] = points [ i ];

			}

		}

	}

	return hulls_build ( ends.data ( ), ends.count ( ), out, why, HULLS_WRAP_CORNERS );

}

bool physics::hulls_from_loops ( const stock::list < stock::vector3 >& points, const stock::list < int32_t >& loops, const stock::list < int32_t >& sizes, hull& out, stock::text& why ) {

	stock::list < int32_t > remap;
	stock::list < hull_edge_key > keys;
	int32_t at = 0;

	out = hull ( );
	remap.fill ( points.count ( ), -1 );

	for ( int32_t corner : loops ) {

		if ( corner < 0 || corner >= points.count ( ) ) {

			why = stock::text ( "a face names a corner that does not exist" );

			return false;

		}

		if ( remap [ corner ] < 0 ) {

			remap [ corner ] = out.points.count ( );
			out.points.push ( points [ corner ] );

		}

	}

	if ( out.points.count ( ) > HULLS_POINTS_MOST || sizes.count ( ) > HULLS_FACES_MOST || loops.count ( ) > HULLS_EDGES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a hull has at most " ).number ( HULLS_POINTS_MOST ).add ( " corners, " ).number ( HULLS_FACES_MOST ).add ( " faces and " ).number ( HULLS_EDGES_MOST ).add ( " edges" ).get ( ) );
		out = hull ( );

		return false;

	}

	for ( int32_t f = 0; f < sizes.count ( ); f++ ) {

		int32_t size = sizes [ f ];
		stock::vector3 normal;
		hull_face face;

		if ( size < 3 || at + size > loops.count ( ) ) {

			why = stock::text ( "a face has fewer than three corners" );
			out = hull ( );

			return false;

		}

		for ( int32_t k = 0; k < size; k++ ) {

			stock::vector3 here = points [ loops [ at + k ] ];
			stock::vector3 next = points [ loops [ at + ( k + 1 ) % size ] ];

			normal.x += ( here.y - next.y ) * ( here.z + next.z );
			normal.y += ( here.z - next.z ) * ( here.x + next.x );
			normal.z += ( here.x - next.x ) * ( here.y + next.y );

		}

		float length = stock::length ( normal );

		if ( !( length > FRAMES_TINY ) ) {

			why = stock::text ( "a face of the hull has no area" );
			out = hull ( );

			return false;

		}

		face.normal = normal / length;
		face.offset = -FRAMES_HUGE;
		face.edge = out.edges.count ( );

		for ( int32_t k = 0; k < size; k++ ) {

			hull_edge edge;

			edge.origin = remap [ loops [ at + k ] ];
			edge.next = face.edge + ( k + 1 ) % size;
			edge.face = f;
			edge.twin = -1;
			face.offset = stock::max ( face.offset, stock::dot ( face.normal, points [ loops [ at + k ] ] ) );
			out.edges.push ( edge );

		}

		out.faces.push ( face );
		at += size;

	}

	int32_t corners = out.points.count ( );

	for ( int32_t e = 0; e < out.edges.count ( ); e++ ) {

		int32_t from = out.edges [ e ].origin;
		int32_t to = out.edges [ out.edges [ e ].next ].origin;
		hull_edge_key made;

		made.key = static_cast < uint64_t > ( stock::min ( from, to ) ) * static_cast < uint64_t > ( corners ) + static_cast < uint64_t > ( stock::max ( from, to ) );
		made.edge = e;
		keys.push ( made );

	}

	stock::sort_stable ( keys, [ ] ( const hull_edge_key& a, const hull_edge_key& b ) {

		return a.key < b.key;

	} );

	for ( int32_t k = 0; k < keys.count ( ); k += 2 ) {

		bool paired = k + 1 < keys.count ( ) && keys [ k ].key == keys [ k + 1 ].key && ( k + 2 >= keys.count ( ) || keys [ k + 2 ].key != keys [ k ].key );

		if ( paired ) {

			hull_edge& one = out.edges [ keys [ k ].edge ];
			hull_edge& two = out.edges [ keys [ k + 1 ].edge ];

			paired = one.origin == out.edges [ two.next ].origin && two.origin == out.edges [ one.next ].origin;

		}

		if ( !paired ) {

			why = stock::text ( "the faces do not close into a solid" );
			out = hull ( );

			return false;

		}

		out.edges [ keys [ k ].edge ].twin = keys [ k + 1 ].edge;
		out.edges [ keys [ k + 1 ].edge ].twin = keys [ k ].edge;

	}

	for ( stock::vector3 p : out.points )
		out.box = bounds_add ( out.box, p );

	out.tolerance = stock::length ( out.box.most - out.box.least ) * 1.0e-6f;
	hulls_mass ( out );

	if ( !( out.volume > 0.0f ) ) {

		why = stock::text ( "the hull holds no volume" );
		out = hull ( );

		return false;

	}

	return true;

}

bool physics::hulls_prism ( float radius, float height, int32_t sides, hull& out ) {

	stock::list < stock::vector3 > points;
	stock::list < int32_t > loops;
	stock::list < int32_t > sizes;
	stock::text why;
	int32_t count = stock::clamp ( sides, 3, HULLS_SIDES_MOST );
	float half = height * 0.5f;

	for ( int32_t level = 0; level < 2; level++ ) {

		for ( int32_t i = 0; i < count; i++ ) {

			float angle = 2.0f * stock::pi_float * static_cast < float > ( i ) / static_cast < float > ( count );

			points.push ( { radius * stock::cos ( angle ), level == 0 ? -half : half, radius * stock::sin ( angle ) } );

		}

	}

	for ( int32_t i = 0; i < count; i++ )
		loops.push ( i );

	sizes.push ( count );

	for ( int32_t i = count - 1; i >= 0; i-- )
		loops.push ( count + i );

	sizes.push ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t next = ( i + 1 ) % count;

		loops.push ( i );
		loops.push ( count + i );
		loops.push ( count + next );
		loops.push ( next );
		sizes.push ( 4 );

	}

	return hulls_from_loops ( points, loops, sizes, out, why );

}

bool physics::hulls_pyramid ( float radius, float height, int32_t sides, hull& out ) {

	stock::list < stock::vector3 > points;
	stock::list < int32_t > loops;
	stock::list < int32_t > sizes;
	stock::text why;
	int32_t count = stock::clamp ( sides, 3, HULLS_SIDES_MOST );
	float half = height * 0.5f;

	for ( int32_t i = 0; i < count; i++ ) {

		float angle = 2.0f * stock::pi_float * static_cast < float > ( i ) / static_cast < float > ( count );

		points.push ( { radius * stock::cos ( angle ), -half, radius * stock::sin ( angle ) } );

	}

	points.push ( { 0.0f, half, 0.0f } );

	for ( int32_t i = 0; i < count; i++ )
		loops.push ( i );

	sizes.push ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		loops.push ( i );
		loops.push ( count );
		loops.push ( ( i + 1 ) % count );
		sizes.push ( 3 );

	}

	return hulls_from_loops ( points, loops, sizes, out, why );

}

void physics::hulls_mass ( hull& one ) {

	stock::vector3 reference;

	for ( stock::vector3 p : one.points )
		reference = reference + p;

	if ( one.points.count ( ) > 0 )
		reference = reference / static_cast < float > ( one.points.count ( ) );

	double volume = 0.0;
	double center [ 3 ] = { };
	double spread [ 3 ] [ 3 ] = { };

	for ( const hull_face& face : one.faces ) {

		int32_t first = face.edge;
		int32_t edge = one.edges [ first ].next;
		stock::vector3 a = one.points [ one.edges [ first ].origin ] - reference;

		while ( one.edges [ edge ].next != first ) {

			stock::vector3 b = one.points [ one.edges [ edge ].origin ] - reference;
			stock::vector3 c = one.points [ one.edges [ one.edges [ edge ].next ].origin ] - reference;
			double size = static_cast < double > ( stock::dot ( a, stock::cross ( b, c ) ) );
			const double corners [ 3 ] [ 3 ] = { { a.x, a.y, a.z }, { b.x, b.y, b.z }, { c.x, c.y, c.z } };
			double sum [ 3 ] = { };

			for ( int32_t i = 0; i < 3; i++ )
				sum [ i ] = corners [ 0 ] [ i ] + corners [ 1 ] [ i ] + corners [ 2 ] [ i ];

			volume += size / 6.0;

			for ( int32_t i = 0; i < 3; i++ )
				center [ i ] += size * sum [ i ] / 24.0;

			for ( int32_t r = 0; r < 3; r++ ) {

				for ( int32_t c2 = 0; c2 < 3; c2++ ) {

					double own = corners [ 0 ] [ r ] * corners [ 0 ] [ c2 ] + corners [ 1 ] [ r ] * corners [ 1 ] [ c2 ] + corners [ 2 ] [ r ] * corners [ 2 ] [ c2 ];

					spread [ r ] [ c2 ] += size / 120.0 * ( own + sum [ r ] * sum [ c2 ] );

				}

			}

			edge = one.edges [ edge ].next;

		}

	}

	one.volume = static_cast < float > ( volume );

	if ( !( volume > 0.0 ) ) {

		one.centroid = reference;
		one.inertia = stock::matrix3 ( );

		return;

	}

	double middle [ 3 ] = { center [ 0 ] / volume, center [ 1 ] / volume, center [ 2 ] / volume };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			spread [ r ] [ c ] -= volume * middle [ r ] * middle [ c ];

	double trace = spread [ 0 ] [ 0 ] + spread [ 1 ] [ 1 ] + spread [ 2 ] [ 2 ];
	float values [ 3 ] [ 3 ] = { };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			values [ r ] [ c ] = static_cast < float > ( ( r == c ? trace : 0.0 ) - spread [ r ] [ c ] );

	one.centroid = reference + stock::vector3 { static_cast < float > ( middle [ 0 ] ), static_cast < float > ( middle [ 1 ] ), static_cast < float > ( middle [ 2 ] ) };
	one.inertia.columns [ 0 ] = { values [ 0 ] [ 0 ], values [ 1 ] [ 0 ], values [ 2 ] [ 0 ] };
	one.inertia.columns [ 1 ] = { values [ 0 ] [ 1 ], values [ 1 ] [ 1 ], values [ 2 ] [ 1 ] };
	one.inertia.columns [ 2 ] = { values [ 0 ] [ 2 ], values [ 1 ] [ 2 ], values [ 2 ] [ 2 ] };

}

bool physics::hulls_check ( const hull& one, stock::text& why ) {

	int32_t undirected = one.edges.count ( ) / 2;
	float slack = stock::max ( one.tolerance * 8.0f, 1.0e-5f );

	if ( one.points.count ( ) - undirected + one.faces.count ( ) != 2 ) {

		why = stock::text ( "corners, edges and faces break Euler's rule" );

		return false;

	}

	for ( int32_t e = 0; e < one.edges.count ( ); e++ ) {

		const hull_edge& edge = one.edges [ e ];

		if ( edge.twin < 0 || edge.twin >= one.edges.count ( ) || one.edges [ edge.twin ].twin != e || one.edges [ edge.twin ].origin != one.edges [ edge.next ].origin ) {

			why = stock::text ( "an edge and its twin do not match" );

			return false;

		}

	}

	for ( const hull_face& face : one.faces ) {

		for ( stock::vector3 p : one.points ) {

			if ( stock::dot ( face.normal, p ) - face.offset > slack ) {

				why = stock::text ( "a corner lies outside a face" );

				return false;

			}

		}

		int32_t edge = face.edge;
		int32_t steps = 0;

		do {

			if ( stock::abs ( stock::dot ( face.normal, one.points [ one.edges [ edge ].origin ] ) - face.offset ) > slack ) {

				why = stock::text ( "a face is not flat" );

				return false;

			}

			edge = one.edges [ edge ].next;
			steps++;

		} while ( edge != face.edge && steps <= one.edges.count ( ) );

	}

	return true;

}

void physics::hulls_box ( stock::vector3 half, box_hull& out ) {

	for ( int32_t i = 0; i < 8; i++ )
		out.points [ i ] = { ( i & 1 ) ? half.x : -half.x, ( i & 2 ) ? half.y : -half.y, ( i & 4 ) ? half.z : -half.z };

	const stock::vector3 normals [ 6 ] = { { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f } };
	const float offsets [ 6 ] = { half.x, half.x, half.y, half.y, half.z, half.z };

	for ( int32_t f = 0; f < 6; f++ ) {

		out.faces [ f ].normal = normals [ f ];
		out.faces [ f ].offset = offsets [ f ];
		out.faces [ f ].edge = f * 4;

	}

}

physics::hull_view physics::hulls_box_view ( const box_hull& box ) {

	hull_view view;

	view.points = box.points;
	view.edges = hulls_box_edges;
	view.faces = box.faces;
	view.point_count = 8;
	view.edge_count = 24;
	view.face_count = 6;

	return view;

}

physics::hull_view physics::hulls_view ( const hull& one ) {

	hull_view view;

	view.points = one.points.data ( );
	view.edges = one.edges.data ( );
	view.faces = one.faces.data ( );
	view.point_count = one.points.count ( );
	view.edge_count = one.edges.count ( );
	view.face_count = one.faces.count ( );
	view.centroid = one.centroid;

	return view;

}

int32_t physics::hulls_support ( const hull_view& view, stock::vector3 direction ) {

	int32_t best = 0;
	float most = -FRAMES_HUGE;

	for ( int32_t i = 0; i < view.point_count; i++ ) {

		float along = stock::dot ( view.points [ i ], direction );

		if ( along > most ) {

			most = along;
			best = i;

		}

	}

	return best;

}