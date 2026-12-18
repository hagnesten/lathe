#include "fonts/outline/path/path.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/basics/basics.h"

void fonts::outline::clear ( ) {

	steps.clear ( );
	points.clear ( );

}

bool fonts::outline::empty ( ) const {

	return steps.empty ( );

}

void fonts::outline::move ( float x, float y ) {

	steps.push ( outline_step::MOVE );
	points.push ( point { x, y } );

}

void fonts::outline::line ( float x, float y ) {

	if ( steps.empty ( ) )
		move ( 0.0f, 0.0f );

	steps.push ( outline_step::LINE );
	points.push ( point { x, y } );

}

void fonts::outline::quad ( float bend_x, float bend_y, float x, float y ) {

	if ( steps.empty ( ) )
		move ( 0.0f, 0.0f );

	steps.push ( outline_step::QUAD );
	points.push ( point { bend_x, bend_y } );
	points.push ( point { x, y } );

}

void fonts::outline::cubic ( float first_x, float first_y, float second_x, float second_y, float x, float y ) {

	if ( steps.empty ( ) )
		move ( 0.0f, 0.0f );

	steps.push ( outline_step::CUBIC );
	points.push ( point { first_x, first_y } );
	points.push ( point { second_x, second_y } );
	points.push ( point { x, y } );

}

void fonts::flat::clear ( ) {

	points.clear ( );
	joints.clear ( );
	ends.clear ( );

}

fonts::placement fonts::placement_glyph ( float scale, float shift_x, float shift_y ) {

	placement made;

	made.xx = scale;
	made.yy = -scale;
	made.dx = shift_x;
	made.dy = shift_y;

	return made;

}

fonts::point fonts::placement_apply ( const placement& where, float x, float y ) {

	point made;

	made.x = where.xx * x + where.xy * y + where.dx;
	made.y = where.yx * x + where.yy * y + where.dy;

	return made;

}

int32_t fonts::outline_step_points ( outline_step step ) {

	if ( step == outline_step::QUAD )
		return 2;

	if ( step == outline_step::CUBIC )
		return 3;

	return 1;

}

fonts::point fonts::outline_curve_at ( const point* ends, int32_t count, float along ) {

	float back = 1.0f - along;
	point made;

	if ( count == 3 ) {

		float a = back * back;
		float b = 2.0f * along * back;
		float c = along * along;

		made.x = a * ends [ 0 ].x + b * ends [ 1 ].x + c * ends [ 2 ].x;
		made.y = a * ends [ 0 ].y + b * ends [ 1 ].y + c * ends [ 2 ].y;

		return made;

	}

	float a = back * back * back;
	float b = 3.0f * along * back * back;
	float c = 3.0f * along * along * back;
	float d = along * along * along;

	made.x = a * ends [ 0 ].x + b * ends [ 1 ].x + c * ends [ 2 ].x + d * ends [ 3 ].x;
	made.y = a * ends [ 0 ].y + b * ends [ 1 ].y + c * ends [ 2 ].y + d * ends [ 3 ].y;

	return made;

}

void fonts::outline_add ( outline& to, const outline& from ) {

	to.steps.add ( from.steps.data ( ), from.steps.count ( ) );
	to.points.add ( from.points.data ( ), from.points.count ( ) );

}

void fonts::outline_transform ( outline& shape, const placement& by ) {

	for ( point& each : shape.points )
		each = placement_apply ( by, each.x, each.y );

}

void fonts::extent_add ( extent& into, float x, float y ) {

	if ( !into.any ) {

		into.x_least = x;
		into.x_most = x;
		into.y_least = y;
		into.y_most = y;
		into.any = true;

		return;

	}

	into.x_least = stock::min ( into.x_least, x );
	into.x_most = stock::max ( into.x_most, x );
	into.y_least = stock::min ( into.y_least, y );
	into.y_most = stock::max ( into.y_most, y );

}

void fonts::extent_add_curve ( extent& into, const point* ends, int32_t count ) {

	for ( int32_t axis = 0; axis < 2; axis++ ) {

		float p [ 4 ];
		float turns [ 2 ] = { -1.0f, -1.0f };

		for ( int32_t i = 0; i < count; i++ )
			p [ i ] = axis == 0 ? ends [ i ].x : ends [ i ].y;

		if ( count == 3 ) {

			float under = p [ 0 ] - 2.0f * p [ 1 ] + p [ 2 ];

			if ( under != 0.0f )
				turns [ 0 ] = ( p [ 0 ] - p [ 1 ] ) / under;

		} else {

			float a = -p [ 0 ] + 3.0f * p [ 1 ] - 3.0f * p [ 2 ] + p [ 3 ];
			float b = 2.0f * ( p [ 0 ] - 2.0f * p [ 1 ] + p [ 2 ] );
			float c = p [ 1 ] - p [ 0 ];
			float inside = b * b - 4.0f * a * c;

			if ( a == 0.0f ) {

				if ( b != 0.0f )
					turns [ 0 ] = -c / b;

			} else if ( inside >= 0.0f ) {

				float root = stock::sqrt ( inside );

				turns [ 0 ] = ( -b + root ) / ( 2.0f * a );
				turns [ 1 ] = ( -b - root ) / ( 2.0f * a );

			}

		}

		for ( int32_t i = 0; i < 2; i++ ) {

			if ( turns [ i ] > 0.0f && turns [ i ] < 1.0f ) {

				point at = outline_curve_at ( ends, count, turns [ i ] );

				extent_add ( into, at.x, at.y );

			}

		}

	}

}

fonts::extent fonts::outline_extent ( const outline& shape ) {

	extent made;
	int32_t at = 0;

	for ( outline_step step : shape.steps ) {

		int32_t count = outline_step_points ( step );

		if ( at + count > shape.points.count ( ) )
			break;

		extent_add ( made, shape.points [ at + count - 1 ].x, shape.points [ at + count - 1 ].y );

		if ( count > 1 && at > 0 )
			extent_add_curve ( made, shape.points.data ( ) + at - 1, count + 1 );

		at += count;

	}

	return made;

}

double fonts::outline_area ( const outline& shape ) {

	double doubled = 0.0;
	double start_x = 0.0;
	double start_y = 0.0;
	double x = 0.0;
	double y = 0.0;
	int32_t at = 0;

	for ( outline_step step : shape.steps ) {

		int32_t count = outline_step_points ( step );

		if ( at + count > shape.points.count ( ) )
			break;

		const point* given = shape.points.data ( ) + at;
		double end_x = given [ count - 1 ].x;
		double end_y = given [ count - 1 ].y;

		if ( step == outline_step::MOVE ) {

			doubled += x * start_y - start_x * y;
			start_x = end_x;
			start_y = end_y;

		} else if ( step == outline_step::LINE ) {

			doubled += x * end_y - end_x * y;

		} else if ( step == outline_step::QUAD ) {

			double bend_x = given [ 0 ].x;
			double bend_y = given [ 0 ].y;

			doubled += x * end_y - end_x * y;
			doubled += ( ( bend_x - x ) * ( end_y - y ) - ( end_x - x ) * ( bend_y - y ) ) * 2.0 / 3.0;

		} else {

			double x1 = given [ 0 ].x;
			double y1 = given [ 0 ].y;
			double x2 = given [ 1 ].x;
			double y2 = given [ 1 ].y;
			double sum = 6.0 * ( x * y1 - x1 * y ) + 3.0 * ( x * y2 - x2 * y ) + ( x * end_y - end_x * y );

			sum += 3.0 * ( x1 * y2 - x2 * y1 ) + 3.0 * ( x1 * end_y - end_x * y1 ) + 6.0 * ( x2 * end_y - end_x * y2 );
			doubled += sum / 10.0;

		}

		x = end_x;
		y = end_y;
		at += count;

	}

	doubled += x * start_y - start_x * y;

	return doubled * 0.5;

}

void fonts::flat_add ( flat& into, point at, bool joint, int32_t began ) {

	if ( into.points.count ( ) > began && into.points.back ( ).x == at.x && into.points.back ( ).y == at.y ) {

		if ( joint )
			into.joints.back ( ) = 1;

		return;

	}

	into.points.push ( at );
	into.joints.push ( joint ? 1 : 0 );

}

void fonts::flat_end ( flat& into, int32_t began ) {

	int32_t count = into.points.count ( ) - began;

	if ( count > 1 && into.points.back ( ).x == into.points [ began ].x && into.points.back ( ).y == into.points [ began ].y ) {

		into.points.pop ( );
		into.joints.pop ( );
		into.joints [ began ] = 1;
		count--;

	}

	if ( count < 3 ) {

		into.points.cut ( began );
		into.joints.cut ( began );

		return;

	}

	into.ends.push ( into.points.count ( ) );

}

void fonts::outline_flatten ( const outline& shape, const placement& where, float tolerance, flat& out ) {

	out.clear ( );

	float slack = tolerance > 0.0001f ? tolerance : 0.0001f;
	int32_t at = 0;
	int32_t began = 0;
	point last;

	for ( outline_step step : shape.steps ) {

		int32_t count = outline_step_points ( step );
		point ends [ 4 ];

		if ( at + count > shape.points.count ( ) )
			break;

		ends [ 0 ] = last;

		for ( int32_t i = 0; i < count; i++ )
			ends [ i + 1 ] = placement_apply ( where, shape.points [ at + i ].x, shape.points [ at + i ].y );

		at += count;
		last = ends [ count ];

		if ( step == outline_step::MOVE ) {

			flat_end ( out, began );
			began = out.points.count ( );
			flat_add ( out, last, true, began );

			continue;

		}

		if ( step == outline_step::LINE ) {

			flat_add ( out, last, true, began );

			continue;

		}

		float bend_x = ends [ 0 ].x - 2.0f * ends [ 1 ].x + ends [ 2 ].x;
		float bend_y = ends [ 0 ].y - 2.0f * ends [ 1 ].y + ends [ 2 ].y;
		float bend = stock::sqrt ( bend_x * bend_x + bend_y * bend_y ) * 0.25f;

		if ( step == outline_step::CUBIC ) {

			float other_x = ends [ 1 ].x - 2.0f * ends [ 2 ].x + ends [ 3 ].x;
			float other_y = ends [ 1 ].y - 2.0f * ends [ 2 ].y + ends [ 3 ].y;
			float other = stock::sqrt ( other_x * other_x + other_y * other_y ) * 0.25f;

			bend = stock::max ( bend, other ) * 3.0f;

		}

		int32_t pieces = stock::clamp ( stock::ceil_to_int32 ( stock::sqrt ( bend / slack ) ), 1, PATH_PIECES_MOST );

		for ( int32_t i = 1; i < pieces; i++ )
			flat_add ( out, outline_curve_at ( ends, count + 1, static_cast < float > ( i ) / static_cast < float > ( pieces ) ), false, began );

		flat_add ( out, last, true, began );

	}

	flat_end ( out, began );

}

double fonts::flat_area ( const flat& shape ) {

	double doubled = 0.0;
	int32_t began = 0;

	for ( int32_t end : shape.ends ) {

		for ( int32_t i = began; i < end; i++ ) {

			const point& a = shape.points [ i ];
			const point& b = shape.points [ i + 1 < end ? i + 1 : began ];

			doubled += static_cast < double > ( a.x ) * b.y - static_cast < double > ( b.x ) * a.y;

		}

		began = end;

	}

	return doubled * 0.5;

}