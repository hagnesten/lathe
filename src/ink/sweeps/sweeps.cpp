#include "ink/sweeps/sweeps.h"
#include "fonts/raster/coverage/coverage.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void ink::sweep_runs::clear ( ) {

	points.clear ( );
	ends.clear ( );
	closed.clear ( );

}

float ink::sweeps_length ( float x, float y ) {

	return stock::sqrt ( x * x + y * y );

}

void ink::sweeps_flatten ( const path& of, const fonts::placement& where, float tolerance, sweep_runs& out ) {

	int32_t at = 0;
	int32_t run = -1;
	int32_t began = 0;
	bool drawn = false;
	fonts::point last;

	out.clear ( );

	for ( fonts::outline_step step : of.shape.steps ) {

		int32_t count = fonts::outline_step_points ( step );
		fonts::point ends [ 4 ];

		if ( at + count > of.shape.points.count ( ) || out.points.count ( ) > SWEEPS_POINTS_MOST )
			break;

		ends [ 0 ] = last;

		for ( int32_t i = 0; i < count; i++ )
			ends [ i + 1 ] = fonts::placement_apply ( where, of.shape.points [ at + i ].x, of.shape.points [ at + i ].y );

		at += count;
		last = ends [ count ];

		if ( step == fonts::outline_step::MOVE ) {

			if ( drawn ) {

				out.ends.push ( out.points.count ( ) );
				out.closed.push ( run < of.closed.count ( ) ? of.closed [ run ] : 0 );

			} else {

				out.points.cut ( began );

			}

			run++;
			began = out.points.count ( );
			drawn = false;
			out.points.push ( last );

			continue;

		}

		drawn = true;

		if ( step != fonts::outline_step::LINE ) {

			float bend = sweeps_length ( ends [ 0 ].x - 2.0f * ends [ 1 ].x + ends [ 2 ].x, ends [ 0 ].y - 2.0f * ends [ 1 ].y + ends [ 2 ].y ) * 0.25f;

			if ( step == fonts::outline_step::CUBIC )
				bend = stock::max ( bend, sweeps_length ( ends [ 1 ].x - 2.0f * ends [ 2 ].x + ends [ 3 ].x, ends [ 1 ].y - 2.0f * ends [ 2 ].y + ends [ 3 ].y ) * 0.25f ) * 3.0f;

			int32_t pieces = stock::clamp ( stock::ceil_to_int32 ( stock::sqrt ( bend / tolerance ) ), 1, SWEEPS_PIECES_MOST );

			for ( int32_t i = 1; i < pieces; i++ )
				out.points.push ( fonts::outline_curve_at ( ends, count + 1, static_cast < float > ( i ) / static_cast < float > ( pieces ) ) );

		}

		if ( last.x != out.points.back ( ).x || last.y != out.points.back ( ).y )
			out.points.push ( last );

	}

	if ( drawn ) {

		out.ends.push ( out.points.count ( ) );
		out.closed.push ( run >= 0 && run < of.closed.count ( ) ? of.closed [ run ] : 0 );

	} else {

		out.points.cut ( began );

	}

}

void ink::sweeps_place ( sweep_runs& runs, const fonts::placement& where ) {

	for ( fonts::point& each : runs.points )
		each = fonts::placement_apply ( where, each.x, each.y );

}

void ink::sweeps_polygon ( sweep_runs& to, const fonts::point* corners, int32_t count ) {

	double doubled = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		const fonts::point& a = corners [ i ];
		const fonts::point& b = corners [ i + 1 < count ? i + 1 : 0 ];

		doubled += static_cast < double > ( a.x ) * b.y - static_cast < double > ( b.x ) * a.y;

	}

	if ( doubled == 0.0 )
		return;

	for ( int32_t i = 0; i < count; i++ )
		to.points.push ( corners [ doubled > 0.0 ? i : count - 1 - i ] );

	to.ends.push ( to.points.count ( ) );
	to.closed.push ( 1 );

}

void ink::sweeps_disk ( sweep_runs& to, fonts::point at, float radius, float tolerance ) {

	float share = stock::clamp ( 1.0f - tolerance / radius, -1.0f, 1.0f );
	int32_t sides = stock::clamp ( stock::ceil_to_int32 ( stock::pi_float / stock::max ( stock::acos ( share ), 0.01f ) ), 8, SWEEPS_PIECES_MOST );
	int32_t began = to.points.count ( );

	for ( int32_t i = 0; i < sides; i++ ) {

		float sine = 0.0f;
		float cosine = 1.0f;

		stock::sin_cos ( stock::tau_float * static_cast < float > ( i ) / static_cast < float > ( sides ), sine, cosine );
		to.points.push ( { at.x + cosine * radius, at.y + sine * radius } );

	}

	if ( to.points.count ( ) > began ) {

		to.ends.push ( to.points.count ( ) );
		to.closed.push ( 1 );

	}

}

void ink::sweeps_joint ( sweep_runs& to, const pen& with, fonts::point before, fonts::point at, fonts::point after, float tolerance ) {

	float half = with.width * 0.5f;
	float ax = at.x - before.x;
	float ay = at.y - before.y;
	float bx = after.x - at.x;
	float by = after.y - at.y;
	float a = sweeps_length ( ax, ay );
	float b = sweeps_length ( bx, by );

	if ( !( a > 0.0f ) || !( b > 0.0f ) )
		return;

	ax /= a;
	ay /= a;
	bx /= b;
	by /= b;

	float cross = ax * by - ay * bx;
	float along = ax * bx + ay * by;

	if ( with.join == pen_join::ROUND ) {

		if ( along < 0.9999f )
			sweeps_disk ( to, at, half, tolerance );

		return;

	}

	float side = cross > 0.0f ? -half : half;
	fonts::point one = { at.x - ay * side, at.y + ax * side };
	fonts::point two = { at.x - by * side, at.y + bx * side };
	float opened = ( 1.0f + along ) * 0.5f;

	if ( with.join == pen_join::MITER && opened * with.miter * with.miter >= 1.0f && opened > 1.0e-6f ) {

		float mx = -( ay + by ) * side * 0.5f / opened;
		float my = ( ax + bx ) * side * 0.5f / opened;
		const fonts::point corners [ 4 ] = { at, one, { at.x + mx, at.y + my }, two };

		sweeps_polygon ( to, corners, 4 );

		return;

	}

	const fonts::point corners [ 3 ] = { at, one, two };

	sweeps_polygon ( to, corners, 3 );

}

void ink::sweeps_dash ( const sweep_runs& from, const pen& with, sweep_runs& out ) {

	float whole = 0.0f;
	int32_t began = 0;

	out.clear ( );

	for ( float dash : with.dashes )
		whole += dash;

	for ( int32_t r = 0; r < from.ends.count ( ); r++ ) {

		int32_t count = from.ends [ r ] - began;
		int32_t segments = from.closed [ r ] ? count : count - 1;
		float off = stock::fmod ( with.dash_from, whole );
		int32_t which = 0;
		bool on = true;

		if ( off < 0.0f )
			off += whole;

		while ( off >= with.dashes [ which ] && whole > 0.0f ) {

			off -= with.dashes [ which ];
			which = ( which + 1 ) % with.dashes.count ( );
			on = !on;

		}

		float left = with.dashes [ which ] - off;
		int32_t opened = out.points.count ( );

		if ( on )
			out.points.push ( from.points [ began ] );

		for ( int32_t i = 0; i < segments && out.points.count ( ) < SWEEPS_POINTS_MOST; i++ ) {

			fonts::point a = from.points [ began + i ];
			fonts::point b = from.points [ began + ( i + 1 ) % count ];
			float length = sweeps_length ( b.x - a.x, b.y - a.y );
			float gone = 0.0f;

			while ( length - gone > left && out.points.count ( ) < SWEEPS_POINTS_MOST ) {

				gone += left;

				float share = gone / length;
				fonts::point at = { a.x + ( b.x - a.x ) * share, a.y + ( b.y - a.y ) * share };

				if ( on ) {

					out.points.push ( at );
					out.ends.push ( out.points.count ( ) );
					out.closed.push ( 0 );

				} else {

					opened = out.points.count ( );
					out.points.push ( at );

				}

				on = !on;
				which = ( which + 1 ) % with.dashes.count ( );
				left = with.dashes [ which ];

			}

			left -= length - gone;

			if ( on )
				out.points.push ( b );

		}

		if ( on && out.points.count ( ) > opened + 1 ) {

			out.ends.push ( out.points.count ( ) );
			out.closed.push ( 0 );

		} else if ( on ) {

			out.points.cut ( opened );

		}

		began = from.ends [ r ];

	}

}

void ink::sweeps_stroke ( const sweep_runs& from, const pen& with, float tolerance, sweep_runs& out ) {

	float half = with.width * 0.5f;
	int32_t began = 0;

	out.clear ( );

	for ( int32_t r = 0; r < from.ends.count ( ) && out.points.count ( ) < SWEEPS_POINTS_MOST; r++ ) {

		int32_t count = from.ends [ r ] - began;
		const fonts::point* points = from.points.data ( ) + began;
		bool closed = from.closed [ r ] != 0;

		began = from.ends [ r ];

		if ( closed && count > 1 && points [ 0 ].x == points [ count - 1 ].x && points [ 0 ].y == points [ count - 1 ].y )
			count--;

		if ( count < 2 ) {

			const fonts::point box [ 4 ] = { { points [ 0 ].x - half, points [ 0 ].y - half }, { points [ 0 ].x + half, points [ 0 ].y - half }, { points [ 0 ].x + half, points [ 0 ].y + half }, { points [ 0 ].x - half, points [ 0 ].y + half } };

			if ( with.cap == pen_cap::ROUND )
				sweeps_disk ( out, points [ 0 ], half, tolerance );
			else if ( with.cap == pen_cap::SQUARE )
				sweeps_polygon ( out, box, 4 );

			continue;

		}

		int32_t segments = closed ? count : count - 1;

		for ( int32_t i = 0; i < segments; i++ ) {

			fonts::point a = points [ i ];
			fonts::point b = points [ ( i + 1 ) % count ];
			float length = sweeps_length ( b.x - a.x, b.y - a.y );

			if ( !( length > 0.0f ) )
				continue;

			float nx = ( b.x - a.x ) / length * half;
			float ny = ( b.y - a.y ) / length * half;

			if ( !closed && with.cap == pen_cap::SQUARE && i == 0 )
				a = { a.x - nx, a.y - ny };

			if ( !closed && with.cap == pen_cap::SQUARE && i == segments - 1 )
				b = { b.x + nx, b.y + ny };

			const fonts::point corners [ 4 ] = { { a.x - ny, a.y + nx }, { a.x + ny, a.y - nx }, { b.x + ny, b.y - nx }, { b.x - ny, b.y + nx } };

			sweeps_polygon ( out, corners, 4 );

			if ( closed || i + 1 < segments )
				sweeps_joint ( out, with, points [ i ], points [ ( i + 1 ) % count ], points [ ( i + 2 ) % count ], tolerance );

		}

		if ( !closed && with.cap == pen_cap::ROUND ) {

			sweeps_disk ( out, points [ 0 ], half, tolerance );
			sweeps_disk ( out, points [ count - 1 ], half, tolerance );

		}

	}

}

bool ink::sweeps_bounds ( const sweep_runs& runs, const sweep_box& within, sweep_box& out ) {

	fonts::extent all;

	for ( const fonts::point& each : runs.points )
		fonts::extent_add ( all, each.x, each.y );

	if ( !all.any )
		return false;

	float right = static_cast < float > ( within.left + within.width );
	float bottom = static_cast < float > ( within.top + within.height );
	float left = stock::max ( stock::floor ( all.x_least ), static_cast < float > ( within.left ) );
	float top = stock::max ( stock::floor ( all.y_least ), static_cast < float > ( within.top ) );

	right = stock::min ( stock::ceil ( all.x_most ), right );
	bottom = stock::min ( stock::ceil ( all.y_most ), bottom );

	if ( !( right > left ) || !( bottom > top ) )
		return false;

	out.left = static_cast < int32_t > ( left );
	out.top = static_cast < int32_t > ( top );
	out.width = static_cast < int32_t > ( right ) - out.left;
	out.height = static_cast < int32_t > ( bottom ) - out.top;

	return true;

}

void ink::sweeps_cover ( const sweep_runs& runs, const sweep_box& box, bool odd, stock::list < float >& cells, stock::list < float >& out ) {

	int32_t stride = box.width + 2;
	int32_t began = 0;
	float left = static_cast < float > ( box.left );
	float top = static_cast < float > ( box.top );

	cells.fill ( stride * box.height, 0.0f );
	out.resize ( box.width * box.height );

	for ( int32_t end : runs.ends ) {

		for ( int32_t i = began; i < end; i++ ) {

			const fonts::point& a = runs.points [ i ];
			const fonts::point& b = runs.points [ i + 1 < end ? i + 1 : began ];

			fonts::raster_segment ( cells.data ( ), stride, box.height, { a.x - left, a.y - top }, { b.x - left, b.y - top } );

		}

		began = end;

	}

	for ( int32_t row = 0; row < box.height; row++ ) {

		const float* line = cells.data ( ) + static_cast < int64_t > ( row ) * stride;
		float* into = out.data ( ) + static_cast < int64_t > ( row ) * box.width;
		float running = 0.0f;

		for ( int32_t x = 0; x < box.width; x++ ) {

			running += line [ x ];

			float value = stock::abs ( running );

			if ( odd ) {

				value -= 2.0f * stock::floor ( value * 0.5f );
				value = value > 1.0f ? 2.0f - value : value;

			}

			into [ x ] = value < 1.0f / 1024.0f ? 0.0f : stock::min ( value, 1.0f );

		}

	}

}