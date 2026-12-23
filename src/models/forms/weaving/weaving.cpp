#include "models/forms/weaving/weaving.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/strings/writer/writer.h"

int32_t models::form_look ( form_weave& in, const stock::text& name, const float* color ) {

	for ( int32_t i = 0; i < in.looks.count ( ); i++ ) {

		const gathered_look& one = in.looks [ i ];
		bool same = name.empty ( ) || one.name == name;

		for ( int32_t k = 0; k < 4; k++ )
			same = same && one.color [ k ] == color [ k ];

		if ( same )
			return i;

	}

	if ( in.looks.count ( ) >= GATHER_LOOKS_MOST )
		return 0;

	gathered_look made;

	for ( int32_t k = 0; k < 4; k++ )
		made.color [ k ] = color [ k ];

	made.name = name.empty ( ) ? stock::writer ( ).add ( "Color " ).number ( in.looks.count ( ) + 1 ).take ( ) : name;
	in.looks.push ( made );

	return in.looks.count ( ) - 1;

}

bool models::form_shape_add ( form_weave& in, form_shape& shape, const form_mesh& mesh, int32_t look ) {

	int32_t base = shape.points.count ( );
	form_patch patch;

	if ( in.corners + mesh.corners.count ( ) > FORM_CORNERS_MOST )
		return false;

	in.corners += mesh.corners.count ( );
	patch.look = look;
	patch.first = shape.triangles.count ( );
	patch.count = mesh.triangles.count ( );

	for ( const form_corner& one : mesh.corners ) {

		shape.points.push ( one.point );
		shape.normals.push ( one.normal );

	}

	for ( int32_t one : mesh.triangles )
		shape.triangles.push ( base + one );

	if ( !shape.patches.empty ( ) && shape.patches [ shape.patches.count ( ) - 1 ].look == look )
		shape.patches [ shape.patches.count ( ) - 1 ].count += patch.count;
	else
		shape.patches.push ( patch );

	return true;

}

models::form_point models::form_risen ( const form_point& from ) {

	return { from.x, from.z, -from.y };

}

stock::matrix4 models::form_matrix ( const form_frame& frame, double unit ) {

	form_point ways [ 4 ] = { form_risen ( frame.along ), form_risen ( frame.up ), form_risen ( form_scaled ( frame.across, -1.0 ) ), form_scaled ( form_risen ( frame.origin ), unit ) };
	stock::matrix4 made;

	for ( int32_t i = 0; i < 4; i++ )
		made.columns [ i ] = { static_cast < float > ( ways [ i ].x ), static_cast < float > ( ways [ i ].y ), static_cast < float > ( ways [ i ].z ), i == 3 ? 1.0f : 0.0f };

	return made;

}

void models::form_shape_reach ( const form_shape& shape, const form_frame& frame, form_point& low, form_point& high ) {

	for ( const form_point& one : shape.points ) {

		form_point at = form_placed ( frame, one );

		low = { stock::min ( low.x, at.x ), stock::min ( low.y, at.y ), stock::min ( low.z, at.z ) };
		high = { stock::max ( high.x, at.x ), stock::max ( high.y, at.y ), stock::max ( high.z, at.z ) };

	}

}

bool models::form_build ( const form_weave& in, model& out, stock::text& why ) {

	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };
	form_point middle;

	for ( const form_piece& one : in.pieces )
		if ( one.shape >= 0 )
			form_shape_reach ( in.shapes [ one.shape ], one.frame, low, high );

	if ( low.x > high.x ) {

		why = stock::text ( "the file has no faces" );

		return false;

	}

	if ( !form_finite ( low ) || !form_finite ( high ) ) {

		why = stock::text ( "the file has points too far away to be real" );

		return false;

	}

	if ( stock::max ( stock::abs ( low.x + high.x ), stock::abs ( low.y + high.y ) ) * 0.5 * in.unit > FORM_FAR_AWAY )
		middle = { stock::floor ( ( low.x + high.x ) * 0.5 ), stock::floor ( ( low.y + high.y ) * 0.5 ), 0.0 };

	for ( int32_t i = 0; i < in.pieces.count ( ); i++ ) {

		const form_piece& one = in.pieces [ i ];
		form_frame frame = one.frame;
		model_node made;

		frame.origin = form_add ( frame.origin, middle, -1.0 );
		made.name = one.name;
		made.parent = one.parent;
		made.matrix = form_matrix ( frame, in.unit );

		if ( one.parent >= 0 )
			made.matrix = out.nodes [ one.parent ].rest_inverse * made.matrix;

		made.rest = model_split ( made.matrix );
		made.rest_world = one.parent >= 0 ? out.nodes [ one.parent ].rest_world * stock::transform_matrix ( made.rest ) : stock::transform_matrix ( made.rest );

		if ( !stock::invert ( made.rest_world, made.rest_inverse ) )
			made.rest_inverse = stock::matrix4 ( );

		out.nodes.push ( stock::move ( made ) );

		if ( one.shape >= 0 && !form_piece_build ( in, i, middle, out, why ) )
			return false;

	}

	return true;

}

bool models::form_piece_build ( const form_weave& in, int32_t piece, const form_point& middle, model& out, stock::text& why ) {

	const form_piece& one = in.pieces [ piece ];
	const form_shape& shape = in.shapes [ one.shape ];
	gathering made;
	form_frame normal = one.frame;
	bool over = form_handed ( one.frame ) < 0.0;
	int32_t first = out.indices.count ( );

	normal.along = form_cross ( one.frame.across, one.frame.up );
	normal.across = form_cross ( one.frame.up, one.frame.along );
	normal.up = form_cross ( one.frame.along, one.frame.across );
	made.looks = in.looks;
	made.groups.resize ( in.looks.count ( ) );

	for ( int32_t i = 0; i < shape.points.count ( ); i++ ) {

		form_point at = form_scaled ( form_risen ( form_add ( form_placed ( one.frame, shape.points [ i ] ), middle, -1.0 ) ), in.unit );
		form_point facing = form_risen ( form_unit ( form_scaled ( form_turned ( normal, shape.normals [ i ] ), over ? -1.0 : 1.0 ) ) );

		if ( form_length ( facing ) == 0.0 )
			facing = { 0.0, 1.0, 0.0 };

		made.positions.push ( static_cast < float > ( at.x ) );
		made.positions.push ( static_cast < float > ( at.y ) );
		made.positions.push ( static_cast < float > ( at.z ) );
		made.normals.push ( static_cast < float > ( facing.x ) );
		made.normals.push ( static_cast < float > ( facing.y ) );
		made.normals.push ( static_cast < float > ( facing.z ) );

	}

	for ( const form_patch& patch : shape.patches ) {

		int32_t look = patch.look != FORM_NO_LOOK ? patch.look : one.look != FORM_NO_LOOK ? one.look : 0;

		for ( int32_t i = patch.first; i < patch.first + patch.count; i++ ) {

			gathered_corner corner;

			corner.position = shape.triangles [ i ];
			corner.normal = shape.triangles [ i ];
			made.groups [ look ].push ( corner );

		}

	}

	if ( !gather_build ( made, stock::text ( ), piece, -1, out, why ) )
		return false;

	if ( over )
		gather_turn_over ( out, first );

	return true;

}