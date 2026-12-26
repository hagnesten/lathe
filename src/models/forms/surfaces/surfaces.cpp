#include "models/forms/surfaces/surfaces.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool models::form_surface_ready ( form_surface& one ) {

	if ( !form_finite ( one.frame.origin ) || !( stock::abs ( one.wide ) < 1.0e30 ) || !( stock::abs ( one.tall ) < 1.0e30 ) )
		return false;

	if ( one.kind == form_surface_kind::CYLINDER || one.kind == form_surface_kind::SPHERE || one.kind == form_surface_kind::TORUS )
		if ( one.wide <= 0.0 )
			return false;

	if ( one.kind == form_surface_kind::CONE && ( one.wide < 0.0 || stock::abs ( one.tall ) < 1.0e-9 || stock::abs ( one.tall ) >= FORM_QUARTER_TURN - 1.0e-9 ) )
		return false;

	if ( one.kind == form_surface_kind::TORUS && one.tall <= 0.0 )
		return false;

	if ( one.kind == form_surface_kind::CYLINDER || one.kind == form_surface_kind::CONE || one.kind == form_surface_kind::SPHERE || one.kind == form_surface_kind::TORUS ) {

		one.turns [ 0 ] = FORM_WHOLE_TURN;
		one.highs [ 0 ] = FORM_WHOLE_TURN;
		one.bounded [ 0 ] = true;

	}

	if ( one.kind == form_surface_kind::SPHERE ) {

		one.lows [ 1 ] = -FORM_QUARTER_TURN;
		one.highs [ 1 ] = FORM_QUARTER_TURN;
		one.bounded [ 1 ] = true;
		one.pinched [ 2 ] = true;
		one.pinched [ 3 ] = true;

	} else if ( one.kind == form_surface_kind::TORUS ) {

		one.turns [ 1 ] = FORM_WHOLE_TURN;
		one.highs [ 1 ] = FORM_WHOLE_TURN;
		one.bounded [ 1 ] = true;

	} else if ( one.kind == form_surface_kind::CONE ) {

		double apex = -one.wide * stock::cos ( one.tall ) / stock::sin ( one.tall );
		int32_t side = one.tall > 0.0 ? 2 : 3;

		one.pinched [ side ] = true;
		( side == 2 ? one.lows : one.highs ) [ 1 ] = apex;

	} else if ( one.kind == form_surface_kind::DRAWN ) {

		if ( !form_curve_fine ( one.curve ) || form_length ( one.draw ) < FORM_TINY )
			return false;

		form_curve_range ( one.curve, one.lows [ 0 ], one.highs [ 0 ] );
		one.turns [ 0 ] = form_curve_turn ( one.curve );
		one.bounded [ 0 ] = one.curve.kind == form_curve_kind::ELLIPSE || one.curve.kind == form_curve_kind::SPLINE || one.curve.kind == form_curve_kind::CHAIN;

	} else if ( one.kind == form_surface_kind::SPUN ) {

		if ( !form_curve_fine ( one.curve ) )
			return false;

		one.turns [ 0 ] = FORM_WHOLE_TURN;
		one.highs [ 0 ] = FORM_WHOLE_TURN;
		one.bounded [ 0 ] = true;
		form_curve_range ( one.curve, one.lows [ 1 ], one.highs [ 1 ] );
		one.turns [ 1 ] = form_curve_turn ( one.curve );
		one.bounded [ 1 ] = one.curve.kind == form_curve_kind::ELLIPSE || one.curve.kind == form_curve_kind::SPLINE || one.curve.kind == form_curve_kind::CHAIN;

	} else if ( one.kind == form_surface_kind::SPLINE ) {

		if ( static_cast < int64_t > ( one.counts [ 0 ] ) * one.counts [ 1 ] != one.poles.count ( ) || ( !one.weights.empty ( ) && one.weights.count ( ) != one.poles.count ( ) ) )
			return false;

		for ( int32_t side = 0; side < 2; side++ ) {

			if ( !form_knots_fine ( one.knots [ side ], one.degrees [ side ], one.counts [ side ] ) )
				return false;

			one.lows [ side ] = one.knots [ side ] [ one.degrees [ side ] ];
			one.highs [ side ] = one.knots [ side ] [ one.counts [ side ] ];
			one.bounded [ side ] = true;

		}

		for ( const form_point& pole : one.poles )
			if ( !form_finite ( pole ) )
				return false;

		for ( double weight : one.weights )
			if ( !( weight > 1.0e-12 && weight < 1.0e12 ) )
				return false;

	}

	if ( one.kind == form_surface_kind::SPLINE || one.kind == form_surface_kind::SPUN )
		form_surface_ends ( one );

	return true;

}

void models::form_surface_ends ( form_surface& one ) {

	form_point low = { 1.0e300, 1.0e300, 1.0e300 };
	form_point high = { -1.0e300, -1.0e300, -1.0e300 };

	if ( !one.bounded [ 1 ] )
		return;

	for ( int32_t j = 0; j <= FORM_LOOKS_SIDE; j++ )
		for ( int32_t i = 0; i <= FORM_LOOKS_SIDE; i++ ) {

			form_touch touch;

			form_surface_at ( one, { one.lows [ 0 ] + ( one.highs [ 0 ] - one.lows [ 0 ] ) * i / FORM_LOOKS_SIDE, one.lows [ 1 ] + ( one.highs [ 1 ] - one.lows [ 1 ] ) * j / FORM_LOOKS_SIDE }, touch );
			one.looks.push ( touch.point );
			low = { stock::min ( low.x, touch.point.x ), stock::min ( low.y, touch.point.y ), stock::min ( low.z, touch.point.z ) };
			high = { stock::max ( high.x, touch.point.x ), stock::max ( high.y, touch.point.y ), stock::max ( high.z, touch.point.z ) };

		}

	one.size = form_apart ( low, high );

	double close = one.size * FORM_AXIS_NEAR;
	int32_t wide = FORM_LOOKS_SIDE + 1;

	for ( int32_t side = 0; side < 2; side++ ) {

		double apart = 0.0;
		double ends [ 2 ] = { 0.0, 0.0 };

		for ( int32_t i = 0; i < wide; i++ ) {

			int32_t first = side == 0 ? i * wide : i;
			int32_t last = side == 0 ? i * wide + FORM_LOOKS_SIDE : FORM_LOOKS_SIDE * wide + i;
			int32_t end = side == 0 ? FORM_LOOKS_SIDE : FORM_LOOKS_SIDE * wide;

			apart = stock::max ( apart, form_apart ( one.looks [ first ], one.looks [ last ] ) );
			ends [ 0 ] = stock::max ( ends [ 0 ], form_apart ( one.looks [ first ], one.looks [ 0 ] ) );
			ends [ 1 ] = stock::max ( ends [ 1 ], form_apart ( one.looks [ last ], one.looks [ end ] ) );

		}

		one.pinched [ side * 2 ] = ends [ 0 ] <= close;
		one.pinched [ side * 2 + 1 ] = ends [ 1 ] <= close;

		if ( one.turns [ side ] == 0.0 && apart <= close && !( ends [ 0 ] <= close && ends [ 1 ] <= close ) )
			one.turns [ side ] = one.highs [ side ] - one.lows [ side ];

	}

}

double models::form_near_turn ( double value, double near, double turn ) {

	return turn > 0.0 ? value + stock::floor ( ( near - value ) / turn + 0.5 ) * turn : value;

}

void models::form_surface_at ( const form_surface& one, const form_spot& at, form_touch& out ) {

	double turned = stock::cos ( at.u );
	double raised = stock::sin ( at.u );
	double wide = one.wide;
	double slope = 0.0;
	double climb = 1.0;
	double up = at.v;

	if ( one.kind == form_surface_kind::PLANE ) {

		out.point = form_placed ( one.frame, { at.u, at.v, 0.0 } );
		out.along = one.frame.along;
		out.across = one.frame.across;
		out.normal = one.frame.up;

		return;

	}

	if ( one.kind == form_surface_kind::SPLINE ) {

		form_surface_spline_at ( one, at, out );

		return;

	}

	if ( one.kind == form_surface_kind::DRAWN || one.kind == form_surface_kind::SPUN ) {

		double place = one.kind == form_surface_kind::DRAWN ? at.u : at.v;
		double span = one.bounded [ one.kind == form_surface_kind::DRAWN ? 0 : 1 ] ? ( one.kind == form_surface_kind::DRAWN ? one.highs [ 0 ] - one.lows [ 0 ] : one.highs [ 1 ] - one.lows [ 1 ] ) : 1.0;
		double step = span * 1.0e-5;
		double first = 0.0;
		double last = 0.0;

		form_curve_range ( one.curve, first, last );

		bool held = form_curve_turn ( one.curve ) == 0.0 && ( one.curve.kind == form_curve_kind::SPLINE || one.curve.kind == form_curve_kind::CHAIN );
		double low = held ? stock::max ( place - step, first ) : place - step;
		double high = held ? stock::min ( place + step, last ) : place + step;
		form_point point = form_curve_at ( one.curve, place );
		form_point along = form_scaled ( form_add ( form_curve_at ( one.curve, high ), form_curve_at ( one.curve, low ), -1.0 ), high > low ? 1.0 / ( high - low ) : 0.0 );

		if ( one.kind == form_surface_kind::DRAWN ) {

			out.point = form_add ( point, one.draw, at.v );
			out.along = along;
			out.across = one.draw;

		} else {

			out.point = form_spun ( point, one.frame.origin, one.frame.up, at.u );
			out.across = form_spun ( along, form_point ( ), one.frame.up, at.u );
			out.along = form_cross ( one.frame.up, form_add ( out.point, one.frame.origin, -1.0 ) );

			if ( form_length ( out.along ) < one.size * FORM_AXIS_NEAR )
				out.along = form_cross ( one.frame.up, form_add ( form_add ( out.point, out.across, place > ( first + last ) * 0.5 ? -span * 0.01 : span * 0.01 ), one.frame.origin, -1.0 ) );

		}

		out.normal = form_unit ( form_cross ( out.along, out.across ) );

		return;

	}

	if ( one.kind == form_surface_kind::CONE ) {

		wide = one.wide + at.v * stock::sin ( one.tall ) / stock::cos ( one.tall );
		slope = stock::sin ( one.tall ) / stock::cos ( one.tall );

	} else if ( one.kind == form_surface_kind::SPHERE ) {

		wide = one.wide * stock::cos ( at.v );
		up = one.wide * stock::sin ( at.v );
		slope = -up;
		climb = wide;

	} else if ( one.kind == form_surface_kind::TORUS ) {

		wide = one.wide + one.tall * stock::cos ( at.v );
		up = one.tall * stock::sin ( at.v );
		slope = -up;
		climb = one.tall * stock::cos ( at.v );

	}

	form_point outward = form_turned ( one.frame, { turned, raised, 0.0 } );
	form_point around = form_turned ( one.frame, { -raised, turned, 0.0 } );

	out.point = form_add ( form_add ( one.frame.origin, outward, wide ), one.frame.up, up );
	out.along = form_scaled ( around, wide );
	out.across = form_add ( form_scaled ( outward, slope ), one.frame.up, climb );
	out.normal = form_unit ( form_cross ( around, out.across ) );

}

void models::form_surface_spline_at ( const form_surface& one, const form_spot& at, form_touch& out ) {

	const double shares [ FORM_NUDGES ] = { 0.001, 0.01, 0.1, 0.5 };

	if ( form_surface_spline_faces ( one, at, out ) )
		return;

	for ( double share : shares ) {

		form_touch beside;

		if ( !form_surface_spline_faces ( one, { at.u + ( ( one.lows [ 0 ] + one.highs [ 0 ] ) * 0.5 - at.u ) * share, at.v + ( ( one.lows [ 1 ] + one.highs [ 1 ] ) * 0.5 - at.v ) * share }, beside ) )
			continue;

		out.normal = beside.normal;

		return;

	}

}

bool models::form_surface_spline_faces ( const form_surface& one, const form_spot& at, form_touch& out ) {

	form_basis across;
	form_basis along;
	form_point sums [ 3 ];
	double wholes [ 3 ] = { 0.0, 0.0, 0.0 };
	double u = at.u;
	double v = at.v;

	if ( one.turns [ 0 ] > 0.0 && ( u < one.lows [ 0 ] || u > one.highs [ 0 ] ) )
		u -= stock::floor ( ( u - one.lows [ 0 ] ) / one.turns [ 0 ] ) * one.turns [ 0 ];

	if ( one.turns [ 1 ] > 0.0 && ( v < one.lows [ 1 ] || v > one.highs [ 1 ] ) )
		v -= stock::floor ( ( v - one.lows [ 1 ] ) / one.turns [ 1 ] ) * one.turns [ 1 ];

	form_basis_at ( one.knots [ 0 ], one.degrees [ 0 ], one.counts [ 0 ], u, along );
	form_basis_at ( one.knots [ 1 ], one.degrees [ 1 ], one.counts [ 1 ], v, across );

	for ( int32_t i = 0; i <= one.degrees [ 0 ]; i++ )
		for ( int32_t j = 0; j <= one.degrees [ 1 ]; j++ ) {

			int32_t pole = ( along.first + i ) * one.counts [ 1 ] + across.first + j;
			double weight = one.weights.empty ( ) ? 1.0 : one.weights [ pole ];
			double shares [ 3 ] = { along.value [ i ] * across.value [ j ] * weight, along.slope [ i ] * across.value [ j ] * weight, along.value [ i ] * across.slope [ j ] * weight };

			for ( int32_t k = 0; k < 3; k++ ) {

				sums [ k ] = form_add ( sums [ k ], one.poles [ pole ], shares [ k ] );
				wholes [ k ] += shares [ k ];

			}

		}

	double by = wholes [ 0 ] != 0.0 ? 1.0 / wholes [ 0 ] : 1.0;

	out.point = form_scaled ( sums [ 0 ], by );
	out.along = form_scaled ( form_add ( sums [ 1 ], out.point, -wholes [ 1 ] ), by );
	out.across = form_scaled ( form_add ( sums [ 2 ], out.point, -wholes [ 2 ] ), by );

	form_point facing = form_cross ( out.along, out.across );
	double strength = form_length ( facing );
	double wide = stock::max ( form_length ( out.along ), form_length ( out.across ) );
	double narrow = stock::min ( form_length ( out.along ), form_length ( out.across ) );

	bool faces = narrow > wide * 1.0e-9 && strength > 1.0e-9 * wide * narrow;

	out.normal = faces ? form_scaled ( facing, 1.0 / strength ) : form_point ( );

	return faces;

}

models::form_spot models::form_surface_find ( const form_surface& one, const form_point& point, const form_spot* near ) {

	form_point local = form_local ( one.frame, point );
	double across = stock::sqrt ( local.x * local.x + local.y * local.y );
	form_spot made;

	if ( one.kind == form_surface_kind::PLANE )
		return { local.x, local.y };

	if ( one.kind == form_surface_kind::SPLINE )
		return form_surface_search ( one, point, near );

	if ( one.kind == form_surface_kind::DRAWN ) {

		form_point way = form_unit ( one.draw );
		form_point side = form_add ( point, way, -form_dot ( point, way ) );
		form_curve flat = one.curve;

		if ( flat.kind == form_curve_kind::SPLINE || flat.kind == form_curve_kind::CHAIN )
			for ( form_point& pole : flat.spline.poles )
				pole = form_add ( pole, way, -form_dot ( pole, way ) );

		made.u = form_curve_find ( flat, flat.kind == form_curve_kind::SPLINE || flat.kind == form_curve_kind::CHAIN ? side : point );

		for ( int32_t i = 0; i < 8 && flat.kind != form_curve_kind::SPLINE && flat.kind != form_curve_kind::CHAIN; i++ ) {

			form_point on = form_curve_at ( flat, made.u );

			made.u = form_curve_find ( flat, form_add ( point, way, -form_dot ( form_add ( point, on, -1.0 ), way ) ) );

		}

		made.v = form_dot ( form_add ( point, form_curve_at ( one.curve, made.u ), -1.0 ), way ) / form_length ( one.draw );

	} else if ( one.kind == form_surface_kind::SPUN ) {

		if ( !one.looks.empty ( ) )
			return form_surface_search ( one, point, near );

		form_point start = form_local ( one.frame, form_curve_at ( one.curve, 0.0 ) );
		form_point ahead = form_local ( one.frame, form_curve_at ( one.curve, 1.0 ) );
		form_point way = form_add ( ahead, start, -1.0 );

		made.v = stock::abs ( way.z ) > 1.0e-12 ? ( local.z - start.z ) / way.z : 0.0;

		if ( stock::abs ( way.z ) <= 1.0e-12 ) {

			double a = way.x * way.x + way.y * way.y;
			double b = start.x * way.x + start.y * way.y;
			double c = start.x * start.x + start.y * start.y - across * across;
			double root = stock::sqrt ( stock::max ( b * b - a * c, 0.0 ) );

			made.v = a > 0.0 ? ( -b + root ) / a : 0.0;

		}

		form_point on = form_add ( start, way, made.v );

		made.u = across > 0.0 ? stock::atan2 ( local.y, local.x ) - stock::atan2 ( on.y, on.x ) : 0.0;

	} else {

		made.u = across > 0.0 ? stock::atan2 ( local.y, local.x ) : 0.0;
		made.v = local.z;

		if ( one.kind == form_surface_kind::SPHERE )
			made.v = stock::atan2 ( local.z, across );
		else if ( one.kind == form_surface_kind::TORUS )
			made.v = stock::atan2 ( local.z, across - one.wide );

	}

	if ( near ) {

		made.u = form_near_turn ( made.u, near->u, one.turns [ 0 ] );
		made.v = form_near_turn ( made.v, near->v, one.turns [ 1 ] );

	}

	return made;

}

models::form_spot models::form_surface_search ( const form_surface& one, const form_point& point, const form_spot* near ) {

	double apart = 1.0e300;
	double good = one.size * 1.0e-6;
	form_spot best;

	if ( near ) {

		best = form_surface_close_in ( one, point, *near, apart );

		if ( apart <= good )
			return best;

	}

	int32_t wide = FORM_LOOKS_SIDE + 1;
	int32_t kept [ 4 ] = { -1, -1, -1, -1 };
	double far [ 4 ] = { 1.0e300, 1.0e300, 1.0e300, 1.0e300 };

	for ( int32_t i = 0; i < one.looks.count ( ); i++ ) {

		double away = form_apart ( one.looks [ i ], point );

		for ( int32_t k = 0; k < 4; k++ )
			if ( away < far [ k ] ) {

				for ( int32_t j = 3; j > k; j-- ) {

					far [ j ] = far [ j - 1 ];
					kept [ j ] = kept [ j - 1 ];

				}

				far [ k ] = away;
				kept [ k ] = i;

				break;

			}

	}

	for ( int32_t k = 0; k < 4 && apart > good; k++ ) {

		if ( kept [ k ] < 0 )
			break;

		double away = 0.0;
		form_spot start = { one.lows [ 0 ] + ( one.highs [ 0 ] - one.lows [ 0 ] ) * ( kept [ k ] % wide ) / FORM_LOOKS_SIDE, one.lows [ 1 ] + ( one.highs [ 1 ] - one.lows [ 1 ] ) * ( kept [ k ] / wide ) / FORM_LOOKS_SIDE };
		form_spot found = form_surface_close_in ( one, point, start, away );

		if ( away < apart ) {

			apart = away;
			best = found;

		}

	}

	if ( near ) {

		best.u = form_near_turn ( best.u, near->u, one.turns [ 0 ] );
		best.v = form_near_turn ( best.v, near->v, one.turns [ 1 ] );

	}

	return best;

}

models::form_spot models::form_surface_close_in ( const form_surface& one, const form_point& point, form_spot from, double& apart ) {

	form_touch touch;

	form_surface_at ( one, from, touch );
	apart = form_apart ( touch.point, point );

	for ( int32_t i = 0; i < FORM_SEARCH_STEPS && apart > one.size * 1.0e-12; i++ ) {

		form_point off = form_add ( point, touch.point, -1.0 );
		double a = form_dot ( touch.along, touch.along );
		double b = form_dot ( touch.along, touch.across );
		double c = form_dot ( touch.across, touch.across );
		double p = form_dot ( off, touch.along );
		double q = form_dot ( off, touch.across );

		a += a * 1.0e-9 + 1.0e-300;
		c += c * 1.0e-9 + 1.0e-300;

		double whole = a * c - b * b;
		double u = stock::abs ( whole ) > a * c * 1.0e-14 ? ( p * c - q * b ) / whole : p / a;
		double v = stock::abs ( whole ) > a * c * 1.0e-14 ? ( q * a - p * b ) / whole : q / c;
		double share = 1.0;
		bool better = false;

		for ( int32_t k = 0; k < 8 && !better; k++, share *= 0.5 ) {

			form_spot tried = { from.u + u * share, from.v + v * share };
			form_touch there;

			if ( one.turns [ 0 ] == 0.0 && one.bounded [ 0 ] )
				tried.u = stock::clamp ( tried.u, one.lows [ 0 ], one.highs [ 0 ] );

			if ( one.turns [ 1 ] == 0.0 && one.bounded [ 1 ] )
				tried.v = stock::clamp ( tried.v, one.lows [ 1 ], one.highs [ 1 ] );

			form_surface_at ( one, tried, there );

			double away = form_apart ( there.point, point );

			if ( away < apart ) {

				better = true;
				apart = away;
				from = tried;
				touch = there;

			}

		}

		if ( !better )
			break;

	}

	return from;

}

bool models::form_surface_pinch ( const form_surface& one, const form_point& point, const form_spot& at, double reach, int32_t& side ) {

	for ( side = 0; side < 4; side++ ) {

		if ( !one.pinched [ side ] )
			continue;

		form_spot end = at;
		form_touch touch;
		int32_t way = side / 2;

		( way == 0 ? end.u : end.v ) = side & 1 ? one.highs [ way ] : one.lows [ way ];
		form_surface_at ( one, end, touch );

		if ( form_apart ( touch.point, point ) <= reach )
			return true;

	}

	return false;

}