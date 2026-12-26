#include "models/forms/trimming/trimming.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool models::form_knots_whole ( const stock::list < double >& given, int32_t from, int32_t count, int32_t order, int32_t poles, stock::list < double >& out ) {

	int64_t whole = static_cast < int64_t > ( poles ) + order;
	out.clear ( );
	if ( order < 2 || poles < order || from < 0 || count < 2 || count > given.count ( ) - from || ( count != whole && count != whole - 2 ) )
		return false;

	if ( count != whole )
		out.push ( given [ from ] );

	out.add ( given.data ( ) + from, count );
	if ( count != whole )
		out.push ( given [ from + count - 1 ] );

	return form_knots_fine ( out, order - 1, poles );

}

bool models::form_quilt_ready ( form_quilt& one, const stock::list < double >& points, const stock::list < double >& weights, stock::text& why ) {

	form_surface& surface = one.surface;
	int32_t wide = surface.counts [ 0 ];
	int32_t tall = surface.counts [ 1 ];
	surface.kind = form_surface_kind::SPLINE;
	if ( wide < 2 || tall < 2 || static_cast < int64_t > ( wide ) * tall * 3 != points.count ( ) ) {

		why = stock::text ( "it has another number of points than its rows need" );
		return false;

	}

	for ( int32_t side = 0; side < 2; side++ )
		if ( !form_knots_fine ( surface.knots [ side ], surface.degrees [ side ], surface.counts [ side ] ) ) {

			why = stock::text ( "it has knots that do not fit its points" );
			return false;

		}

	bool weighted = !weights.empty ( ) && weights.count ( ) == wide * tall;
	surface.poles.reserve ( wide * tall );
	for ( int32_t u = 0; u < wide; u++ )
		for ( int32_t v = 0; v < tall; v++ ) {

			int32_t at = v * wide + u;
			surface.poles.push ( { points [ at * 3 ], points [ at * 3 + 1 ], points [ at * 3 + 2 ] } );
			if ( weighted )
				surface.weights.push ( weights [ at ] );

		}

	if ( !form_surface_ready ( surface ) ) {

		why = stock::text ( "it has points or weights that cannot be used" );
		return false;

	}

	bool narrower = false;
	for ( int32_t side = 0; side < 2; side++ ) {

		double low = stock::max ( one.lows [ side ], surface.lows [ side ] );
		double high = stock::min ( one.highs [ side ], surface.highs [ side ] );
		if ( !one.narrowed [ side ] || !( high > low ) || ( low == surface.lows [ side ] && high == surface.highs [ side ] ) )
			continue;

		surface.lows [ side ] = low;
		surface.highs [ side ] = high;
		narrower = true;

	}

	if ( narrower ) {

		surface.looks.clear ( );
		surface.turns [ 0 ] = 0.0;
		surface.turns [ 1 ] = 0.0;
		form_surface_ends ( surface );

	}

	return true;

}

bool models::form_quilt_curve ( const form_quilt& one, const form_curve& curve, double low, double high, double fine, stock::list < form_spot >& loop ) {

	const form_surface& surface = one.surface;
	stock::list < form_point > walked;
	double first = 0.0;
	double last = 0.0;
	double reach = FORM_PATCH_TRIM_REACH;
	form_spot least = { 1.0e300, 1.0e300 };
	form_spot most = { -1.0e300, -1.0e300 };
	if ( !form_curve_fine ( curve ) )
		return false;

	for ( const form_point& pole : curve.spline.poles ) {

		least = { stock::min ( least.u, pole.x ), stock::min ( least.v, pole.y ) };
		most = { stock::max ( most.u, pole.x ), stock::max ( most.v, pole.y ) };

	}

	if ( fine > 0.0 )
		reach = stock::clamp ( stock::max ( most.u - least.u, most.v - least.v ) * fine, reach * 1.0e-3, reach );

	form_curve_range ( curve, first, last );
	if ( high > low ) {

		first = stock::clamp ( low, first, last );
		last = stock::clamp ( high, first, last );

	}

	form_curve_walk ( curve, first, last, reach, walked );
	for ( const form_point& at : walked ) {

		form_spot spot;
		if ( !form_finite ( at ) )
			return false;

		spot.u = surface.lows [ 0 ] + ( surface.turns [ 0 ] > 0.0 ? at.x : stock::clamp ( at.x, 0.0, 1.0 ) ) * ( surface.highs [ 0 ] - surface.lows [ 0 ] );
		spot.v = surface.lows [ 1 ] + ( surface.turns [ 1 ] > 0.0 ? at.y : stock::clamp ( at.y, 0.0, 1.0 ) ) * ( surface.highs [ 1 ] - surface.lows [ 1 ] );
		if ( loop.empty ( ) || loop.back ( ).u != spot.u || loop.back ( ).v != spot.v )
			loop.push ( spot );

	}

	return true;

}

bool models::form_quilt_trim ( form_quilt& one, const form_trims& trims, stock::text& why ) {

	const form_surface& surface = one.surface;
	int32_t curve = 0;
	int32_t knot = 0;
	int32_t spot = 0;
	int32_t total = 0;
	why = stock::text ( "its trims do not fit the numbers they are made of" );
	if ( trims.loops.count ( ) > FORM_PATCH_LOOPS_MOST || trims.counts.count ( ) > FORM_PATCH_CURVES_MOST ) {

		why = stock::text ( "it has more trims than Lathe takes" );
		return false;

	}

	for ( int32_t curves : trims.loops ) {

		stock::list < form_spot > loop;
		if ( curves < 0 || curves > trims.counts.count ( ) - curve )
			return false;

		for ( int32_t end = curve + curves; curve < end; curve++ ) {

			form_curve made;
			int32_t count = trims.counts [ curve ];
			int32_t order = curve < trims.orders.count ( ) ? trims.orders [ curve ] : 0;
			if ( count < 2 || count > trims.spots.count ( ) / 3 - spot || order < 2 || order > count || count + order > trims.knots.count ( ) - knot )
				return false;

			made.kind = form_curve_kind::SPLINE;
			made.spline.degree = order - 1;
			if ( !form_knots_whole ( trims.knots, knot, count + order, order, count, made.spline.knots ) )
				return false;

			for ( int32_t i = spot; i < spot + count; i++ ) {

				double weight = trims.spots [ i * 3 + 2 ];
				if ( !( weight > 1.0e-12 ) )
					return false;

				made.spline.weights.push ( weight );
				made.spline.poles.push ( { ( trims.spots [ i * 3 ] / weight - surface.lows [ 0 ] ) / ( surface.highs [ 0 ] - surface.lows [ 0 ] ), ( trims.spots [ i * 3 + 1 ] / weight - surface.lows [ 1 ] ) / ( surface.highs [ 1 ] - surface.lows [ 1 ] ), 0.0 } );

			}

			bool ranged = curve < trims.lows.count ( ) && curve < trims.highs.count ( );
			if ( !form_quilt_curve ( one, made, ranged ? trims.lows [ curve ] : 0.0, ranged ? trims.highs [ curve ] : 0.0, trims.loops.count ( ) <= FORM_PATCH_FINE_LOOPS ? FORM_PATCH_TRIM_SHARE : 0.0, loop ) )
				return false;

			if ( total + loop.count ( ) > FORM_PATCH_SPOTS_MOST ) {

				why = stock::text ( "it has finer trims than Lathe takes" );
				return false;

			}

			knot += count + order;
			spot += count;

		}

		while ( loop.count ( ) > 1 && loop.back ( ).u == loop [ 0 ].u && loop.back ( ).v == loop [ 0 ].v )
			loop.pop ( );

		form_loop_settle ( surface, loop );
		total += loop.count ( );
		if ( loop.count ( ) >= 3 && form_ring_area ( loop ) != 0.0 )
			one.loops.push ( stock::move ( loop ) );

	}

	why = stock::text ( );
	return true;

}

void models::form_loop_settle ( const form_surface& surface, stock::list < form_spot >& loop ) {

	for ( int32_t side = 0; side < 2; side++ ) {

		double low = 1.0e300;
		double high = -1.0e300;
		double turn = surface.turns [ side ];
		for ( const form_spot& spot : loop ) {

			low = stock::min ( low, side == 0 ? spot.u : spot.v );
			high = stock::max ( high, side == 0 ? spot.u : spot.v );

		}

		double by = turn > 0.0 && !loop.empty ( ) ? stock::floor ( ( ( low + high ) * 0.5 - surface.lows [ side ] ) / turn ) * turn : 0.0;
		for ( form_spot& spot : loop )
			( side == 0 ? spot.u : spot.v ) -= by;

	}

}

bool models::form_loop_inside ( const stock::list < form_spot >& inner, const stock::list < form_spot >& outer ) {

	int32_t held = 0;
	int32_t votes = stock::min ( inner.count ( ), FORM_PATCH_VOTES );
	for ( int32_t i = 0; i < votes; i++ ) {

		int32_t at = static_cast < int32_t > ( static_cast < int64_t > ( i ) * inner.count ( ) / votes );
		const form_spot& a = inner [ at ];
		const form_spot& b = inner [ ( at + 1 ) % inner.count ( ) ];
		held += form_ring_holds ( outer, { ( a.u + b.u ) * 0.5, ( a.v + b.v ) * 0.5 } ) ? 1 : 0;

	}

	return held * 2 > votes;

}

bool models::form_quilt_mesh ( const form_quilt& one, form_mesh& out, stock::text& why ) {

	stock::list < int32_t > depths;
	stock::list < double > areas;
	int32_t count = one.loops.count ( );
	out = form_mesh ( );
	if ( count == 0 ) {

		if ( form_quilt_piece ( one, stock::list < int32_t > ( ), out ) )
			return true;

		why = stock::text ( "it cannot be cut into faces" );
		return false;

	}

	for ( const stock::list < form_spot >& loop : one.loops )
		areas.push ( stock::abs ( form_ring_area ( loop ) ) );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t depth = 0;
		for ( int32_t k = 0; k < count; k++ )
			depth += k != i && ( areas [ k ] > areas [ i ] || ( areas [ k ] == areas [ i ] && k < i ) ) && form_loop_inside ( one.loops [ i ], one.loops [ k ] ) ? 1 : 0;

		depths.push ( depth );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		stock::list < int32_t > group;
		if ( depths [ i ] % 2 != 0 )
			continue;

		group.push ( i );
		for ( int32_t k = 0; k < count; k++ )
			if ( depths [ k ] == depths [ i ] + 1 && areas [ k ] <= areas [ i ] && form_loop_inside ( one.loops [ k ], one.loops [ i ] ) )
				group.push ( k );

		if ( !form_quilt_piece ( one, group, out ) ) {

			why = stock::text ( "its trims cross each other" );
			return false;

		}

	}

	if ( !out.triangles.empty ( ) )
		return true;

	why = stock::text ( "its trims leave nothing of it" );
	return false;

}

bool models::form_quilt_piece ( const form_quilt& one, const stock::list < int32_t >& loops, form_mesh& out ) {

	form_facing state;
	form_touch middle;
	int32_t base = out.corners.count ( );
	const form_surface& surface = one.surface;
	state.surface = &surface;
	state.reach = surface.size * FORM_PATCH_REACH;
	for ( int32_t side = 0; side < 2; side++ )
		for ( int32_t i = surface.degrees [ side ]; i <= surface.counts [ side ]; i++ ) {

			double knot = surface.knots [ side ] [ i ];
			if ( knot > surface.lows [ side ] && knot < surface.highs [ side ] && ( state.cuts [ side ].empty ( ) || knot > state.cuts [ side ].back ( ) ) )
				state.cuts [ side ].push ( knot );

		}

	if ( loops.empty ( ) ) {

		stock::list < form_spot > whole;
		whole.push ( { surface.lows [ 0 ], surface.lows [ 1 ] } );
		whole.push ( { surface.highs [ 0 ], surface.lows [ 1 ] } );
		whole.push ( { surface.highs [ 0 ], surface.highs [ 1 ] } );
		whole.push ( { surface.lows [ 0 ], surface.highs [ 1 ] } );
		state.rings.push ( form_ring ( ) );
		form_quilt_ring ( state, whole, true, state.rings [ 0 ] );

	}

	for ( int32_t i = 0; i < loops.count ( ); i++ ) {

		form_ring made;
		const stock::list < form_spot >& loop = one.loops [ loops [ i ] ];
		form_quilt_ring ( state, loop, ( form_ring_area ( loop ) > 0.0 ) == ( i == 0 ), made );
		state.rings.push ( stock::move ( made ) );

	}

	form_surface_at ( surface, { ( surface.lows [ 0 ] + surface.highs [ 0 ] ) * 0.5, ( surface.lows [ 1 ] + surface.highs [ 1 ] ) * 0.5 }, middle );
	state.scales [ 0 ] = stock::max ( form_length ( middle.along ), 1.0e-9 );
	state.scales [ 1 ] = stock::max ( form_length ( middle.across ), 1.0e-9 );
	if ( !form_rings_bridge ( state ) )
		return false;

	form_ears ( state );
	form_edges_measure ( state );
	form_bends ( state );
	if ( !form_refine ( state ) )
		return false;

	out.corners.add ( state.made.corners.data ( ), state.made.corners.count ( ) );
	for ( int32_t i = 0; i + 2 < state.made.triangles.count ( ); i += 3 ) {

		const int32_t own [ 3 ] = { state.made.triangles [ i ], state.made.triangles [ i + 1 ], state.made.triangles [ i + 2 ] };
		bool flat = false;
		for ( int32_t k = 0; k < 3; k++ )
			flat = flat || form_apart ( state.made.corners [ own [ k ] ].point, state.made.corners [ own [ ( k + 1 ) % 3 ] ].point ) <= surface.size * 1.0e-9;

		for ( int32_t k = 0; k < 3 && !flat; k++ )
			out.triangles.push ( base + own [ k ] );

	}

	return true;

}

void models::form_quilt_ring ( const form_facing& state, const stock::list < form_spot >& loop, bool ahead, form_ring& out ) {

	int32_t count = loop.count ( );
	form_touch from;
	form_touch to;
	form_surface_at ( *state.surface, loop [ ahead ? 0 : count - 1 ], from );
	for ( int32_t i = 0; i < count; i++ ) {

		form_spot a = loop [ ahead ? i : count - 1 - i ];
		form_spot b = loop [ ahead ? ( i + 1 ) % count : ( count * 2 - 2 - i ) % count ];
		int32_t pieces = stock::max ( form_cuts_between ( state.cuts [ 0 ], a.u, b.u ), form_cuts_between ( state.cuts [ 1 ], a.v, b.v ) ) + 1;
		pieces = stock::min ( pieces, FORM_PATCH_PIECES_MOST );
		for ( int32_t k = 0; k < pieces; k++ ) {

			form_spot start = { a.u + ( b.u - a.u ) * k / pieces, a.v + ( b.v - a.v ) * k / pieces };
			form_spot end = b;
			if ( k + 1 < pieces )
				end = { a.u + ( b.u - a.u ) * ( k + 1 ) / pieces, a.v + ( b.v - a.v ) * ( k + 1 ) / pieces };

			form_surface_at ( *state.surface, end, to );
			out.spots.push ( start );
			out.points.push ( from.point );
			form_quilt_edge ( state, start, from.point, end, to.point, FORM_PATCH_DEPTH, out );
			from = to;

		}

	}

}

double models::form_line_apart ( const form_point& point, const form_point& a, const form_point& b ) {

	form_point along = form_add ( b, a, -1.0 );
	double long_one = form_dot ( along, along );
	double share = long_one > 0.0 ? stock::clamp ( form_dot ( form_add ( point, a, -1.0 ), along ) / long_one, 0.0, 1.0 ) : 0.0;
	return form_apart ( point, form_add ( a, along, share ) );

}

void models::form_quilt_edge ( const form_facing& state, const form_spot& a, const form_point& from, const form_spot& b, const form_point& to, int32_t depth, form_ring& out ) {

	form_touch touches [ 3 ];
	double worst = 0.0;
	form_spot half = { ( a.u + b.u ) * 0.5, ( a.v + b.v ) * 0.5 };
	if ( depth == 0 || out.spots.count ( ) >= FORM_PATCH_SPOTS_MOST )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		double share = ( i + 1 ) * 0.25;
		form_surface_at ( *state.surface, { a.u + ( b.u - a.u ) * share, a.v + ( b.v - a.v ) * share }, touches [ i ] );
		worst = stock::max ( worst, form_line_apart ( touches [ i ].point, from, to ) );

	}

	if ( !( worst > state.reach ) )
		return;

	form_quilt_edge ( state, a, from, half, touches [ 1 ].point, depth - 1, out );
	out.spots.push ( half );
	out.points.push ( touches [ 1 ].point );
	form_quilt_edge ( state, half, touches [ 1 ].point, b, to, depth - 1, out );

}

bool models::form_quilt_spread ( const form_quilt& one, const stock::list < double >& values, int32_t width, const form_spot& at, double* out ) {

	const form_surface& surface = one.surface;
	int32_t wide = surface.counts [ 0 ];
	int32_t tall = surface.counts [ 1 ];
	double whole = 0.0;
	for ( int32_t k = 0; k < width; k++ )
		out [ k ] = 0.0;

	if ( values.count ( ) == width * 4 && wide * tall != 4 ) {

		double u = ( at.u - surface.lows [ 0 ] ) / ( surface.highs [ 0 ] - surface.lows [ 0 ] );
		double v = ( at.v - surface.lows [ 1 ] ) / ( surface.highs [ 1 ] - surface.lows [ 1 ] );
		for ( int32_t i = 0; i < 4; i++ )
			for ( int32_t k = 0; k < width; k++ )
				out [ k ] += values [ i * width + k ] * ( i & 1 ? u : 1.0 - u ) * ( i & 2 ? v : 1.0 - v );

		return true;

	}

	if ( values.count ( ) != static_cast < int64_t > ( wide ) * tall * width )
		return false;

	form_basis along;
	form_basis across;
	form_basis_at ( surface.knots [ 0 ], surface.degrees [ 0 ], wide, at.u, along );
	form_basis_at ( surface.knots [ 1 ], surface.degrees [ 1 ], tall, at.v, across );
	for ( int32_t i = 0; i <= surface.degrees [ 0 ]; i++ )
		for ( int32_t j = 0; j <= surface.degrees [ 1 ]; j++ ) {

			int32_t u = along.first + i;
			int32_t v = across.first + j;
			double share = along.value [ i ] * across.value [ j ] * ( surface.weights.empty ( ) ? 1.0 : surface.weights [ u * tall + v ] );
			whole += share;
			for ( int32_t k = 0; k < width; k++ )
				out [ k ] += share * values [ ( v * wide + u ) * width + k ];

		}

	for ( int32_t k = 0; k < width && whole != 0.0; k++ )
		out [ k ] /= whole;

	return true;

}