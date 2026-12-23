#include "ink/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

fonts::placement ink::placement_joined ( const fonts::placement& outer, const fonts::placement& inner ) {

	fonts::placement made;

	made.xx = outer.xx * inner.xx + outer.xy * inner.yx;
	made.xy = outer.xx * inner.xy + outer.xy * inner.yy;
	made.yx = outer.yx * inner.xx + outer.yy * inner.yx;
	made.yy = outer.yx * inner.xy + outer.yy * inner.yy;
	made.dx = outer.xx * inner.dx + outer.xy * inner.dy + outer.dx;
	made.dy = outer.yx * inner.dx + outer.yy * inner.dy + outer.dy;

	return made;

}

bool ink::placement_back ( const fonts::placement& of, fonts::placement& out ) {

	double across = static_cast < double > ( of.xx ) * of.yy - static_cast < double > ( of.xy ) * of.yx;

	if ( !( stock::abs ( across ) > 1.0e-20 ) )
		return false;

	out.xx = static_cast < float > ( of.yy / across );
	out.xy = static_cast < float > ( -of.xy / across );
	out.yx = static_cast < float > ( -of.yx / across );
	out.yy = static_cast < float > ( of.xx / across );
	out.dx = -( out.xx * of.dx + out.xy * of.dy );
	out.dy = -( out.yx * of.dx + out.yy * of.dy );

	return true;

}

float ink::placement_scale ( const fonts::placement& of ) {

	return stock::sqrt ( stock::max ( of.xx * of.xx + of.yx * of.yx, of.xy * of.xy + of.yy * of.yy ) );

}

void ink::path_move ( path& to, float x, float y ) {

	to.shape.move ( x, y );
	to.closed.push ( 0 );

}

void ink::path_close ( path& to ) {

	if ( !to.closed.empty ( ) )
		to.closed.back ( ) = 1;

}

void ink::path_box ( path& to, float x, float y, float width, float height, float round_x, float round_y ) {

	float rx = stock::min ( round_x, width * 0.5f );
	float ry = stock::min ( round_y, height * 0.5f );

	if ( rx <= 0.0f || ry <= 0.0f ) {

		path_move ( to, x, y );
		to.shape.line ( x + width, y );
		to.shape.line ( x + width, y + height );
		to.shape.line ( x, y + height );
		path_close ( to );

		return;

	}

	path_move ( to, x + rx, y );
	to.shape.line ( x + width - rx, y );
	path_arc ( to, { x + width - rx, y }, rx, ry, 0.0f, false, true, { x + width, y + ry } );
	to.shape.line ( x + width, y + height - ry );
	path_arc ( to, { x + width, y + height - ry }, rx, ry, 0.0f, false, true, { x + width - rx, y + height } );
	to.shape.line ( x + rx, y + height );
	path_arc ( to, { x + rx, y + height }, rx, ry, 0.0f, false, true, { x, y + height - ry } );
	to.shape.line ( x, y + ry );
	path_arc ( to, { x, y + ry }, rx, ry, 0.0f, false, true, { x + rx, y } );
	path_close ( to );

}

void ink::path_round ( path& to, float x, float y, float radius_x, float radius_y ) {

	path_move ( to, x + radius_x, y );
	path_arc ( to, { x + radius_x, y }, radius_x, radius_y, 0.0f, false, true, { x - radius_x, y } );
	path_arc ( to, { x - radius_x, y }, radius_x, radius_y, 0.0f, false, true, { x + radius_x, y } );
	path_close ( to );

}

void ink::path_arc ( path& to, fonts::point from, float radius_x, float radius_y, float turn, bool large, bool sweep, fonts::point until ) {

	double rx = stock::abs ( static_cast < double > ( radius_x ) );
	double ry = stock::abs ( static_cast < double > ( radius_y ) );

	if ( from.x == until.x && from.y == until.y )
		return;

	if ( !( rx > 0.0 ) || !( ry > 0.0 ) ) {

		to.shape.line ( until.x, until.y );

		return;

	}

	double sine = 0.0;
	double cosine = 1.0;

	stock::sin_cos ( static_cast < double > ( turn ) * stock::pi / 180.0, sine, cosine );

	double half_x = ( static_cast < double > ( from.x ) - until.x ) * 0.5;
	double half_y = ( static_cast < double > ( from.y ) - until.y ) * 0.5;
	double px = cosine * half_x + sine * half_y;
	double py = cosine * half_y - sine * half_x;
	double reach = px * px / ( rx * rx ) + py * py / ( ry * ry );

	if ( reach > 1.0 ) {

		rx *= stock::sqrt ( reach );
		ry *= stock::sqrt ( reach );

	}

	double under = rx * rx * py * py + ry * ry * px * px;
	double off = under > 0.0 ? stock::sqrt ( stock::max ( ( rx * rx * ry * ry - under ) / under, 0.0 ) ) : 0.0;

	if ( large == sweep )
		off = -off;

	double cx = off * rx * py / ry;
	double cy = -off * ry * px / rx;
	double middle_x = cosine * cx - sine * cy + ( static_cast < double > ( from.x ) + until.x ) * 0.5;
	double middle_y = sine * cx + cosine * cy + ( static_cast < double > ( from.y ) + until.y ) * 0.5;
	double first = stock::atan2 ( ( py - cy ) / ry, ( px - cx ) / rx );
	double spread = stock::atan2 ( ( -py - cy ) / ry, ( -px - cx ) / rx ) - first;

	if ( sweep && spread < 0.0 )
		spread += stock::pi * 2.0;
	else if ( !sweep && spread > 0.0 )
		spread -= stock::pi * 2.0;

	int32_t pieces = stock::max ( static_cast < int32_t > ( stock::ceil ( stock::abs ( spread ) / ( stock::pi * 0.5 ) - 1.0e-6 ) ), 1 );
	double step = spread / static_cast < double > ( pieces );
	double pull = 4.0 / 3.0 * stock::tan ( step * 0.25 );

	for ( int32_t i = 0; i < pieces; i++ ) {

		double s0 = 0.0;
		double c0 = 1.0;
		double s1 = 0.0;
		double c1 = 1.0;

		stock::sin_cos ( first + step * static_cast < double > ( i ), s0, c0 );
		stock::sin_cos ( first + step * static_cast < double > ( i + 1 ), s1, c1 );

		double ax = rx * ( c0 - pull * s0 );
		double ay = ry * ( s0 + pull * c0 );
		double bx = rx * ( c1 + pull * s1 );
		double by = ry * ( s1 - pull * c1 );
		double ex = rx * c1;
		double ey = ry * s1;
		fonts::point end = { static_cast < float > ( middle_x + cosine * ex - sine * ey ), static_cast < float > ( middle_y + sine * ex + cosine * ey ) };

		if ( i + 1 == pieces )
			end = until;

		to.shape.cubic ( static_cast < float > ( middle_x + cosine * ax - sine * ay ), static_cast < float > ( middle_y + sine * ax + cosine * ay ), static_cast < float > ( middle_x + cosine * bx - sine * by ), static_cast < float > ( middle_y + sine * bx + cosine * by ), end.x, end.y );

	}

}