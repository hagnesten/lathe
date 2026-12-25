#include "models/forms/facing/facing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool models::form_face ( const form_surface& surface, stock::list < form_ring >& rings, bool turned, int32_t led, double reach, form_mesh& out ) {

	form_facing state;
	form_surface ball;
	form_touch touch;

	state.surface = &surface;
	state.led = led;
	state.reach = surface.kind == form_surface_kind::PLANE || surface.kind == form_surface_kind::DRAWN ? reach : stock::max ( reach, ( surface.kind == form_surface_kind::SPLINE || surface.kind == form_surface_kind::SPUN ? surface.size : surface.wide ) * FORM_ROUND_SHARE );

	for ( form_ring& one : rings )
		if ( one.points.count ( ) >= 3 )
			state.rings.push ( one );

	for ( form_ring& one : state.rings )
		if ( !form_ring_spread ( state, one ) )
			return form_face_flat ( rings, out );

	if ( surface.kind == form_surface_kind::SPHERE && led != 0 )
		form_ball_turn ( state, rings, ball );

	if ( state.rings.empty ( ) ) {

		if ( !form_rings_whole ( state ) )
			return false;

	} else {

		form_spot middle = state.rings [ 0 ].spots [ 0 ];

		form_surface_at ( *state.surface, middle, touch );
		state.scales [ 0 ] = stock::max ( form_length ( touch.along ), 1.0e-9 );
		state.scales [ 1 ] = stock::max ( form_length ( touch.across ), 1.0e-9 );

		if ( !form_rings_join ( state, 0 ) || !form_rings_join ( state, 1 ) )
			return form_face_flat ( rings, out );

	}

	if ( !form_rings_place ( state ) || !form_rings_bridge ( state ) )
		return form_face_flat ( rings, out );

	form_ears ( state );
	form_edges_measure ( state );
	form_bends ( state );

	if ( surface.kind != form_surface_kind::PLANE && !form_refine ( state ) )
		return false;

	if ( turned ) {

		for ( form_corner& one : state.made.corners )
			one.normal = form_scaled ( one.normal, -1.0 );

		for ( int32_t i = 0; i + 2 < state.made.triangles.count ( ); i += 3 )
			stock::swap ( state.made.triangles [ i + 1 ], state.made.triangles [ i + 2 ] );

	}

	out = stock::move ( state.made );

	return !out.triangles.empty ( );

}

bool models::form_face_flat ( const stock::list < form_ring >& rings, form_mesh& out ) {

	form_facing state;
	form_surface plane;
	form_point facing;
	int32_t widest = -1;
	double most = 0.0;

	for ( int32_t k = 0; k < rings.count ( ); k++ ) {

		const stock::list < form_point >& points = rings [ k ].points;
		form_point sum;

		for ( int32_t i = 0; i < points.count ( ); i++ )
			sum = form_add ( sum, form_cross ( form_add ( points [ i ], points [ 0 ], -1.0 ), form_add ( points [ ( i + 1 ) % points.count ( ) ], points [ 0 ], -1.0 ) ) );

		if ( form_length ( sum ) > most ) {

			most = form_length ( sum );
			facing = sum;
			widest = k;

		}

	}

	if ( widest < 0 )
		return false;

	plane.frame = form_axes ( rings [ widest ].points [ 0 ], facing, form_side_of ( form_unit ( facing ) ) );
	state.surface = &plane;

	for ( const form_ring& one : rings )
		if ( one.points.count ( ) >= 3 ) {

			state.rings.push ( one );
			form_ring_spread ( state, state.rings [ state.rings.count ( ) - 1 ] );

		}

	if ( !form_rings_place ( state ) || !form_rings_bridge ( state ) )
		return false;

	form_ears ( state );
	out = stock::move ( state.made );

	return !out.triangles.empty ( );

}

bool models::form_rings_thin ( const stock::list < form_ring >& rings ) {

	for ( const form_ring& ring : rings ) {

		form_point sum;
		double longest = 0.0;

		for ( int32_t i = 0; i < ring.points.count ( ); i++ ) {

			sum = form_add ( sum, form_cross ( form_add ( ring.points [ i ], ring.points [ 0 ], -1.0 ), form_add ( ring.points [ ( i + 1 ) % ring.points.count ( ) ], ring.points [ 0 ], -1.0 ) ) );
			longest = stock::max ( longest, form_apart ( ring.points [ i ], ring.points [ 0 ] ) );

		}

		if ( form_length ( sum ) > longest * longest * FORM_THIN_SHARE )
			return false;

	}

	return true;

}

double models::form_cross_spots ( const form_spot& a, const form_spot& b, const form_spot& c ) {

	return ( b.u - a.u ) * ( c.v - a.v ) - ( b.v - a.v ) * ( c.u - a.u );

}

double models::form_ring_area ( const stock::list < form_spot >& spots ) {

	double sum = 0.0;

	for ( int32_t i = 1; i + 1 < spots.count ( ); i++ )
		sum += form_cross_spots ( spots [ 0 ], spots [ i ], spots [ i + 1 ] );

	return sum * 0.5;

}

bool models::form_ring_holds ( const stock::list < form_spot >& spots, const form_spot& at ) {

	bool inside = false;

	for ( int32_t i = 0, j = spots.count ( ) - 1; i < spots.count ( ); j = i++ )
		if ( ( spots [ i ].v > at.v ) != ( spots [ j ].v > at.v ) && at.u < ( spots [ j ].u - spots [ i ].u ) * ( at.v - spots [ i ].v ) / ( spots [ j ].v - spots [ i ].v ) + spots [ i ].u )
			inside = !inside;

	return inside;

}

bool models::form_ring_meets ( const stock::list < form_spot >& spots, const form_spot& a, const form_spot& b ) {

	for ( int32_t i = 0, j = spots.count ( ) - 1; i < spots.count ( ); j = i++ ) {

		const form_spot& c = spots [ j ];
		const form_spot& d = spots [ i ];

		if ( ( form_cross_spots ( a, b, c ) > 0.0 ) != ( form_cross_spots ( a, b, d ) > 0.0 ) && ( form_cross_spots ( c, d, a ) > 0.0 ) != ( form_cross_spots ( c, d, b ) > 0.0 ) )
			return true;

	}

	return false;

}

bool models::form_ring_spread ( form_facing& state, form_ring& ring ) {

	const form_surface& surface = *state.surface;
	stock::list < form_point > points;
	stock::list < form_spot > spots;
	stock::list < int32_t > pinches;
	form_spot near;
	bool any = false;

	for ( int32_t i = 0; i < ring.points.count ( ); i++ )
		if ( i == 0 || form_apart ( ring.points [ i ], ring.points [ i - 1 ] ) > 0.0 )
			points.push ( ring.points [ i ] );

	while ( points.count ( ) > 1 && form_apart ( points [ points.count ( ) - 1 ], points [ 0 ] ) == 0.0 )
		points.pop ( );

	if ( points.count ( ) < 3 || points.count ( ) > FORM_RING_MOST )
		return false;

	for ( const form_point& point : points ) {

		form_spot at = form_surface_find ( surface, point, any ? &near : nullptr );
		int32_t side = -1;

		if ( !( stock::abs ( at.u ) < 1.0e30 ) || !( stock::abs ( at.v ) < 1.0e30 ) )
			return false;

		if ( !form_surface_pinch ( surface, point, at, state.reach * 0.01, side ) ) {

			side = -1;
			near = at;
			any = true;

		}

		spots.push ( at );
		pinches.push ( side );

	}

	if ( !any )
		return false;

	int32_t start = 0;

	while ( pinches [ start ] >= 0 )
		start++;

	int32_t count = points.count ( );
	int32_t leap = -1;
	int32_t across = 0;

	ring.points.clear ( );
	ring.spots.clear ( );
	near = spots [ start ];

	for ( int32_t i = 0; i <= count; i++ ) {

		int32_t at = ( start + i ) % count;
		form_spot spot = spots [ at ];

		if ( pinches [ at ] >= 0 ) {

			int32_t way = pinches [ at ] / 2;
			double end = pinches [ at ] & 1 ? surface.highs [ way ] : surface.lows [ way ];
			int32_t next = at;

			while ( pinches [ next ] >= 0 )
				next = ( next + 1 ) % count;

			form_spot after = spots [ next ];

			after.u = form_near_turn ( after.u, near.u, surface.turns [ 0 ] );
			after.v = form_near_turn ( after.v, near.v, surface.turns [ 1 ] );
			( way == 0 ? near.u : near.v ) = end;
			( way == 0 ? after.u : after.v ) = end;
			ring.points.push ( points [ at ] );
			ring.spots.push ( near );
			leap = ring.spots.count ( );
			across = 1 - way;
			ring.points.push ( points [ at ] );
			ring.spots.push ( after );
			near = after;

			continue;

		}

		spot.u = form_near_turn ( spot.u, near.u, surface.turns [ 0 ] );
		spot.v = form_near_turn ( spot.v, near.v, surface.turns [ 1 ] );
		near = spot;

		if ( i < count ) {

			ring.points.push ( points [ at ] );
			ring.spots.push ( spot );

			continue;

		}

		ring.turned [ 0 ] = surface.turns [ 0 ] > 0.0 ? stock::floor ( ( spot.u - ring.spots [ 0 ].u ) / surface.turns [ 0 ] + 0.5 ) : 0.0;
		ring.turned [ 1 ] = surface.turns [ 1 ] > 0.0 ? stock::floor ( ( spot.v - ring.spots [ 0 ].v ) / surface.turns [ 1 ] + 0.5 ) : 0.0;

	}

	if ( leap >= 0 && ring.turned [ across ] != 0.0 ) {

		for ( int32_t i = leap; i < ring.spots.count ( ); i++ )
			( across == 0 ? ring.spots [ i ].u : ring.spots [ i ].v ) -= ring.turned [ across ] * surface.turns [ across ];

		ring.turned [ across ] = 0.0;

	}

	return true;

}

void models::form_ring_shift ( form_ring& ring, int32_t side, double by ) {

	for ( form_spot& spot : ring.spots )
		( side == 0 ? spot.u : spot.v ) += by;

}

void models::form_ring_turn_back ( form_ring& ring ) {

	for ( int32_t i = 0, j = ring.spots.count ( ) - 1; i < j; i++, j-- ) {

		stock::swap ( ring.spots [ i ], ring.spots [ j ] );
		stock::swap ( ring.points [ i ], ring.points [ j ] );

	}

	ring.turned [ 0 ] = -ring.turned [ 0 ];
	ring.turned [ 1 ] = -ring.turned [ 1 ];

}

void models::form_ring_start ( form_ring& ring, int32_t from ) {

	stock::list < form_point > points;
	stock::list < form_spot > spots;
	int32_t count = ring.spots.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		points.push ( ring.points [ ( from + i ) % count ] );
		spots.push ( ring.spots [ ( from + i ) % count ] );

	}

	ring.points = stock::move ( points );
	ring.spots = stock::move ( spots );

}

void models::form_seam ( form_facing& state, const form_spot& a, const form_spot& b, form_ring& out ) {

	int32_t steps = 1;

	for ( ; steps < FORM_SEAM_STEPS; steps *= 2 ) {

		double worst = 0.0;

		for ( int32_t i = 0; i < steps; i++ ) {

			form_touch touches [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				double share = ( i + k * 0.5 ) / steps;

				form_surface_at ( *state.surface, { a.u + ( b.u - a.u ) * share, a.v + ( b.v - a.v ) * share }, touches [ k ] );

			}

			worst = stock::max ( worst, form_apart ( touches [ 1 ].point, form_scaled ( form_add ( touches [ 0 ].point, touches [ 2 ].point ), 0.5 ) ) );

		}

		if ( worst <= state.reach )
			break;

	}

	for ( int32_t i = 1; i < steps; i++ ) {

		form_spot at = { a.u + ( b.u - a.u ) * i / steps, a.v + ( b.v - a.v ) * i / steps };
		form_touch touch;

		form_surface_at ( *state.surface, at, touch );
		out.spots.push ( at );
		out.points.push ( touch.point );

	}

}

bool models::form_rings_whole ( form_facing& state ) {

	const form_surface& surface = *state.surface;

	if ( !surface.bounded [ 0 ] || !surface.bounded [ 1 ] )
		return false;

	form_ring ring;
	form_spot corners [ 4 ] = { { surface.lows [ 0 ], surface.lows [ 1 ] }, { surface.highs [ 0 ], surface.lows [ 1 ] }, { surface.highs [ 0 ], surface.highs [ 1 ] }, { surface.lows [ 0 ], surface.highs [ 1 ] } };

	for ( int32_t i = 0; i < 4; i++ ) {

		form_touch touch;

		form_surface_at ( surface, corners [ i ], touch );
		ring.spots.push ( corners [ i ] );
		ring.points.push ( touch.point );
		form_seam ( state, corners [ i ], corners [ ( i + 1 ) % 4 ], ring );

	}

	form_touch middle;

	form_surface_at ( surface, { ( surface.lows [ 0 ] + surface.highs [ 0 ] ) * 0.5, ( surface.lows [ 1 ] + surface.highs [ 1 ] ) * 0.5 }, middle );
	state.scales [ 0 ] = stock::max ( form_length ( middle.along ), 1.0e-9 );
	state.scales [ 1 ] = stock::max ( form_length ( middle.across ), 1.0e-9 );
	state.rings.push ( stock::move ( ring ) );

	return true;

}

bool models::form_ring_through ( const form_facing& state, const form_ring& ring ) {

	bool low = false;
	bool high = false;

	for ( const form_spot& spot : ring.spots ) {

		low = low || spot.v == state.surface->lows [ 1 ];
		high = high || spot.v == state.surface->highs [ 1 ];

	}

	return low && high;

}

void models::form_ball_turn ( form_facing& state, const stock::list < form_ring >& given, form_surface& ball ) {

	form_point up;
	bool wrong = false;
	bool around = false;
	double most = 0.0;
	double area = 0.0;

	for ( const form_ring& ring : state.rings ) {

		double own = form_ring_area ( ring.spots );

		wrong = wrong || form_ring_through ( state, ring );
		around = around || ring.turned [ 0 ] != 0.0;

		if ( stock::abs ( own ) > stock::abs ( area ) )
			area = own;

	}

	if ( !wrong && ( around || area * state.led > 0.0 ) )
		return;

	for ( const form_ring& ring : given ) {

		form_point sum;

		for ( int32_t i = 0; i < ring.points.count ( ); i++ )
			sum = form_add ( sum, form_cross ( form_add ( ring.points [ i ], ring.points [ 0 ], -1.0 ), form_add ( ring.points [ ( i + 1 ) % ring.points.count ( ) ], ring.points [ 0 ], -1.0 ) ) );

		if ( form_length ( sum ) > most ) {

			most = form_length ( sum );
			up = form_scaled ( sum, state.led );

		}

	}

	if ( most <= state.reach * state.reach )
		return;

	stock::list < form_ring > before = state.rings;
	const form_surface* old = state.surface;
	bool fine = true;

	ball = *old;
	ball.frame = form_axes ( old->frame.origin, up, form_side_of ( form_unit ( up ) ) );
	state.surface = &ball;
	state.rings.clear ( );

	for ( const form_ring& ring : given )
		if ( ring.points.count ( ) >= 3 ) {

			state.rings.push ( ring );
			fine = form_ring_spread ( state, state.rings [ state.rings.count ( ) - 1 ] ) && fine;

		}

	around = false;

	for ( const form_ring& ring : state.rings )
		around = around || ring.turned [ 0 ] != 0.0;

	if ( fine && around )
		return;

	state.surface = old;
	state.rings = stock::move ( before );

}

bool models::form_seam_crosses ( const form_ring& ring, int32_t side, double turn, const form_spot& a, const form_spot& b ) {

	int32_t count = ring.spots.count ( );
	double near = stock::max ( stock::abs ( a.u - b.u ), stock::abs ( a.v - b.v ) ) * 1.0e-9;
	form_spot wrapped = ring.spots [ 0 ];

	( side == 0 ? wrapped.u : wrapped.v ) = form_near_turn ( side == 0 ? wrapped.u : wrapped.v, side == 0 ? ring.spots [ count - 1 ].u : ring.spots [ count - 1 ].v, turn );

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t k = -2; k <= 2; k++ ) {

			form_spot c = ring.spots [ i ];
			form_spot d = i + 1 < count ? ring.spots [ i + 1 ] : wrapped;
			bool met = false;

			( side == 0 ? c.u : c.v ) += k * turn;
			( side == 0 ? d.u : d.v ) += k * turn;

			const form_spot* ends [ 2 ] = { &a, &b };
			const form_spot* others [ 2 ] = { &c, &d };

			for ( const form_spot* end : ends )
				for ( const form_spot* other : others )
					met = met || ( stock::abs ( end->u - other->u ) <= near && stock::abs ( end->v - other->v ) <= near );

			if ( !met && ( form_cross_spots ( a, b, c ) > 0.0 ) != ( form_cross_spots ( a, b, d ) > 0.0 ) && ( form_cross_spots ( c, d, a ) > 0.0 ) != ( form_cross_spots ( c, d, b ) > 0.0 ) )
				return true;

		}

	return false;

}

void models::form_band_pick ( const form_facing& state, int32_t side, const form_ring& first, bool raised, form_ring& second ) {

	int32_t other = 1 - side;
	double turn = state.surface->turns [ other ];
	double from = 0.0;
	double to = 0.0;

	for ( const form_spot& spot : first.spots )
		from += ( other == 0 ? spot.u : spot.v ) / first.spots.count ( );

	for ( const form_spot& spot : second.spots )
		to += ( other == 0 ? spot.u : spot.v ) / second.spots.count ( );

	double apart = ( to - from ) / turn;

	apart -= stock::floor ( apart );

	if ( apart < 1.0e-6 || apart > 1.0 - 1.0e-6 )
		return;

	form_ring_shift ( second, other, from + ( raised ? apart : apart - 1.0 ) * turn - to );

}

bool models::form_rings_join ( form_facing& state, int32_t side ) {

	const form_surface& surface = *state.surface;
	stock::list < int32_t > turning;

	for ( int32_t i = 0; i < state.rings.count ( ); i++ ) {

		if ( stock::abs ( state.rings [ i ].turned [ side ] ) > 1.0 )
			return false;

		if ( state.rings [ i ].turned [ side ] != 0.0 )
			turning.push ( i );

	}

	if ( turning.empty ( ) )
		return true;

	if ( turning.count ( ) > 2 )
		return false;

	form_ring first = state.rings [ turning [ 0 ] ];
	form_ring second;
	double turn = surface.turns [ side ];
	int32_t other = 1 - side;
	bool pole = turning.count ( ) == 1;
	double end = 0.0;
	bool raised = ( ( first.turned [ side ] > 0.0 ) == ( side == 0 ) ) == ( state.led > 0 );

	if ( first.turned [ side ] < 0.0 && !pole )
		form_ring_turn_back ( first );

	if ( pole ) {

		bool low = surface.pinched [ other * 2 ];
		bool high = surface.pinched [ other * 2 + 1 ];
		bool ahead = ( ( first.turned [ side ] > 0.0 ) == ( side == 0 ) ) == ( state.led >= 0 );

		if ( low && high )
			low = !ahead;
		else if ( !low && !high )
			return false;

		end = low ? surface.lows [ other ] : surface.highs [ other ];

	} else {

		second = state.rings [ turning [ 1 ] ];

		if ( state.led != 0 && surface.turns [ other ] > 0.0 && second.turned [ side ] == -state.rings [ turning [ 0 ] ].turned [ side ] )
			form_band_pick ( state, side, first, raised, second );

		if ( second.turned [ side ] > 0.0 )
			form_ring_turn_back ( second );

	}

	int32_t count = first.spots.count ( );
	form_ring joined;

	for ( int32_t from = 0; from < count; from++ ) {

		form_ring lead = first;

		form_ring_start ( lead, from );

		for ( int32_t i = 1; i < count; i++ )
			( side == 0 ? lead.spots [ i ].u : lead.spots [ i ].v ) = form_near_turn ( side == 0 ? lead.spots [ i ].u : lead.spots [ i ].v, side == 0 ? lead.spots [ i - 1 ].u : lead.spots [ i - 1 ].v, turn );

		form_spot begin = lead.spots [ 0 ];
		form_spot finish = begin;
		form_spot across;
		form_ring back;

		( side == 0 ? finish.u : finish.v ) += turn * first.turned [ side ] * ( pole ? 1.0 : first.turned [ side ] > 0.0 ? 1.0 : -1.0 );

		if ( pole ) {

			across = finish;
			( other == 0 ? across.u : across.v ) = end;

		} else {

			int32_t nearest = 0;
			double best = 1.0e300;

			for ( int32_t i = 0; i < second.spots.count ( ); i++ ) {

				double place = side == 0 ? second.spots [ i ].u : second.spots [ i ].v;
				double wanted = side == 0 ? finish.u : finish.v;
				double off = stock::abs ( form_near_turn ( place, wanted, turn ) - wanted );

				if ( off < best ) {

					best = off;
					nearest = i;

				}

			}

			back = second;
			form_ring_start ( back, nearest );

			double before = side == 0 ? finish.u : finish.v;

			for ( form_spot& spot : back.spots ) {

				double& place = side == 0 ? spot.u : spot.v;

				place = form_near_turn ( place, before, turn );
				before = place;

			}

			across = back.spots [ 0 ];

		}

		bool crossed = form_seam_crosses ( lead, side, turn, finish, across ) || ( !pole && form_seam_crosses ( back, side, turn, finish, across ) );

		for ( int32_t i = 0; i < state.rings.count ( ) && !crossed; i++ )
			for ( int32_t k = -2; k <= 2 && !crossed && state.rings [ i ].turned [ side ] == 0.0; k++ ) {

				form_spot a = finish;
				form_spot b = across;

				( side == 0 ? a.u : a.v ) += k * turn;
				( side == 0 ? b.u : b.v ) += k * turn;
				crossed = form_ring_meets ( state.rings [ i ].spots, a, b );

			}

		if ( crossed && from + 1 < count )
			continue;

		form_ring seam;
		form_touch touch;

		form_seam ( state, finish, across, seam );
		joined = stock::move ( lead );
		joined.points.push ( joined.points [ 0 ] );
		joined.spots.push ( finish );

		for ( int32_t i = 0; i < seam.spots.count ( ); i++ ) {

			joined.points.push ( seam.points [ i ] );
			joined.spots.push ( seam.spots [ i ] );

		}

		double by = ( side == 0 ? finish.u : finish.v ) - ( side == 0 ? begin.u : begin.v );
		form_spot last = across;

		( side == 0 ? last.u : last.v ) -= by;

		if ( pole ) {

			form_surface_at ( surface, across, touch );
			joined.points.push ( touch.point );
			joined.spots.push ( across );
			joined.points.push ( touch.point );
			joined.spots.push ( last );

		} else {

			for ( int32_t i = 0; i < back.spots.count ( ); i++ ) {

				joined.points.push ( back.points [ i ] );
				joined.spots.push ( back.spots [ i ] );

			}

			joined.points.push ( back.points [ 0 ] );
			joined.spots.push ( last );

		}

		for ( int32_t i = seam.spots.count ( ) - 1; i >= 0; i-- ) {

			form_spot spot = seam.spots [ i ];

			( side == 0 ? spot.u : spot.v ) -= by;
			joined.points.push ( seam.points [ i ] );
			joined.spots.push ( spot );

		}

		break;

	}

	joined.turned [ 0 ] = 0.0;
	joined.turned [ 1 ] = 0.0;

	stock::list < form_ring > kept;

	kept.push ( stock::move ( joined ) );

	for ( form_ring& one : state.rings )
		if ( one.turned [ side ] == 0.0 )
			kept.push ( one );

	state.rings = stock::move ( kept );

	return true;

}

bool models::form_rings_place ( form_facing& state ) {

	const form_surface& surface = *state.surface;
	int32_t widest = -1;
	double most = 0.0;

	for ( int32_t i = 0; i < state.rings.count ( ); i++ ) {

		double area = stock::abs ( form_ring_area ( state.rings [ i ].spots ) );

		if ( area > most ) {

			most = area;
			widest = i;

		}

	}

	if ( widest < 0 )
		return false;

	if ( widest > 0 )
		stock::swap ( state.rings [ 0 ], state.rings [ widest ] );

	if ( form_ring_area ( state.rings [ 0 ].spots ) < 0.0 )
		form_ring_turn_back ( state.rings [ 0 ] );

	for ( int32_t i = 1; i < state.rings.count ( ); i++ ) {

		form_ring& one = state.rings [ i ];
		bool placed = false;

		for ( int32_t k = 0; k < 25 && !placed; k++ ) {

			int32_t steps [ 5 ] = { 0, 1, -1, 2, -2 };
			double u = steps [ k % 5 ] * surface.turns [ 0 ];
			double v = steps [ k / 5 ] * surface.turns [ 1 ];
			form_spot at = { one.spots [ 0 ].u + u, one.spots [ 0 ].v + v };

			if ( ( k % 5 > 0 && surface.turns [ 0 ] == 0.0 ) || ( k / 5 > 0 && surface.turns [ 1 ] == 0.0 ) || !form_ring_holds ( state.rings [ 0 ].spots, at ) )
				continue;

			form_ring_shift ( one, 0, u );
			form_ring_shift ( one, 1, v );
			placed = true;

		}

		if ( form_ring_area ( one.spots ) > 0.0 )
			form_ring_turn_back ( one );

		if ( !placed ) {

			state.rings.remove ( i );
			i--;

		}

	}

	return true;

}

void models::form_edges_measure ( form_facing& state ) {

	double worst = state.reach;

	if ( state.surface->kind == form_surface_kind::PLANE )
		return;

	for ( const form_ring& ring : state.rings )
		for ( int32_t i = 0; i + 1 < ring.spots.count ( ); i++ ) {

			form_touch touch;

			form_surface_at ( *state.surface, { ( ring.spots [ i ].u + ring.spots [ i + 1 ].u ) * 0.5, ( ring.spots [ i ].v + ring.spots [ i + 1 ].v ) * 0.5 }, touch );
			worst = stock::max ( worst, form_strayed ( touch, form_scaled ( form_add ( ring.points [ i ], ring.points [ i + 1 ] ), 0.5 ) ) );

		}

	state.reach = stock::min ( worst, state.reach * FORM_COARSE_MOST );

}

void models::form_bends ( form_facing& state ) {

	const form_surface& surface = *state.surface;
	form_spot low = { 1.0e300, 1.0e300 };
	form_spot high = { -1.0e300, -1.0e300 };
	double bends [ 2 ] = { 0.0, 0.0 };
	double lengths [ 2 ] = { 0.0, 0.0 };

	if ( surface.kind == form_surface_kind::PLANE || state.rings.empty ( ) )
		return;

	for ( const form_spot& spot : state.rings [ 0 ].spots ) {

		low = { stock::min ( low.u, spot.u ), stock::min ( low.v, spot.v ) };
		high = { stock::max ( high.u, spot.u ), stock::max ( high.v, spot.v ) };

	}

	double steps [ 2 ] = { ( high.u - low.u ) / FORM_BEND_LOOKS, ( high.v - low.v ) / FORM_BEND_LOOKS };

	if ( !( steps [ 0 ] > 0.0 ) || !( steps [ 1 ] > 0.0 ) )
		return;

	for ( int32_t i = 0; i < FORM_BEND_LOOKS * FORM_BEND_LOOKS; i++ ) {

		form_spot at = { low.u + steps [ 0 ] * ( i % FORM_BEND_LOOKS + 0.5 ), low.v + steps [ 1 ] * ( i / FORM_BEND_LOOKS + 0.5 ) };
		form_touch touch;

		form_surface_at ( surface, at, touch );
		lengths [ 0 ] = stock::max ( lengths [ 0 ], form_length ( touch.along ) );
		lengths [ 1 ] = stock::max ( lengths [ 1 ], form_length ( touch.across ) );

		for ( int32_t side = 0; side < 2; side++ ) {

			double step = stock::min ( steps [ side ] * 0.5, 0.05 * ( surface.turns [ side ] > 0.0 ? surface.turns [ side ] : 1.0e300 ) );
			form_touch ends [ 2 ];

			form_surface_at ( surface, { at.u - ( side == 0 ? step : 0.0 ), at.v - ( side == 1 ? step : 0.0 ) }, ends [ 0 ] );
			form_surface_at ( surface, { at.u + ( side == 0 ? step : 0.0 ), at.v + ( side == 1 ? step : 0.0 ) }, ends [ 1 ] );
			bends [ side ] = stock::max ( bends [ side ], form_strayed ( touch, form_scaled ( form_add ( ends [ 0 ].point, ends [ 1 ].point ), 0.5 ) ) * 2.0 / ( step * step ) );

		}

	}

	double wanted [ 2 ] = { stock::sqrt ( bends [ 0 ] / ( state.reach * 8.0 ) ), stock::sqrt ( bends [ 1 ] / ( state.reach * 8.0 ) ) };

	if ( !( wanted [ 0 ] < 1.0e30 ) || !( wanted [ 1 ] < 1.0e30 ) || !( lengths [ 0 ] > 1.0e-9 ) || !( lengths [ 1 ] > 1.0e-9 ) || wanted [ 0 ] + wanted [ 1 ] <= 0.0 )
		return;

	state.scales [ 0 ] = stock::max ( wanted [ 0 ], wanted [ 1 ] * lengths [ 0 ] / ( lengths [ 1 ] * FORM_THIN_MOST ) );
	state.scales [ 1 ] = stock::max ( wanted [ 1 ], wanted [ 0 ] * lengths [ 1 ] / ( lengths [ 0 ] * FORM_THIN_MOST ) );

}

double models::form_strayed ( const form_touch& touch, const form_point& flat ) {

	form_point off = form_add ( flat, touch.point, -1.0 );
	double facing = form_length ( touch.normal );

	return facing > 0.0 ? stock::abs ( form_dot ( off, touch.normal ) ) / facing : form_length ( off );

}

int32_t models::form_corner_add ( form_facing& state, const form_spot& at, const form_point* point ) {

	form_touch touch;
	form_corner made;

	form_surface_at ( *state.surface, at, touch );
	made.at = at;
	made.point = point ? *point : touch.point;
	made.normal = touch.normal;
	state.made.corners.push ( made );

	return state.made.corners.count ( ) - 1;

}

bool models::form_rings_bridge ( form_facing& state ) {

	stock::list < stock::list < int32_t > > holes;
	stock::list < int32_t >& ring = state.ring;

	for ( int32_t k = 0; k < state.rings.count ( ); k++ ) {

		stock::list < int32_t > made;

		for ( int32_t i = 0; i < state.rings [ k ].spots.count ( ); i++ )
			made.push ( form_corner_add ( state, state.rings [ k ].spots [ i ], &state.rings [ k ].points [ i ] ) );

		if ( k == 0 )
			ring = stock::move ( made );
		else
			holes.push ( stock::move ( made ) );

	}

	const stock::list < form_corner >& corners = state.made.corners;

	if ( corners.count ( ) > FORM_RING_MOST )
		return false;

	while ( !holes.empty ( ) ) {

		int32_t hole = 0;
		int32_t tip = 0;
		double most = -1.0e300;

		for ( int32_t k = 0; k < holes.count ( ); k++ )
			for ( int32_t i = 0; i < holes [ k ].count ( ); i++ )
				if ( corners [ holes [ k ] [ i ] ].at.u > most ) {

					most = corners [ holes [ k ] [ i ] ].at.u;
					hole = k;
					tip = i;

				}

		form_spot from = corners [ holes [ hole ] [ tip ] ].at;
		int32_t best = -1;
		double nearest = 1.0e300;

		for ( int32_t i = 0; i < ring.count ( ); i++ ) {

			const form_spot& a = corners [ ring [ i ] ].at;
			const form_spot& b = corners [ ring [ ( i + 1 ) % ring.count ( ) ] ].at;

			if ( !( a.v <= from.v && b.v >= from.v ) || a.v == b.v )
				continue;

			double u = a.u + ( b.u - a.u ) * ( from.v - a.v ) / ( b.v - a.v );

			if ( u >= from.u && u - from.u < nearest ) {

				nearest = u - from.u;
				best = a.u > b.u ? i : ( i + 1 ) % ring.count ( );

			}

		}

		if ( best < 0 )
			return false;

		form_spot met = { from.u + nearest, from.v };
		form_spot end = corners [ ring [ best ] ].at;
		double flattest = 1.0e300;
		double closest = 1.0e300;
		int32_t picked = best;

		for ( int32_t i = 0; i < ring.count ( ); i++ ) {

			const form_spot& at = corners [ ring [ i ] ].at;
			double a = form_cross_spots ( from, met, at );
			double b = form_cross_spots ( met, end, at );
			double c = form_cross_spots ( end, from, at );

			if ( at.u < from.u || at.u > stock::max ( met.u, end.u ) || !( ( a >= 0.0 && b >= 0.0 && c >= 0.0 ) || ( a <= 0.0 && b <= 0.0 && c <= 0.0 ) ) )
				continue;

			const form_spot& before = corners [ ring [ ( i + ring.count ( ) - 1 ) % ring.count ( ) ] ].at;
			const form_spot& after = corners [ ring [ ( i + 1 ) % ring.count ( ) ] ].at;
			bool out = form_cross_spots ( before, at, after ) >= 0.0;
			bool sees = out ? form_cross_spots ( at, after, from ) > 0.0 && form_cross_spots ( before, at, from ) > 0.0 : !( form_cross_spots ( at, after, from ) <= 0.0 && form_cross_spots ( before, at, from ) <= 0.0 );
			double wide = stock::max ( at.u - from.u, 1.0e-300 );
			double slope = stock::abs ( at.v - from.v ) / wide;

			if ( sees && ( slope < flattest || ( slope == flattest && wide < closest ) ) ) {

				flattest = slope;
				closest = wide;
				picked = i;

			}

		}

		stock::list < int32_t > joined;

		for ( int32_t i = 0; i <= picked; i++ )
			joined.push ( ring [ i ] );

		for ( int32_t i = 0; i <= holes [ hole ].count ( ); i++ )
			joined.push ( holes [ hole ] [ ( tip + i ) % holes [ hole ].count ( ) ] );

		for ( int32_t i = picked; i < ring.count ( ); i++ )
			joined.push ( ring [ i ] );

		ring = stock::move ( joined );
		holes.remove ( hole );

	}

	return true;

}

void models::form_ears ( form_facing& state ) {

	const stock::list < form_corner >& corners = state.made.corners;
	stock::list < int32_t > before;
	stock::list < int32_t > after;
	int32_t left = state.ring.count ( );
	int32_t at = 0;
	int32_t missed = 0;

	for ( int32_t i = 0; i < left; i++ ) {

		before.push ( ( i + left - 1 ) % left );
		after.push ( ( i + 1 ) % left );

	}

	while ( left > 2 ) {

		int32_t a = state.ring [ before [ at ] ];
		int32_t b = state.ring [ at ];
		int32_t c = state.ring [ after [ at ] ];
		double turned = form_cross_spots ( corners [ a ].at, corners [ b ].at, corners [ c ].at );
		bool ear = turned > 0.0;

		for ( int32_t i = after [ after [ at ] ]; ear && i != before [ at ]; i = after [ i ] ) {

			int32_t d = state.ring [ i ];
			const form_spot& spot = corners [ d ].at;

			if ( d == a || d == b || d == c || form_cross_spots ( corners [ state.ring [ before [ i ] ] ].at, spot, corners [ state.ring [ after [ i ] ] ].at ) > 0.0 )
				continue;

			ear = !( form_cross_spots ( corners [ a ].at, corners [ b ].at, spot ) >= 0.0 && form_cross_spots ( corners [ b ].at, corners [ c ].at, spot ) >= 0.0 && form_cross_spots ( corners [ c ].at, corners [ a ].at, spot ) >= 0.0 );

		}

		if ( !ear && missed <= left ) {

			at = after [ at ];
			missed++;

			continue;

		}

		if ( a != b && b != c && a != c ) {

			state.made.triangles.push ( a );
			state.made.triangles.push ( b );
			state.made.triangles.push ( c );

		}

		after [ before [ at ] ] = after [ at ];
		before [ after [ at ] ] = before [ at ];
		at = after [ after [ at ] ];
		missed = 0;
		left--;

	}

}

uint64_t models::form_side_key ( int32_t a, int32_t b ) {

	return static_cast < uint64_t > ( stock::min ( a, b ) ) << 32 | static_cast < uint32_t > ( stock::max ( a, b ) );

}

void models::form_sides ( const form_mesh& made, stock::table < uint64_t, form_side >& out ) {

	for ( int32_t i = 0; i < made.triangles.count ( ); i++ ) {

		int32_t base = i / 3 * 3;
		uint64_t key = form_side_key ( made.triangles [ i ], made.triangles [ base + ( i - base + 1 ) % 3 ] );
		form_side* found = out.find ( key );

		if ( !found ) {

			out.set ( key, form_side ( ) );
			found = out.find ( key );

		}

		if ( found->uses == 0 )
			found->first = i;
		else if ( found->uses == 1 )
			found->second = i;

		found->uses++;

	}

}

bool models::form_round_holds ( const form_facing& state, int32_t a, int32_t b, int32_t c, int32_t d ) {

	const stock::list < form_corner >& corners = state.made.corners;
	const form_spot& base = corners [ d ].at;
	int32_t all [ 3 ] = { a, b, c };
	double x [ 3 ] = { };
	double y [ 3 ] = { };
	double z [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		x [ i ] = ( corners [ all [ i ] ].at.u - base.u ) * state.scales [ 0 ];
		y [ i ] = ( corners [ all [ i ] ].at.v - base.v ) * state.scales [ 1 ];
		z [ i ] = x [ i ] * x [ i ] + y [ i ] * y [ i ];

	}

	double whole = x [ 0 ] * ( y [ 1 ] * z [ 2 ] - y [ 2 ] * z [ 1 ] ) - y [ 0 ] * ( x [ 1 ] * z [ 2 ] - x [ 2 ] * z [ 1 ] ) + z [ 0 ] * ( x [ 1 ] * y [ 2 ] - x [ 2 ] * y [ 1 ] );
	double size = z [ 0 ] + z [ 1 ] + z [ 2 ];

	return whole > size * size * 1.0e-9;

}

void models::form_flips ( form_facing& state, int32_t passes ) {

	stock::list < int32_t >& triangles = state.made.triangles;
	const stock::list < form_corner >& corners = state.made.corners;

	for ( int32_t pass = 0; pass < passes; pass++ ) {

		stock::table < uint64_t, form_side > sides;
		stock::list < bool > touched;
		int32_t turned = 0;

		form_sides ( state.made, sides );
		touched.resize ( triangles.count ( ) / 3 );

		for ( bool& one : touched )
			one = false;

		for ( int32_t i = 0; i < triangles.count ( ); i++ ) {

			int32_t base = i / 3 * 3;
			int32_t a = triangles [ i ];
			int32_t b = triangles [ base + ( i - base + 1 ) % 3 ];
			int32_t c = triangles [ base + ( i - base + 2 ) % 3 ];
			const form_side* found = sides.find ( form_side_key ( a, b ) );

			if ( !found || found->uses != 2 || found->first != i || touched [ i / 3 ] || touched [ found->second / 3 ] )
				continue;

			int32_t other = found->second / 3 * 3;
			int32_t d = triangles [ other + ( found->second - other + 2 ) % 3 ];

			if ( d == c || triangles [ found->second ] != b || !form_round_holds ( state, a, b, c, d ) || sides.has ( form_side_key ( c, d ) ) )
				continue;

			if ( form_cross_spots ( corners [ a ].at, corners [ d ].at, corners [ c ].at ) <= 0.0 || form_cross_spots ( corners [ d ].at, corners [ b ].at, corners [ c ].at ) <= 0.0 )
				continue;

			touched [ i / 3 ] = true;
			touched [ found->second / 3 ] = true;
			triangles [ base ] = a;
			triangles [ base + 1 ] = d;
			triangles [ base + 2 ] = c;
			triangles [ other ] = d;
			triangles [ other + 1 ] = b;
			triangles [ other + 2 ] = c;
			turned++;
			i = base + 2;

		}

		if ( turned == 0 )
			break;

	}

}

int32_t models::form_cuts_between ( const stock::list < double >& cuts, double a, double b ) {

	double low = stock::min ( a, b );
	double high = stock::max ( a, b );
	int32_t ends [ 2 ] = { 0, 0 };

	for ( int32_t side = 0; side < 2; side++ ) {

		int32_t from = 0;
		int32_t to = cuts.count ( );

		while ( from < to ) {

			int32_t half = from + ( to - from ) / 2;

			if ( side == 0 ? cuts [ half ] <= low : cuts [ half ] < high )
				from = half + 1;
			else
				to = half;

		}

		ends [ side ] = from;

	}

	return stock::max ( ends [ 1 ] - ends [ 0 ], 0 );

}

bool models::form_refine ( form_facing& state ) {

	const form_surface& surface = *state.surface;

	form_flips ( state, stock::clamp ( FORM_FLIP_WORK / stock::max ( state.made.triangles.count ( ), 1 ), FORM_FACE_FLIPS, FORM_FLIP_PASSES ) );

	for ( int32_t pass = 0; pass < FORM_FACE_PASSES; pass++ ) {

		stock::table < uint64_t, form_side > sides;
		stock::list < int32_t > made;
		int32_t first = state.made.corners.count ( );
		int32_t split = 0;

		form_sides ( state.made, sides );

		for ( int32_t i = 0; i + 2 < state.made.triangles.count ( ); i += 3 ) {

			int32_t own [ 3 ] = { state.made.triangles [ i ], state.made.triangles [ i + 1 ], state.made.triangles [ i + 2 ] };
			int32_t middles [ 3 ] = { -1, -1, -1 };
			int32_t cut = 0;

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = own [ k ];
				int32_t b = own [ ( k + 1 ) % 3 ];
				form_side* side = sides.find ( form_side_key ( a, b ) );

				if ( side->uses == 2 && side->middle == -1 && first + split < FORM_FACE_POINTS_MOST ) {

					form_spot half = { ( state.made.corners [ a ].at.u + state.made.corners [ b ].at.u ) * 0.5, ( state.made.corners [ a ].at.v + state.made.corners [ b ].at.v ) * 0.5 };
					form_touch touch;

					bool far = form_cuts_between ( state.cuts [ 0 ], state.made.corners [ a ].at.u, state.made.corners [ b ].at.u ) > 1 || form_cuts_between ( state.cuts [ 1 ], state.made.corners [ a ].at.v, state.made.corners [ b ].at.v ) > 1;

					form_surface_at ( surface, half, touch );
					side->middle = -2;

					if ( far || form_strayed ( touch, form_scaled ( form_add ( state.made.corners [ a ].point, state.made.corners [ b ].point ), 0.5 ) ) > state.reach ) {

						side->middle = form_corner_add ( state, half, nullptr );
						split++;

					}

				}

				middles [ k ] = side->middle >= 0 ? side->middle : -1;
				cut += middles [ k ] >= 0 ? 1 : 0;

			}

			if ( cut == 0 ) {

				form_spot center = { ( state.made.corners [ own [ 0 ] ].at.u + state.made.corners [ own [ 1 ] ].at.u + state.made.corners [ own [ 2 ] ].at.u ) / 3.0, ( state.made.corners [ own [ 0 ] ].at.v + state.made.corners [ own [ 1 ] ].at.v + state.made.corners [ own [ 2 ] ].at.v ) / 3.0 };
				form_touch touch;
				form_point flat = form_scaled ( form_add ( form_add ( state.made.corners [ own [ 0 ] ].point, state.made.corners [ own [ 1 ] ].point ), state.made.corners [ own [ 2 ] ].point ), 1.0 / 3.0 );

				form_surface_at ( surface, center, touch );

				if ( form_strayed ( touch, flat ) > state.reach * 1.5 && first + split < FORM_FACE_POINTS_MOST ) {

					int32_t middle = form_corner_add ( state, center, nullptr );

					split++;

					for ( int32_t k = 0; k < 3; k++ ) {

						made.push ( own [ k ] );
						made.push ( own [ ( k + 1 ) % 3 ] );
						made.push ( middle );

					}

					continue;

				}

				for ( int32_t one : own )
					made.push ( one );

				continue;

			}

			int32_t start = 0;

			while ( cut == 1 ? middles [ start ] < 0 : cut == 2 && middles [ start ] >= 0 )
				start++;

			int32_t a = own [ start ];
			int32_t b = own [ ( start + 1 ) % 3 ];
			int32_t c = own [ ( start + 2 ) % 3 ];
			int32_t ab = middles [ start ];
			int32_t bc = middles [ ( start + 1 ) % 3 ];
			int32_t ca = middles [ ( start + 2 ) % 3 ];

			if ( cut == 1 ) {

				int32_t two [ 6 ] = { a, ab, c, ab, b, c };

				for ( int32_t one : two )
					made.push ( one );

			} else if ( cut == 2 ) {

				int32_t three [ 9 ] = { a, b, bc, a, bc, ca, bc, c, ca };

				for ( int32_t one : three )
					made.push ( one );

			} else {

				int32_t four [ 12 ] = { a, ab, ca, ab, b, bc, ca, bc, c, ab, bc, ca };

				for ( int32_t one : four )
					made.push ( one );

			}

		}

		if ( split == 0 )
			break;

		state.made.triangles = stock::move ( made );
		form_flips ( state, FORM_FACE_FLIPS );

	}

	return true;

}