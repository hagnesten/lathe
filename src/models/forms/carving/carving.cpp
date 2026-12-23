#include "models/forms/carving/carving.h"
#include "models/forms/sewing/sewing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool models::carve ( const form_mesh& from, const form_mesh& with, bool keep_shared, form_mesh& out ) {

	stock::list < carve_side > sides [ 2 ];
	carve_tree trees [ 2 ];
	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	for ( const form_corner& one : from.corners ) {

		low = { stock::min ( low.x, one.point.x ), stock::min ( low.y, one.point.y ), stock::min ( low.z, one.point.z ) };
		high = { stock::max ( high.x, one.point.x ), stock::max ( high.y, one.point.y ), stock::max ( high.z, one.point.z ) };

	}

	carve_sides ( from, sides [ 0 ] );
	carve_sides ( with, sides [ 1 ] );

	if ( sides [ 0 ].empty ( ) || sides [ 1 ].empty ( ) )
		return false;

	for ( int32_t i = 0; i < 2; i++ ) {

		trees [ i ].close = form_apart ( low, high ) * 1.0e-7;
		trees [ i ].nodes.push ( carve_node ( ) );

		if ( !carve_add ( trees [ i ], 0, sides [ i ], 0 ) )
			return false;

	}

	stock::list < carve_side > others;

	carve_turn ( trees [ 0 ] );

	if ( keep_shared ) {

		carve_clip_all ( trees [ 1 ], trees [ 0 ] );
		carve_turn ( trees [ 1 ] );
		carve_clip_all ( trees [ 0 ], trees [ 1 ] );
		carve_clip_all ( trees [ 1 ], trees [ 0 ] );

	} else {

		carve_clip_all ( trees [ 0 ], trees [ 1 ] );
		carve_clip_all ( trees [ 1 ], trees [ 0 ] );
		carve_turn ( trees [ 1 ] );
		carve_clip_all ( trees [ 1 ], trees [ 0 ] );
		carve_turn ( trees [ 1 ] );

	}

	carve_all ( trees [ 1 ], others );

	if ( !carve_add ( trees [ 0 ], 0, others, 0 ) )
		return false;

	carve_turn ( trees [ 0 ] );
	sides [ 0 ].clear ( );
	carve_all ( trees [ 0 ], sides [ 0 ] );
	carve_mesh ( sides [ 0 ], out );
	form_sew ( out );

	return true;

}

bool models::carve_flat ( const form_mesh& from, const carve_plane& plane, form_mesh& out ) {

	form_mesh block;
	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	for ( const form_corner& one : from.corners ) {

		low = { stock::min ( low.x, one.point.x ), stock::min ( low.y, one.point.y ), stock::min ( low.z, one.point.z ) };
		high = { stock::max ( high.x, one.point.x ), stock::max ( high.y, one.point.y ), stock::max ( high.z, one.point.z ) };

	}

	if ( from.corners.empty ( ) )
		return false;

	double wide = form_apart ( low, high ) * 2.0 + 1.0e-6;
	form_point middle = form_scaled ( form_add ( low, high ), 0.5 );
	form_frame frame = form_axes ( form_add ( middle, plane.facing, plane.away - form_dot ( middle, plane.facing ) ), plane.facing, form_side_of ( plane.facing ) );
	const int32_t faces [ 6 ] [ 4 ] = { { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 } };

	for ( const int32_t ( &face ) [ 4 ] : faces ) {

		int32_t base = block.corners.count ( );
		int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( int32_t one : face ) {

			form_corner corner;

			corner.point = form_placed ( frame, { one & 1 ? wide : -wide, one & 2 ? wide : -wide, one & 4 ? wide * 2.0 : 0.0 } );
			block.corners.push ( corner );

		}

		form_point facing = form_unit ( form_cross ( form_add ( block.corners [ base + 1 ].point, block.corners [ base ].point, -1.0 ), form_add ( block.corners [ base + 2 ].point, block.corners [ base ].point, -1.0 ) ) );

		for ( int32_t i = 0; i < 4; i++ )
			block.corners [ base + i ].normal = facing;

		for ( int32_t one : order )
			block.triangles.push ( base + one );

	}

	return carve ( from, block, false, out );

}

void models::carve_sides ( const form_mesh& from, stock::list < carve_side >& out ) {

	for ( int32_t i = 0; i + 2 < from.triangles.count ( ); i += 3 ) {

		carve_side made;

		for ( int32_t k = 0; k < 3; k++ )
			made.corners.push ( from.corners [ from.triangles [ i + k ] ] );

		form_point facing = form_cross ( form_add ( made.corners [ 1 ].point, made.corners [ 0 ].point, -1.0 ), form_add ( made.corners [ 2 ].point, made.corners [ 0 ].point, -1.0 ) );

		made.plane.facing = form_unit ( facing );
		made.plane.away = form_dot ( made.plane.facing, made.corners [ 0 ].point );

		if ( form_length ( made.plane.facing ) > 0.0 )
			out.push ( stock::move ( made ) );

	}

}

void models::carve_mesh ( const stock::list < carve_side >& from, form_mesh& out ) {

	form_mesh made;

	for ( const carve_side& side : from ) {

		int32_t base = made.corners.count ( );

		for ( const form_corner& one : side.corners )
			made.corners.push ( one );

		for ( int32_t i = 1; i + 1 < side.corners.count ( ); i++ ) {

			made.triangles.push ( base );
			made.triangles.push ( base + i );
			made.triangles.push ( base + i + 1 );

		}

	}

	out = stock::move ( made );

}

void models::carve_turn_side ( carve_side& side ) {

	for ( int32_t i = 0, j = side.corners.count ( ) - 1; i < j; i++, j-- )
		stock::swap ( side.corners [ i ], side.corners [ j ] );

	for ( form_corner& one : side.corners )
		one.normal = form_scaled ( one.normal, -1.0 );

	side.plane.facing = form_scaled ( side.plane.facing, -1.0 );
	side.plane.away = -side.plane.away;

}

void models::carve_cut ( const carve_plane& plane, const carve_side& side, double close, carve_split& out ) {

	int32_t count = side.corners.count ( );
	int32_t ahead = 0;
	int32_t behind = 0;

	for ( const form_corner& one : side.corners ) {

		double off = form_dot ( plane.facing, one.point ) - plane.away;

		ahead += off > close ? 1 : 0;
		behind += off < -close ? 1 : 0;

	}

	if ( ahead == 0 && behind == 0 ) {

		( form_dot ( plane.facing, side.plane.facing ) > 0.0 ? out.level : out.level_back ).push ( side );

		return;

	}

	if ( behind == 0 || ahead == 0 ) {

		( behind == 0 ? out.ahead : out.behind ).push ( side );

		return;

	}

	carve_side parts [ 2 ];

	parts [ 0 ].plane = side.plane;
	parts [ 1 ].plane = side.plane;

	for ( int32_t i = 0; i < count; i++ ) {

		const form_corner& a = side.corners [ i ];
		const form_corner& b = side.corners [ ( i + 1 ) % count ];
		double from = form_dot ( plane.facing, a.point ) - plane.away;
		double to = form_dot ( plane.facing, b.point ) - plane.away;

		if ( from >= -close )
			parts [ 0 ].corners.push ( a );

		if ( from <= close )
			parts [ 1 ].corners.push ( a );

		if ( ( from > close && to < -close ) || ( from < -close && to > close ) ) {

			double share = from / ( from - to );
			form_corner middle;

			middle.point = form_add ( form_scaled ( a.point, 1.0 - share ), b.point, share );
			middle.normal = form_unit ( form_add ( form_scaled ( a.normal, 1.0 - share ), b.normal, share ) );
			parts [ 0 ].corners.push ( middle );
			parts [ 1 ].corners.push ( middle );

		}

	}

	if ( parts [ 0 ].corners.count ( ) >= 3 )
		out.ahead.push ( stock::move ( parts [ 0 ] ) );

	if ( parts [ 1 ].corners.count ( ) >= 3 )
		out.behind.push ( stock::move ( parts [ 1 ] ) );

}

bool models::carve_add ( carve_tree& tree, int32_t node, const stock::list < carve_side >& sides, int32_t depth ) {

	carve_split parts;

	if ( sides.empty ( ) )
		return true;

	if ( depth >= CARVE_DEPTH_MOST || tree.held > CARVE_SIDES_MOST )
		return false;

	if ( tree.nodes [ node ].sides.empty ( ) && tree.nodes [ node ].ahead == CARVE_NONE && tree.nodes [ node ].behind == CARVE_NONE && form_length ( tree.nodes [ node ].plane.facing ) == 0.0 )
		tree.nodes [ node ].plane = sides [ sides.count ( ) / 2 ].plane;

	carve_plane plane = tree.nodes [ node ].plane;

	for ( const carve_side& one : sides )
		carve_cut ( plane, one, tree.close, parts );

	for ( const carve_side& one : parts.level )
		tree.nodes [ node ].sides.push ( one );

	for ( const carve_side& one : parts.level_back )
		tree.nodes [ node ].sides.push ( one );

	tree.held += parts.level.count ( ) + parts.level_back.count ( );

	if ( !parts.ahead.empty ( ) && tree.nodes [ node ].ahead == CARVE_NONE ) {

		int32_t made = tree.nodes.count ( );

		tree.nodes.push ( carve_node ( ) );
		tree.nodes [ node ].ahead = made;

	}

	if ( !parts.behind.empty ( ) && tree.nodes [ node ].behind == CARVE_NONE ) {

		int32_t made = tree.nodes.count ( );

		tree.nodes.push ( carve_node ( ) );
		tree.nodes [ node ].behind = made;

	}

	return carve_add ( tree, tree.nodes [ node ].ahead, parts.ahead, depth + 1 ) && carve_add ( tree, tree.nodes [ node ].behind, parts.behind, depth + 1 );

}

void models::carve_turn ( carve_tree& tree ) {

	for ( carve_node& node : tree.nodes ) {

		for ( carve_side& side : node.sides )
			carve_turn_side ( side );

		node.plane.facing = form_scaled ( node.plane.facing, -1.0 );
		node.plane.away = -node.plane.away;
		stock::swap ( node.ahead, node.behind );

	}

}

void models::carve_clip ( const carve_tree& tree, int32_t node, const stock::list < carve_side >& sides, stock::list < carve_side >& out ) {

	carve_split parts;

	if ( sides.empty ( ) )
		return;

	for ( const carve_side& one : sides )
		carve_cut ( tree.nodes [ node ].plane, one, tree.close, parts );

	for ( const carve_side& one : parts.level )
		parts.ahead.push ( one );

	for ( const carve_side& one : parts.level_back )
		parts.behind.push ( one );

	if ( tree.nodes [ node ].ahead != CARVE_NONE )
		carve_clip ( tree, tree.nodes [ node ].ahead, parts.ahead, out );
	else
		for ( const carve_side& one : parts.ahead )
			out.push ( one );

	if ( tree.nodes [ node ].behind != CARVE_NONE )
		carve_clip ( tree, tree.nodes [ node ].behind, parts.behind, out );

}

void models::carve_clip_all ( carve_tree& tree, const carve_tree& with ) {

	for ( carve_node& node : tree.nodes ) {

		stock::list < carve_side > kept;

		carve_clip ( with, 0, node.sides, kept );
		node.sides = stock::move ( kept );

	}

}

void models::carve_all ( const carve_tree& tree, stock::list < carve_side >& out ) {

	for ( const carve_node& node : tree.nodes )
		for ( const carve_side& side : node.sides )
			out.push ( side );

}