#include "physics/soft/growing/growing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::growing_hair ( const fill_surface& scalp, const hair_rule& how, soft_form& out, stock::text& why ) {

	hair_ground ground;
	stock::list < hair_root > roots;
	stock::list < soft_fold > folds;
	stock::random_state from = stock::random_seeded ( static_cast < uint64_t > ( how.seed ) );

	out = soft_form ( );
	growing_ground ( scalp, how.cover, ground );

	if ( ground.faces.empty ( ) ) {

		why = stock::text ( "there is no surface for hair to grow on" );

		return false;

	}

	out.hair.points = how.points;
	out.hair.width = how.width;

	for ( int32_t i = 0; i < how.strands; i++ ) {

		roots.push ( growing_apart ( scalp, ground, roots, from ) );
		growing_strand ( roots.back ( ), how, stock::max ( how.length * stock::random_between ( from, 1.0f - how.uneven, 1.0f ), GROWING_SHORTEST ), out, folds );

	}

	for ( int32_t i = 0; i < how.locks; i++ )
		out.hair.locks.push ( growing_lock ( roots, growing_root ( scalp, ground, from ).at ) );

	forms_pack_links ( out );
	growing_bends ( folds, out );

	return true;

}

void physics::growing_ground ( const fill_surface& scalp, float cover, hair_ground& out ) {

	bounds box;
	float sum = 0.0f;

	for ( int32_t corner : scalp.corners )
		box = bounds_add ( box, scalp.points [ corner ] );

	float lowest = stock::lerp ( box.most.y, box.least.y, cover );

	for ( int32_t i = 0; i + 2 < scalp.corners.count ( ); i += 3 ) {

		stock::vector3 a = scalp.points [ scalp.corners [ i ] ];
		stock::vector3 b = scalp.points [ scalp.corners [ i + 1 ] ];
		stock::vector3 c = scalp.points [ scalp.corners [ i + 2 ] ];
		float area = stock::length ( stock::cross ( b - a, c - a ) ) * 0.5f;

		if ( ( a.y + b.y + c.y ) / 3.0f < lowest || !( area > 0.0f ) )
			continue;

		sum += area;
		out.faces.push ( i );
		out.sums.push ( sum );

	}

}

physics::hair_root physics::growing_root ( const fill_surface& scalp, const hair_ground& ground, stock::random_state& from ) {

	float at = stock::random_unit ( from ) * ground.sums.back ( );
	int32_t which = stock::count_below ( ground.sums, [ & ] ( float sum ) {

		return sum <= at;

	} );
	const int32_t* corners = &scalp.corners [ ground.faces [ stock::min ( which, ground.faces.count ( ) - 1 ) ] ];
	stock::vector3 a = scalp.points [ corners [ 0 ] ];
	stock::vector3 b = scalp.points [ corners [ 1 ] ] - a;
	stock::vector3 c = scalp.points [ corners [ 2 ] ] - a;
	float u = stock::random_unit ( from );
	float v = stock::random_unit ( from );

	if ( u + v > 1.0f ) {

		u = 1.0f - u;
		v = 1.0f - v;

	}

	return { a + b * u + c * v, stock::normalize ( stock::cross ( b, c ) ) };

}

physics::hair_root physics::growing_apart ( const fill_surface& scalp, const hair_ground& ground, const stock::list < hair_root >& roots, stock::random_state& from ) {

	hair_root best;
	float farthest = -1.0f;

	for ( int32_t i = 0; i < GROWING_TRIES; i++ ) {

		hair_root tried = growing_root ( scalp, ground, from );
		float nearest = 1.0e9f;

		for ( const hair_root& other : roots )
			nearest = stock::min ( nearest, stock::length_squared ( other.at - tried.at ) );

		if ( nearest > farthest ) {

			farthest = nearest;
			best = tried;

		}

	}

	return best;

}

void physics::growing_strand ( const hair_root& root, const hair_rule& how, float length, soft_form& out, stock::list < soft_fold >& folds ) {

	int32_t first = out.rest.count ( );
	float part = length / static_cast < float > ( how.points - 1 );
	stock::vector3 along = how.comb - root.out * stock::min ( stock::dot ( how.comb, root.out ), 0.0f );
	stock::vector3 at = root.at;

	along = stock::length ( along ) > GROWING_SHORTEST ? stock::normalize ( along ) : root.out;

	for ( int32_t k = 0; k < how.points; k++ ) {

		float down = static_cast < float > ( k ) / static_cast < float > ( how.points - 1 );

		out.rest.push ( at );
		out.light.push ( 1.0f / ( how.weight * part * ( k + 1 < how.points ? 1.0f : 0.5f ) ) );
		out.hair.holds.push ( how.hold * ( 1.0f - down ) * ( 1.0f - down ) );
		at = at + stock::normalize ( stock::lerp ( root.out, along, how.lie * stock::min ( down * 2.0f, 1.0f ) ) ) * part;

		if ( k == 0 )
			continue;

		soft_link& link = out.links.emplace ( );

		link.points [ 0 ] = first + k - 1;
		link.points [ 1 ] = first + k;
		link.rest = part;

	}

	for ( int32_t k = 1; k + 1 < how.points && how.bend > 0.0f; k++ ) {

		soft_fold& fold = folds.emplace ( );
		stock::vector3 bent = ( out.rest [ first + k - 1 ] - out.rest [ first + k ] * 2.0f + out.rest [ first + k + 1 ] ) / part;

		fold.points [ 0 ] = first + k - 1;
		fold.points [ 1 ] = first + k;
		fold.points [ 2 ] = first + k + 1;
		fold.shares [ 0 ] = 1.0f / part;
		fold.shares [ 1 ] = -2.0f / part;
		fold.shares [ 2 ] = 1.0f / part;
		fold.rest = stock::length ( bent );
		fold.give = part / stock::max ( how.bend, GROWING_STIFF_LEAST );

	}

}

void physics::growing_bends ( const stock::list < soft_fold >& folds, soft_form& out ) {

	int32_t rows = out.hair.points - 2;
	int32_t strands = folds.count ( ) / rows;

	for ( int32_t i = 0; i < strands; i += WIDE_LANES ) {

		for ( int32_t k = 0; k < rows; k++ ) {

			fold_lanes& made = out.hair.bends.emplace ( );

			for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

				bool grown = i + lane < strands;
				const soft_fold fold = grown ? folds [ ( i + lane ) * rows + k ] : soft_fold ( );

				for ( int32_t c = 0; c < 3; c++ ) {

					made.points [ c ] [ lane ] = grown ? fold.points [ c ] : out.rest.count ( );
					made.shares [ c ] [ lane ] = fold.shares [ c ];

				}

				made.rest [ lane ] = fold.rest;
				made.give [ lane ] = fold.give;

			}

		}

	}

}

physics::soft_lock physics::growing_lock ( const stock::list < hair_root >& roots, stock::vector3 at ) {

	soft_lock made;
	float nearest [ 3 ] = { 1.0e9f, 1.0e9f, 1.0e9f };
	float sum = 0.0f;

	for ( int32_t i = 0; i < roots.count ( ); i++ ) {

		float apart = stock::length ( roots [ i ].at - at );
		int32_t place = 3;

		while ( place > 0 && apart < nearest [ place - 1 ] )
			place--;

		for ( int32_t k = 2; k > place; k-- ) {

			nearest [ k ] = nearest [ k - 1 ];
			made.strands [ k ] = made.strands [ k - 1 ];

		}

		if ( place == 3 )
			continue;

		nearest [ place ] = apart;
		made.strands [ place ] = i;

	}

	for ( int32_t k = 0; k < 3; k++ ) {

		made.shares [ k ] = 1.0f / ( nearest [ k ] + GROWING_SHORTEST );
		sum += made.shares [ k ];

	}

	made.aside = at;

	for ( int32_t k = 0; k < 3; k++ ) {

		made.shares [ k ] /= sum;
		made.aside = made.aside - roots [ made.strands [ k ] ].at * made.shares [ k ];

	}

	return made;

}