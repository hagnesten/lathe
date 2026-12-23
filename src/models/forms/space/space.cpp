#include "models/forms/space/space.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

models::form_point models::form_add ( const form_point& a, const form_point& b, double by ) {

	return { a.x + b.x * by, a.y + b.y * by, a.z + b.z * by };

}

models::form_point models::form_scaled ( const form_point& a, double by ) {

	return { a.x * by, a.y * by, a.z * by };

}

models::form_point models::form_cross ( const form_point& a, const form_point& b ) {

	return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };

}

double models::form_dot ( const form_point& a, const form_point& b ) {

	return a.x * b.x + a.y * b.y + a.z * b.z;

}

double models::form_length ( const form_point& a ) {

	return stock::sqrt ( form_dot ( a, a ) );

}

double models::form_apart ( const form_point& a, const form_point& b ) {

	return form_length ( form_add ( a, b, -1.0 ) );

}

bool models::form_finite ( const form_point& a ) {

	return stock::abs ( a.x ) < 1.0e30 && stock::abs ( a.y ) < 1.0e30 && stock::abs ( a.z ) < 1.0e30;

}

models::form_point models::form_unit ( const form_point& a ) {

	double length = form_length ( a );

	return length > 1.0e-150 ? form_scaled ( a, 1.0 / length ) : form_point ( );

}

models::form_point models::form_side_of ( const form_point& up ) {

	form_point least = stock::abs ( up.x ) < 0.9 ? form_point { 1.0, 0.0, 0.0 } : form_point { 0.0, 1.0, 0.0 };

	return form_unit ( form_add ( least, up, -form_dot ( least, up ) ) );

}

models::form_point models::form_turned ( const form_frame& frame, const form_point& way ) {

	return form_add ( form_add ( form_scaled ( frame.along, way.x ), frame.across, way.y ), frame.up, way.z );

}

models::form_point models::form_placed ( const form_frame& frame, const form_point& point ) {

	return form_add ( frame.origin, form_turned ( frame, point ) );

}

models::form_point models::form_local ( const form_frame& frame, const form_point& point ) {

	form_point from = form_add ( point, frame.origin, -1.0 );

	return { form_dot ( from, frame.along ), form_dot ( from, frame.across ), form_dot ( from, frame.up ) };

}

models::form_frame models::form_inside ( const form_frame& outer, const form_frame& inner ) {

	return { form_turned ( outer, inner.along ), form_turned ( outer, inner.across ), form_turned ( outer, inner.up ), form_placed ( outer, inner.origin ) };

}

models::form_frame models::form_undone ( const form_frame& frame ) {

	double whole = form_handed ( frame );
	double by = stock::abs ( whole ) > 1.0e-150 ? 1.0 / whole : 0.0;
	form_point rows [ 3 ] = { form_scaled ( form_cross ( frame.across, frame.up ), by ), form_scaled ( form_cross ( frame.up, frame.along ), by ), form_scaled ( form_cross ( frame.along, frame.across ), by ) };
	form_frame made;

	made.along = { rows [ 0 ].x, rows [ 1 ].x, rows [ 2 ].x };
	made.across = { rows [ 0 ].y, rows [ 1 ].y, rows [ 2 ].y };
	made.up = { rows [ 0 ].z, rows [ 1 ].z, rows [ 2 ].z };
	made.origin = form_scaled ( form_turned ( made, frame.origin ), -1.0 );

	return made;

}

models::form_frame models::form_axes ( const form_point& origin, const form_point& up, const form_point& ahead ) {

	form_frame made;

	made.origin = origin;
	made.up = form_unit ( up );

	if ( form_length ( made.up ) == 0.0 )
		made.up = { 0.0, 0.0, 1.0 };

	made.along = form_unit ( form_add ( ahead, made.up, -form_dot ( ahead, made.up ) ) );

	if ( form_length ( made.along ) == 0.0 )
		made.along = form_side_of ( made.up );

	made.across = form_cross ( made.up, made.along );

	return made;

}

double models::form_handed ( const form_frame& frame ) {

	return form_dot ( form_cross ( frame.along, frame.across ), frame.up );

}

models::form_point models::form_spun ( const form_point& point, const form_point& origin, const form_point& axis, double angle ) {

	form_point from = form_add ( point, origin, -1.0 );
	double turned = stock::cos ( angle );
	form_point made = form_add ( form_scaled ( from, turned ), form_cross ( axis, from ), stock::sin ( angle ) );

	return form_add ( origin, form_add ( made, axis, form_dot ( axis, from ) * ( 1.0 - turned ) ) );

}