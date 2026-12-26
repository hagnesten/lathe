#include "models/forms/curves/curves.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/exponential/exponential.h"

bool models::form_knots_fine ( const stock::list < double >& knots, int32_t degree, int32_t poles ) {

	if ( degree < 1 || degree > FORM_DEGREE_MOST || poles <= degree || poles > FORM_POLES_MOST || knots.count ( ) != poles + degree + 1 )
		return false;

	for ( int32_t i = 0; i < knots.count ( ); i++ )
		if ( !( stock::abs ( knots [ i ] ) < 1.0e30 ) || ( i > 0 && knots [ i ] < knots [ i - 1 ] ) )
			return false;

	return knots [ poles ] > knots [ degree ];

}

void models::form_basis_at ( const stock::list < double >& knots, int32_t degree, int32_t poles, double at, form_basis& out ) {

	int32_t low = degree;
	int32_t high = poles - 1;

	at = stock::clamp ( at, knots [ degree ], knots [ poles ] );

	while ( low < high ) {

		int32_t half = ( low + high + 1 ) / 2;

		if ( knots [ half ] <= at )
			low = half;
		else
			high = half - 1;

	}

	while ( low > degree && knots [ low ] >= knots [ low + 1 ] )
		low--;

	double lefts [ FORM_DEGREE_MOST + 1 ] = { };
	double rights [ FORM_DEGREE_MOST + 1 ] = { };
	double lower [ FORM_DEGREE_MOST + 1 ] = { };

	out = form_basis ( );
	out.first = low - degree;
	out.value [ 0 ] = 1.0;

	for ( int32_t k = 1; k <= degree; k++ ) {

		double carried = 0.0;

		lefts [ k ] = at - knots [ low + 1 - k ];
		rights [ k ] = knots [ low + k ] - at;

		if ( k == degree )
			for ( int32_t i = 0; i < k; i++ )
				lower [ i ] = out.value [ i ];

		for ( int32_t i = 0; i < k; i++ ) {

			double span = rights [ i + 1 ] + lefts [ k - i ];
			double share = span > 0.0 ? out.value [ i ] / span : 0.0;

			out.value [ i ] = carried + rights [ i + 1 ] * share;
			carried = lefts [ k - i ] * share;

		}

		out.value [ k ] = carried;

	}

	for ( int32_t i = 0; i <= degree; i++ ) {

		int32_t own = low - degree + i;
		double before = knots [ own + degree ] - knots [ own ];
		double after = knots [ own + degree + 1 ] - knots [ own + 1 ];
		double slope = 0.0;

		if ( i > 0 && before > 0.0 )
			slope += lower [ i - 1 ] / before;

		if ( i < degree && after > 0.0 )
			slope -= lower [ i ] / after;

		out.slope [ i ] = slope * degree;

	}

}

bool models::form_curve_fine ( const form_curve& one ) {

	const form_spline& spline = one.spline;

	if ( !form_finite ( one.frame.origin ) || !( stock::abs ( one.wide ) < 1.0e30 ) || !( stock::abs ( one.tall ) < 1.0e30 ) )
		return false;

	for ( const form_point& pole : spline.poles )
		if ( !form_finite ( pole ) )
			return false;

	for ( double weight : spline.weights )
		if ( !( weight > 1.0e-12 && weight < 1.0e12 ) )
			return false;

	if ( one.kind == form_curve_kind::CHAIN )
		return spline.poles.count ( ) >= 2;

	if ( one.kind == form_curve_kind::SPLINE )
		return form_knots_fine ( spline.knots, spline.degree, spline.poles.count ( ) ) && ( spline.weights.empty ( ) || spline.weights.count ( ) == spline.poles.count ( ) );

	return one.kind == form_curve_kind::LINE || ( one.wide > 0.0 && one.tall > 0.0 );

}

void models::form_curve_range ( const form_curve& one, double& first, double& last ) {

	first = 0.0;
	last = 1.0;

	if ( one.kind == form_curve_kind::ELLIPSE ) {

		last = FORM_WHOLE_TURN;

	} else if ( one.kind == form_curve_kind::CHAIN ) {

		last = one.spline.poles.count ( ) - 1;

	} else if ( one.kind == form_curve_kind::SPLINE ) {

		first = one.spline.knots [ one.spline.degree ];
		last = one.spline.knots [ one.spline.poles.count ( ) ];

	}

}

double models::form_curve_turn ( const form_curve& one ) {

	double first = 0.0;
	double last = 0.0;

	if ( one.kind == form_curve_kind::ELLIPSE )
		return FORM_WHOLE_TURN;

	if ( !one.closed || ( one.kind != form_curve_kind::SPLINE && one.kind != form_curve_kind::CHAIN ) )
		return 0.0;

	form_curve_range ( one, first, last );

	return last - first;

}

models::form_point models::form_curve_at ( const form_curve& one, double at ) {

	const form_spline& spline = one.spline;

	if ( one.kind == form_curve_kind::LINE )
		return form_add ( one.frame.origin, one.frame.along, at * one.wide );

	if ( one.kind == form_curve_kind::ELLIPSE )
		return form_placed ( one.frame, { one.wide * stock::cos ( at ), one.tall * stock::sin ( at ), 0.0 } );

	if ( one.kind == form_curve_kind::PARABOLA )
		return form_placed ( one.frame, { one.wide * at * at, 2.0 * one.wide * at, 0.0 } );

	if ( one.kind == form_curve_kind::HYPERBOLA ) {

		double grown = stock::exp ( stock::clamp ( at, -60.0, 60.0 ) );

		return form_placed ( one.frame, { one.wide * ( grown + 1.0 / grown ) * 0.5, one.tall * ( grown - 1.0 / grown ) * 0.5, 0.0 } );

	}

	double turn = form_curve_turn ( one );
	double first = 0.0;
	double last = 0.0;

	form_curve_range ( one, first, last );

	if ( turn > 0.0 && ( at < first || at > last ) )
		at -= stock::floor ( ( at - first ) / turn ) * turn;

	if ( one.kind == form_curve_kind::CHAIN ) {

		at = stock::clamp ( at, first, last );

		int32_t from = stock::min ( static_cast < int32_t > ( at ), spline.poles.count ( ) - 2 );

		return form_add ( form_scaled ( spline.poles [ from ], 1.0 - ( at - from ) ), spline.poles [ from + 1 ], at - from );

	}

	form_basis basis;
	form_point made;
	double whole = 0.0;

	form_basis_at ( spline.knots, spline.degree, spline.poles.count ( ), at, basis );

	for ( int32_t i = 0; i <= spline.degree; i++ ) {

		double share = basis.value [ i ] * ( spline.weights.empty ( ) ? 1.0 : spline.weights [ basis.first + i ] );

		made = form_add ( made, spline.poles [ basis.first + i ], share );
		whole += share;

	}

	return whole != 0.0 ? form_scaled ( made, 1.0 / whole ) : made;

}

double models::form_curve_find ( const form_curve& one, const form_point& point ) {

	form_point local = form_local ( one.frame, point );

	if ( one.kind == form_curve_kind::LINE )
		return form_dot ( form_add ( point, one.frame.origin, -1.0 ), one.frame.along ) / ( one.wide != 0.0 ? one.wide : 1.0 );

	if ( one.kind == form_curve_kind::ELLIPSE )
		return stock::atan2 ( local.y / one.tall, local.x / one.wide );

	if ( one.kind == form_curve_kind::PARABOLA )
		return local.y / ( 2.0 * one.wide );

	if ( one.kind == form_curve_kind::HYPERBOLA ) {

		double rise = local.y / one.tall;

		return rise >= 0.0 ? stock::log ( rise + stock::sqrt ( rise * rise + 1.0 ) ) : -stock::log ( -rise + stock::sqrt ( rise * rise + 1.0 ) );

	}

	double first = 0.0;
	double last = 0.0;
	double best = 0.0;
	double nearest = 1.0e300;
	int32_t looks = stock::min ( one.spline.poles.count ( ) * 4, 4096 );

	form_curve_range ( one, first, last );

	for ( int32_t i = 0; i <= looks; i++ ) {

		double at = first + ( last - first ) * i / looks;
		double apart = form_apart ( form_curve_at ( one, at ), point );

		if ( apart < nearest ) {

			nearest = apart;
			best = at;

		}

	}

	double low = stock::max ( best - ( last - first ) / looks, first );
	double high = stock::min ( best + ( last - first ) / looks, last );

	for ( int32_t i = 0; i < FORM_SEARCH_STEPS * 2; i++ ) {

		double a = low + ( high - low ) * 0.381966011250105;
		double b = low + ( high - low ) * 0.618033988749895;

		if ( form_apart ( form_curve_at ( one, a ), point ) < form_apart ( form_curve_at ( one, b ), point ) )
			high = b;
		else
			low = a;

	}

	double found = ( low + high ) * 0.5;

	return form_apart ( form_curve_at ( one, found ), point ) < nearest ? found : best;

}

void models::form_curve_stops ( const form_curve& one, double first, double last, int32_t pieces, stock::list < double >& out ) {

	const stock::list < double >& knots = one.spline.knots;
	int32_t count = one.kind == form_curve_kind::SPLINE ? knots.count ( ) : 0;
	double low = 0.0;
	double high = 0.0;

	form_curve_range ( one, low, high );
	out.push ( first );

	for ( int32_t i = 0; i < count && first >= low && first <= high && last >= low && last <= high && out.count ( ) <= FORM_WALK_PIECES; i++ ) {

		double knot = knots [ last > first ? i : count - 1 - i ];

		if ( ( knot - out.back ( ) ) * ( last - first ) > 0.0 && ( last - knot ) * ( last - first ) > 0.0 )
			out.push ( knot );

	}

	if ( out.count ( ) == 1 || out.count ( ) > FORM_WALK_PIECES ) {

		out.resize ( 1 );

		for ( int32_t i = 1; i < pieces; i++ )
			out.push ( first + ( last - first ) * i / pieces );

	}

	out.push ( last );

}

void models::form_curve_walk ( const form_curve& one, double first, double last, double reach, stock::list < form_point >& out ) {

	stock::list < double > stops;
	int32_t pieces = 1;

	if ( one.kind == form_curve_kind::ELLIPSE )
		pieces = static_cast < int32_t > ( stock::clamp ( stock::ceil ( stock::abs ( last - first ) / FORM_TURN_STEP ), 1.0, 256.0 ) );
	else if ( one.kind == form_curve_kind::CHAIN )
		pieces = 0;
	else if ( one.kind == form_curve_kind::SPLINE )
		pieces = stock::clamp ( one.spline.poles.count ( ) - one.spline.degree, 2, FORM_WALK_PIECES );
	else if ( one.kind != form_curve_kind::LINE )
		pieces = 8;

	if ( one.kind == form_curve_kind::ELLIPSE )
		reach = stock::max ( reach, stock::max ( one.wide, one.tall ) * FORM_ROUND_SHARE );

	form_point a = form_curve_at ( one, first );

	out.push ( a );

	if ( one.kind == form_curve_kind::CHAIN ) {

		bool ahead = last > first;
		double at = ahead ? stock::floor ( first ) + 1.0 : stock::ceil ( first ) - 1.0;

		for ( int32_t i = 0; i < FORM_WALK_POINTS && ( ahead ? at < last : at > last ); i++, at += ahead ? 1.0 : -1.0 )
			out.push ( form_curve_at ( one, at ) );

		out.push ( form_curve_at ( one, last ) );

		return;

	}

	form_curve_stops ( one, first, last, pieces, stops );

	for ( int32_t i = 0; i + 1 < stops.count ( ); i++ ) {

		form_point b = form_curve_at ( one, stops [ i + 1 ] );

		if ( one.kind != form_curve_kind::LINE )
			form_curve_split ( one, stops [ i ], stops [ i + 1 ], a, b, reach, 0, out );

		out.push ( b );
		a = b;

	}

}

void models::form_curve_split ( const form_curve& one, double first, double last, const form_point& a, const form_point& b, double reach, int32_t depth, stock::list < form_point >& out ) {

	if ( depth >= FORM_WALK_DEPTH || out.count ( ) >= FORM_WALK_POINTS )
		return;

	double half = ( first + last ) * 0.5;
	form_point middle = form_curve_at ( one, half );
	double off = form_apart ( middle, form_scaled ( form_add ( a, b ), 0.5 ) );

	if ( one.kind == form_curve_kind::SPLINE ) {

		double shares [ 2 ] = { 0.25, 0.75 };

		for ( double share : shares )
			off = stock::max ( off, form_apart ( form_curve_at ( one, first + ( last - first ) * share ), form_add ( form_scaled ( a, 1.0 - share ), b, share ) ) );

	}

	if ( off <= reach )
		return;

	form_curve_split ( one, first, half, a, middle, reach, depth + 1, out );
	out.push ( middle );
	form_curve_split ( one, half, last, middle, b, reach, depth + 1, out );

}