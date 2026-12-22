#include "physics/geometry/splits/splits.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::splits_build ( const stock::vector3* points, int32_t count, const int32_t* corners, int32_t triangles, const split_settings& how, stock::list < hull >& out, stock::text& why ) {

	stock::list < split_part > parts;
	split_part& whole = parts.emplace ( );
	bounds box;

	out.clear ( );

	for ( int32_t t = 0; t < triangles * 3; t += 3 ) {

		split_face face;

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( corners [ t + c ] < 0 || corners [ t + c ] >= count ) {

				why = stock::text ( "a triangle names a corner that does not exist" );

				return false;

			}

			face.corners [ c ] = points [ corners [ t + c ] ];
			box = bounds_add ( box, face.corners [ c ] );

		}

		face.normal = stock::cross ( face.corners [ 1 ] - face.corners [ 0 ], face.corners [ 2 ] - face.corners [ 0 ] );

		if ( !( stock::dot ( face.normal, face.normal ) > 0.0f ) )
			continue;

		face.normal = stock::normalize ( face.normal );
		whole.faces.push ( face );

	}

	if ( whole.faces.empty ( ) ) {

		why = stock::text ( "it has no triangles" );

		return false;

	}

	if ( !splits_measure ( whole, why ) )
		return false;

	stock::vector3 size = box.most - box.least;
	float longest = stock::max ( size.x, stock::max ( size.y, size.z ) );
	float slack = stock::max ( how.slack, 0.0f ) * longest;
	int32_t most = stock::clamp ( how.most, 1, SPLITS_MOST );
	stock::list < bool > done;

	done.push ( false );

	while ( parts.count ( ) < most ) {

		int32_t worst = -1;

		for ( int32_t i = 0; i < parts.count ( ); i++ )
			if ( !done [ i ] && parts [ i ].deepest > slack && ( worst < 0 || parts [ i ].empty > parts [ worst ].empty ) )
				worst = i;

		if ( worst < 0 )
			break;

		split_cut cut = splits_choose ( parts [ worst ], slack, longest * SPLITS_THIN );

		if ( cut.axis < 0 ) {

			done [ worst ] = true;

			continue;

		}

		split_part low;
		split_part high;

		splits_side ( parts [ worst ].faces, cut.axis, cut.place, false, longest * SPLITS_THIN, low.faces );
		splits_side ( parts [ worst ].faces, cut.axis, cut.place, true, longest * SPLITS_THIN, high.faces );
		splits_measure ( low, why );
		splits_measure ( high, why );
		parts [ worst ] = stock::move ( low );
		parts.push ( stock::move ( high ) );
		done.push ( false );

	}

	splits_join ( parts, slack );

	for ( split_part& part : parts )
		out.push ( stock::move ( part.solid ) );

	return true;

}

bool physics::splits_measure ( split_part& of, stock::text& why ) {

	stock::list < stock::vector3 > points;

	of.empty = 0.0f;
	of.deepest = 0.0f;
	points.reserve ( of.faces.count ( ) * 3 );

	for ( const split_face& face : of.faces )
		for ( stock::vector3 corner : face.corners )
			points.push ( corner );

	if ( points.empty ( ) || !hulls_wrap ( points.data ( ), points.count ( ), of.solid, why ) )
		return false;

	for ( const split_face& face : of.faces ) {

		stock::vector3 middle = ( face.corners [ 0 ] + face.corners [ 1 ] + face.corners [ 2 ] ) * ( 1.0f / 3.0f );
		float depth = splits_depth ( of.solid, middle, face.normal );

		of.empty += depth * depth * splits_area ( face ) * face.weight;
		of.deepest = stock::max ( of.deepest, depth );

		for ( stock::vector3 corner : face.corners )
			of.deepest = stock::max ( of.deepest, splits_depth ( of.solid, ( middle + corner ) * 0.5f, face.normal ) );

	}

	return true;

}

float physics::splits_area ( const split_face& face ) {

	return stock::length ( stock::cross ( face.corners [ 1 ] - face.corners [ 0 ], face.corners [ 2 ] - face.corners [ 0 ] ) ) * 0.5f;

}

void physics::splits_sample ( const split_part& of, split_part& out ) {

	double whole = 0.0;
	double waiting = 0.0;

	for ( const split_face& face : of.faces )
		whole += static_cast < double > ( splits_area ( face ) * face.weight );

	for ( const split_face& face : of.faces ) {

		float area = splits_area ( face );

		waiting += static_cast < double > ( area * face.weight );

		if ( waiting * SPLITS_SAMPLES < whole )
			continue;

		out.faces.push ( face );
		out.faces.back ( ).weight = static_cast < float > ( waiting ) / area;
		waiting = 0.0;

	}

}

float physics::splits_exit ( const hull& around, stock::vector3 point, stock::vector3 way ) {

	float nearest = FRAMES_HUGE;

	for ( const hull_face& face : around.faces ) {

		float facing = stock::dot ( face.normal, way );

		if ( facing > SPLITS_FACING )
			nearest = stock::min ( nearest, ( face.offset - stock::dot ( face.normal, point ) ) / facing );

	}

	return stock::max ( nearest, 0.0f );

}

float physics::splits_depth ( const hull& around, stock::vector3 point, stock::vector3 normal ) {

	float deepest = splits_exit ( around, point, normal );

	for ( int32_t i = 0; i < SPLITS_WAYS && deepest > 0.0f; i++ ) {

		stock::vector3 way = { static_cast < float > ( i % 3 - 1 ), static_cast < float > ( i / 3 % 3 - 1 ), static_cast < float > ( i / 9 - 1 ) };

		if ( i == SPLITS_WAYS / 2 )
			continue;

		way = stock::normalize ( way );

		if ( stock::dot ( way, normal ) > SPLITS_NEAR )
			deepest = stock::max ( deepest, splits_exit ( around, point, way ) );

	}

	return deepest;

}

void physics::splits_side ( const stock::list < split_face >& from, int32_t axis, float place, bool above, float thin, stock::list < split_face >& out ) {

	float way = above ? 1.0f : -1.0f;

	out.clear ( );

	for ( const split_face& face : from ) {

		float heights [ 3 ];
		stock::vector3 kept [ 4 ];
		int32_t count = 0;
		bool flat = true;

		for ( int32_t c = 0; c < 3; c++ ) {

			heights [ c ] = ( ( &face.corners [ c ].x ) [ axis ] - place ) * way;
			flat = flat && stock::abs ( heights [ c ] ) <= thin;

		}

		if ( flat ) {

			if ( ( &face.normal.x ) [ axis ] * way < 0.0f )
				out.push ( face );

			continue;

		}

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t next = ( c + 1 ) % 3;

			if ( heights [ c ] >= -thin )
				kept [ count++ ] = face.corners [ c ];

			if ( stock::min ( heights [ c ], heights [ next ] ) < -thin && stock::max ( heights [ c ], heights [ next ] ) > thin ) {

				int32_t low = heights [ c ] < heights [ next ] ? c : next;
				int32_t high = low == c ? next : c;

				kept [ count ] = face.corners [ low ] + ( face.corners [ high ] - face.corners [ low ] ) * ( heights [ low ] / ( heights [ low ] - heights [ high ] ) );
				( &kept [ count++ ].x ) [ axis ] = place;

			}

		}

		if ( stock::max ( heights [ 0 ], stock::max ( heights [ 1 ], heights [ 2 ] ) ) <= thin )
			continue;

		for ( int32_t c = 1; c + 1 < count; c++ )
			out.push ( { { kept [ 0 ], kept [ c ], kept [ c + 1 ] }, face.normal, face.weight } );

	}

}

void physics::splits_places ( const split_part& of, int32_t axis, float slack, stock::list < float >& out ) {

	stock::list < float > found;
	float low = ( &of.solid.box.least.x ) [ axis ];
	float high = ( &of.solid.box.most.x ) [ axis ];
	float near = ( high - low ) * 0.001f;

	out.clear ( );

	for ( const split_face& face : of.faces ) {

		stock::vector3 middle = ( face.corners [ 0 ] + face.corners [ 1 ] + face.corners [ 2 ] ) * ( 1.0f / 3.0f );

		if ( splits_depth ( of.solid, middle, face.normal ) > slack )
			for ( const stock::vector3& corner : face.corners )
				found.push ( ( &corner.x ) [ axis ] );

	}

	for ( int32_t i = 1; i <= SPLITS_EVEN; i++ )
		found.push ( low + ( high - low ) * ( static_cast < float > ( i ) / static_cast < float > ( SPLITS_EVEN + 1 ) ) );

	stock::sort_stable ( found, [ ] ( float a, float b ) {

		return a < b;

	} );

	int32_t kept = 0;

	for ( int32_t i = 0; i < found.count ( ); i++ )
		if ( found [ i ] > low + near && found [ i ] < high - near && ( kept == 0 || found [ i ] - found [ kept - 1 ] > near ) )
			found [ kept++ ] = found [ i ];

	int32_t taken = stock::min ( kept, SPLITS_PLACES );

	for ( int32_t i = 0; i < taken; i++ )
		out.push ( found [ i * kept / taken ] );

}

physics::split_cut physics::splits_choose ( const split_part& whole, float slack, float thin ) {

	bool many = whole.faces.count ( ) > SPLITS_SAMPLES;
	split_part few;
	split_cut best;
	stock::list < float > places;
	stock::text why;

	if ( many )
		splits_sample ( whole, few );

	if ( many && !splits_measure ( few, why ) )
		return best;

	const split_part& of = many ? few : whole;

	best.empty = of.empty * SPLITS_GAIN;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		splits_places ( of, axis, slack, places );

		for ( float place : places ) {

			split_part sides [ 2 ];
			bool fine = true;

			for ( int32_t i = 0; i < 2 && fine; i++ ) {

				splits_side ( of.faces, axis, place, i == 1, thin, sides [ i ].faces );
				fine = splits_measure ( sides [ i ], why );

			}

			if ( fine && sides [ 0 ].empty + sides [ 1 ].empty < best.empty )
				best = { axis, place, sides [ 0 ].empty + sides [ 1 ].empty };

		}

	}

	return best;

}

void physics::splits_join ( stock::list < split_part >& parts, float slack ) {

	while ( parts.count ( ) > 1 ) {

		split_part best;
		int32_t first = -1;
		int32_t second = -1;

		for ( int32_t a = 0; a < parts.count ( ); a++ ) {

			for ( int32_t b = a + 1; b < parts.count ( ); b++ ) {

				split_part both;
				stock::text why;

				if ( !bounds_overlap ( bounds_grow ( parts [ a ].solid.box, slack ), parts [ b ].solid.box ) )
					continue;

				both.faces.add ( parts [ a ].faces.data ( ), parts [ a ].faces.count ( ) );
				both.faces.add ( parts [ b ].faces.data ( ), parts [ b ].faces.count ( ) );

				if ( !splits_measure ( both, why ) || both.deepest > slack || both.solid.volume > ( parts [ a ].solid.volume + parts [ b ].solid.volume ) * SPLITS_SWELL || ( first >= 0 && both.empty >= best.empty ) )
					continue;

				best = stock::move ( both );
				first = a;
				second = b;

			}

		}

		if ( first < 0 )
			return;

		parts [ first ] = stock::move ( best );
		parts.remove ( second );

	}

}