#include "models/strands/strands.h"
#include "models/forms/curves/curves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

int32_t models::strands_order ( const strand_set& set, int32_t curve ) {

	if ( set.orders.empty ( ) )
		return 4;

	return set.orders [ curve < set.orders.count ( ) ? curve : 0 ];

}

int32_t models::strands_spans ( const strand_set& set, int32_t curve ) {

	int32_t count = set.counts [ curve ];
	bool closed = set.ends == strand_ends::CLOSED;

	if ( count < 2 )
		return 0;

	if ( set.shape == strand_shape::STRAIGHT )
		return closed && count > 2 ? count : count - 1;

	if ( set.shape == strand_shape::KNOTTED ) {

		int32_t order = strands_order ( set, curve );

		return order < 2 || order > count ? 0 : count - order + 1;

	}

	if ( set.shape == strand_shape::BEZIER )
		return closed ? count / 3 : count < 4 ? 0 : ( count - 4 ) / 3 + 1;

	return closed ? count < 3 ? 0 : count : set.ends == strand_ends::PINNED ? count - 1 : stock::max ( count - 3, 0 );

}

bool models::strands_knots ( const strand_set& set, int32_t curve, int64_t& at, stock::list < double >& out, stock::text& why ) {

	int64_t needed = static_cast < int64_t > ( set.counts [ curve ] ) + stock::max ( strands_order ( set, curve ), 0 );
	bool here = needed <= set.knots.count ( ) - at;

	out.clear ( );

	if ( here )
		out.add ( set.knots.data ( ) + at, static_cast < int32_t > ( needed ) );

	at += here ? needed : 0;

	if ( here && ( strands_spans ( set, curve ) == 0 || form_knots_fine ( out, strands_order ( set, curve ) - 1, set.counts [ curve ] ) ) )
		return true;

	why = stock::writer ( ).add ( "curve " ).number ( curve + 1 ).add ( " has knots that do not fit its points" ).take ( );

	return false;

}

bool models::strands_plan ( const strand_set& set, strand_plan& out, stock::text& why ) {

	int64_t held = 0;
	int64_t spans = 0;
	int64_t cost = 0;
	int64_t knots_at = 0;
	int32_t first = 0;
	stock::list < double > knots;

	out = strand_plan ( );
	out.points = set.points;
	out.loose = set.shape == strand_shape::LOOSE;
	out.curves = out.loose ? set.points : set.counts.count ( );

	for ( int32_t i = 0; i < set.counts.count ( ) && !out.loose; i++ ) {

		if ( set.counts [ i ] < 0 ) {

			why = stock::text ( "a curve has fewer than no points" );

			return false;

		}

		held += set.counts [ i ];
		spans += strands_spans ( set, i );
		cost += static_cast < int64_t > ( strands_spans ( set, i ) ) * ( set.shape == strand_shape::KNOTTED ? stock::max ( strands_order ( set, i ), 4 ) : 4 ) / 4;

	}

	if ( held > set.points ) {

		why = stock::text ( "its curves have more points than it lists" );

		return false;

	}

	bool straight = set.shape == strand_shape::STRAIGHT;
	int64_t smooth = straight ? spans : spans * STRANDS_STEPS;

	out.steps = straight ? 1 : smooth > STRANDS_MANY ? STRANDS_STEPS_MANY : smooth > STRANDS_FINE ? STRANDS_STEPS_FINE : STRANDS_STEPS;
	out.sides = smooth > STRANDS_MANY ? STRANDS_SIDES_MANY : smooth > STRANDS_FINE ? STRANDS_SIDES_FINE : STRANDS_SIDES;

	if ( ( out.loose ? static_cast < int64_t > ( set.points ) : cost * out.steps + set.counts.count ( ) ) > STRANDS_SAMPLES_MOST ) {

		why = stock::text ( "it has more curves or loose points than Lathe takes" );

		return false;

	}

	for ( int32_t i = 0; i < set.points && out.loose; i++ ) {

		out.samples.push ( { out.from.count ( ), i, i, i, 0.0f } );
		out.from.push ( i );
		out.shares.push ( 1.0f );

	}

	for ( int32_t c = 0; c < set.counts.count ( ) && !out.loose; c++ ) {

		int32_t count = set.counts [ c ];
		int32_t along = strands_spans ( set, c );
		strand_line line;

		if ( set.shape == strand_shape::KNOTTED && !strands_knots ( set, c, knots_at, knots, why ) )
			return false;

		line.curve = c;
		line.first = out.samples.count ( );
		line.closed = set.ends == strand_ends::CLOSED && set.shape != strand_shape::KNOTTED && along > 1;
		line.count = along == 0 ? 0 : along * out.steps + ( line.closed ? 0 : 1 );

		for ( int32_t i = 0; i < line.count; i++ ) {

			int32_t span = stock::min ( i / out.steps, along - 1 );
			float part = static_cast < float > ( i - span * out.steps ) / static_cast < float > ( out.steps );

			out.samples.push ( { out.from.count ( ), c, out.ends + span, out.ends + ( line.closed ? ( span + 1 ) % along : span + 1 ), part } );

			if ( set.shape == strand_shape::KNOTTED )
				strands_knotted ( set, out, knots, first, count, span, part );
			else
				strands_sample ( set, out, first, count, span, part );

		}

		if ( line.count > 0 )
			out.lines.push ( line );

		first += count;
		out.ends += along == 0 ? 0 : line.closed ? along : along + 1;

	}

	return true;

}

void models::strands_share ( strand_plan& plan, int32_t point, float share ) {

	if ( share == 0.0f )
		return;

	for ( int32_t i = plan.samples.back ( ).first; i < plan.from.count ( ); i++ ) {

		if ( plan.from [ i ] != point )
			continue;

		plan.shares [ i ] += share;

		return;

	}

	plan.from.push ( point );
	plan.shares.push ( share );

}

void models::strands_sample ( const strand_set& set, strand_plan& plan, int32_t first, int32_t count, int32_t span, float part ) {

	float u = part;
	float v = 1.0f - part;
	float shares [ 4 ] = { v, u, 0.0f, 0.0f };
	int32_t start = span;

	if ( set.shape == strand_shape::BEZIER ) {

		start = span * 3;
		shares [ 0 ] = v * v * v;
		shares [ 1 ] = 3.0f * u * v * v;
		shares [ 2 ] = 3.0f * u * u * v;
		shares [ 3 ] = u * u * u;

	} else if ( set.shape == strand_shape::SPLINE ) {

		shares [ 0 ] = v * v * v / 6.0f;
		shares [ 1 ] = ( 3.0f * u * u * u - 6.0f * u * u + 4.0f ) / 6.0f;
		shares [ 2 ] = ( 3.0f * v * v * v - 6.0f * v * v + 4.0f ) / 6.0f;
		shares [ 3 ] = u * u * u / 6.0f;

	} else if ( set.shape == strand_shape::THROUGH ) {

		shares [ 0 ] = -0.5f * u * v * v;
		shares [ 1 ] = 0.5f * ( 3.0f * u * u * u - 5.0f * u * u + 2.0f );
		shares [ 2 ] = 0.5f * ( 3.0f * v * v * v - 5.0f * v * v + 2.0f );
		shares [ 3 ] = -0.5f * v * u * u;

	}

	if ( set.ends == strand_ends::PINNED && ( set.shape == strand_shape::SPLINE || set.shape == strand_shape::THROUGH ) )
		start--;

	for ( int32_t k = 0; k < 4; k++ ) {

		int32_t at = start + k;

		if ( set.ends == strand_ends::CLOSED ) {

			strands_share ( plan, first + at % count, shares [ k ] );

		} else if ( at < 0 ) {

			strands_share ( plan, first, shares [ k ] * 2.0f );
			strands_share ( plan, first + 1, -shares [ k ] );

		} else if ( at >= count ) {

			strands_share ( plan, first + count - 1, shares [ k ] * 2.0f );
			strands_share ( plan, first + count - 2, -shares [ k ] );

		} else {

			strands_share ( plan, first + at, shares [ k ] );

		}

	}

}

void models::strands_knotted ( const strand_set& set, strand_plan& plan, const stock::list < double >& knots, int32_t first, int32_t count, int32_t span, float part ) {

	int32_t degree = strands_order ( set, plan.samples.back ( ).curve ) - 1;
	bool weighed = set.weights.count ( ) == set.points;
	double whole = 0.0;
	form_basis basis;

	form_basis_at ( knots, degree, count, knots [ degree + span ] + ( knots [ degree + span + 1 ] - knots [ degree + span ] ) * static_cast < double > ( part ), basis );

	for ( int32_t k = 0; k <= degree && weighed; k++ ) {

		double weight = set.weights [ first + basis.first + k ];

		basis.value [ k ] *= weight > 0.0 && weight < 1.0e12 ? weight : 1.0;
		whole += basis.value [ k ];

	}

	for ( int32_t k = 0; k <= degree; k++ )
		strands_share ( plan, first + basis.first + k, static_cast < float > ( whole > 0.0 ? basis.value [ k ] / whole : basis.value [ k ] ) );

}

bool models::strands_spread ( const strand_plan& plan, const stock::list < float >& values, int32_t width, stock::list < float >& out ) {

	int32_t count = values.count ( ) / width;
	bool points = count == plan.points;
	bool curves = count == plan.curves;
	bool ends = count == plan.ends;

	out.clear ( );

	if ( count == 0 || ( count > 1 && !points && !curves && !ends ) )
		return false;

	out.reserve ( plan.samples.count ( ) * width );

	for ( int32_t s = 0; s < plan.samples.count ( ); s++ ) {

		const strand_sample& one = plan.samples [ s ];
		int32_t last = s + 1 < plan.samples.count ( ) ? plan.samples [ s + 1 ].first : plan.from.count ( );

		for ( int32_t k = 0; k < width; k++ ) {

			float made = 0.0f;

			if ( count == 1 )
				made = values [ k ];
			else if ( points )
				for ( int32_t i = one.first; i < last; i++ )
					made += values [ plan.from [ i ] * width + k ] * plan.shares [ i ];
			else if ( curves )
				made = values [ one.curve * width + k ];
			else
				made = values [ one.low * width + k ] * ( 1.0f - one.part ) + values [ one.high * width + k ] * one.part;

			out.push ( stock::is_finite ( made ) ? made : 0.0f );

		}

	}

	return true;

}

void models::strands_place ( strand_plan& plan, const stock::list < float >& points, const stock::list < float >& widths, stock::list < float >& out ) {

	stock::list < float > spots;
	stock::list < float > thick;

	out.clear ( );

	if ( points.count ( ) / 3 != plan.points || plan.samples.empty ( ) )
		return;

	for ( int32_t s = 0; s < plan.samples.count ( ); s++ ) {

		int32_t last = s + 1 < plan.samples.count ( ) ? plan.samples [ s + 1 ].first : plan.from.count ( );

		for ( int32_t k = 0; k < 3; k++ ) {

			float made = 0.0f;

			for ( int32_t i = plan.samples [ s ].first; i < last; i++ )
				made += points [ plan.from [ i ] * 3 + k ] * plan.shares [ i ];

			spots.push ( stock::is_finite ( made ) ? made : 0.0f );

		}

	}

	if ( !strands_spread ( plan, widths, 1, thick ) ) {

		for ( int32_t k = 0; k < 3 && plan.wide == 0.0f; k++ ) {

			float low = spots [ k ];
			float high = low;

			for ( int32_t i = k; i < spots.count ( ); i += 3 ) {

				low = stock::min ( low, spots [ i ] );
				high = stock::max ( high, spots [ i ] );

			}

			thick.push ( ( high - low ) * ( plan.loose ? STRANDS_GRAIN : STRANDS_THIN ) );

		}

		for ( float one : thick )
			plan.wide = stock::is_finite ( one ) ? stock::max ( plan.wide, one ) : plan.wide;

		thick.clear ( );
		thick.fill ( plan.samples.count ( ), plan.wide );

	}

	if ( plan.loose )
		for ( int32_t s = 0; s < plan.samples.count ( ); s++ )
			strands_ball ( { spots [ s * 3 ], spots [ s * 3 + 1 ], spots [ s * 3 + 2 ] }, stock::max ( thick [ s ], 0.0f ) * 0.5f, out );

	for ( strand_line& line : plan.lines )
		strands_tube ( plan, line, spots, thick, out );

}

stock::vector3 models::strands_side ( strand_line& line, const stock::vector3& along ) {

	const float leans [ 3 ] = { stock::abs ( along.x ), stock::abs ( along.y ), stock::abs ( along.z ) };
	int32_t least = leans [ 0 ] <= leans [ 1 ] && leans [ 0 ] <= leans [ 2 ] ? 0 : leans [ 1 ] <= leans [ 2 ] ? 1 : 2;

	if ( line.lean < 0 || leans [ line.lean ] > 0.99f )
		line.lean = least;

	stock::vector3 axis = { line.lean == 0 ? 1.0f : 0.0f, line.lean == 1 ? 1.0f : 0.0f, line.lean == 2 ? 1.0f : 0.0f };

	return stock::normalize ( axis - along * stock::dot ( axis, along ) );

}

stock::vector3 models::strands_along ( const strand_line& line, const stock::list < float >& spots, int32_t at, const stock::vector3& before ) {

	int32_t low = line.closed ? ( at + line.count - 1 ) % line.count : stock::max ( at - 1, 0 );
	int32_t high = line.closed ? ( at + 1 ) % line.count : stock::min ( at + 1, line.count - 1 );
	const float* a = spots.data ( ) + ( line.first + low ) * 3;
	const float* b = spots.data ( ) + ( line.first + high ) * 3;
	stock::vector3 way = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float length = stock::dot ( way, way );

	return length > STRANDS_NEAR * STRANDS_NEAR && stock::is_finite ( length ) ? stock::normalize ( way ) : before;

}

void models::strands_tube ( const strand_plan& plan, strand_line& line, const stock::list < float >& spots, const stock::list < float >& thick, stock::list < float >& out ) {

	stock::vector3 along = strands_along ( line, spots, 0, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 first_way = along;
	stock::vector3 side = strands_side ( line, along );
	stock::list < stock::vector3 > ways;
	stock::list < stock::vector3 > sides;
	float twist = 0.0f;

	for ( int32_t i = 0; i < line.count; i++ ) {

		along = strands_along ( line, spots, i, along );

		stock::vector3 bent = side - along * stock::dot ( side, along );

		side = stock::dot ( bent, bent ) > 0.0001f ? stock::normalize ( bent ) : strands_side ( line, along );
		ways.push ( along );
		sides.push ( side );

	}

	if ( line.closed ) {

		stock::vector3 bent = side - first_way * stock::dot ( side, first_way );

		if ( stock::dot ( bent, bent ) > 0.0001f )
			twist = stock::atan2 ( stock::dot ( stock::cross ( bent, sides [ 0 ] ), first_way ), stock::dot ( bent, sides [ 0 ] ) );

	}

	for ( int32_t i = 0; i < line.count; i++ ) {

		const float* at = spots.data ( ) + ( line.first + i ) * 3;
		stock::vector3 across = stock::cross ( ways [ i ], sides [ i ] );
		float around = stock::max ( thick [ line.first + i ], 0.0f ) * 0.5f;
		float turned = twist * static_cast < float > ( i ) / static_cast < float > ( line.count );

		for ( int32_t k = 0; k < plan.sides; k++ ) {

			float sine = 0.0f;
			float cosine = 1.0f;

			stock::sin_cos ( turned + static_cast < float > ( k ) / static_cast < float > ( plan.sides ) * 2.0f * stock::pi_float, sine, cosine );

			stock::vector3 way = sides [ i ] * cosine + across * sine;
			const float parts [ 3 ] = { at [ 0 ] + way.x * around, at [ 1 ] + way.y * around, at [ 2 ] + way.z * around };

			out.add ( parts, 3 );

		}

	}

}

void models::strands_ball ( const stock::vector3& at, float around, stock::list < float >& out ) {

	for ( int32_t i = 0; i < STRANDS_BALL; i++ ) {

		float low = i & 1 ? STRANDS_BALL_SHORT : -STRANDS_BALL_SHORT;
		float high = i & 2 ? STRANDS_BALL_LONG : -STRANDS_BALL_LONG;
		int32_t turn = i / 4;
		const float parts [ 3 ] = { 0.0f, low, high };
		const float made [ 3 ] = { at.x + parts [ turn ] * around, at.y + parts [ ( turn + 1 ) % 3 ] * around, at.z + parts [ ( turn + 2 ) % 3 ] * around };

		out.add ( made, 3 );

	}

}

void models::strands_face ( gathering& shape, const int32_t* corners, const int32_t* tints, int32_t count ) {

	shape.face.clear ( );

	for ( int32_t k = 0; k < count; k++ )
		shape.face.push ( { corners [ k ], -1, -1, -1, tints [ k ] } );

	gather_face ( shape );

}

void models::strands_faces ( const strand_plan& plan, const stock::list < int32_t >& tints, gathering& shape ) {

	stock::list < float > ball;
	stock::list < int32_t > round;
	stock::list < int32_t > colors;

	strands_ball ( { 0.0f, 0.0f, 0.0f }, 1.0f, ball );

	for ( int32_t a = 0; a < STRANDS_BALL && plan.loose; a++ )
		for ( int32_t b = a + 1; b < STRANDS_BALL; b++ )
			for ( int32_t c = a + 1; c < STRANDS_BALL; c++ ) {

				const float* spots [ 3 ] = { ball.data ( ) + a * 3, ball.data ( ) + b * 3, ball.data ( ) + c * 3 };
				stock::vector3 corners [ 3 ];

				for ( int32_t k = 0; k < 3; k++ )
					corners [ k ] = { spots [ k ] [ 0 ], spots [ k ] [ 1 ], spots [ k ] [ 2 ] };

				bool beside = b != c && stock::dot ( corners [ 0 ], corners [ 1 ] ) > 0.4f && stock::dot ( corners [ 1 ], corners [ 2 ] ) > 0.4f && stock::dot ( corners [ 0 ], corners [ 2 ] ) > 0.4f;

				if ( !beside || stock::dot ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ), corners [ 0 ] ) <= 0.0f )
					continue;

				round.push ( a );
				round.push ( b );
				round.push ( c );

			}

	for ( int32_t s = 0; s < plan.samples.count ( ) && plan.loose; s++ ) {

		int32_t tint = s < tints.count ( ) ? tints [ s ] : -1;
		const int32_t same [ 3 ] = { tint, tint, tint };

		for ( int32_t i = 0; i + 2 < round.count ( ); i += 3 ) {

			const int32_t corners [ 3 ] = { s * STRANDS_BALL + round [ i ], s * STRANDS_BALL + round [ i + 1 ], s * STRANDS_BALL + round [ i + 2 ] };

			strands_face ( shape, corners, same, 3 );

		}

	}

	for ( const strand_line& line : plan.lines ) {

		int32_t base = line.first * plan.sides;

		for ( int32_t i = 0; i + ( line.closed ? 0 : 1 ) < line.count; i++ ) {

			int32_t next = ( i + 1 ) % line.count;
			int32_t low = line.first + i < tints.count ( ) ? tints [ line.first + i ] : -1;
			int32_t high = line.first + next < tints.count ( ) ? tints [ line.first + next ] : -1;
			const int32_t pair [ 4 ] = { low, low, high, high };

			for ( int32_t k = 0; k < plan.sides; k++ ) {

				int32_t beside = ( k + 1 ) % plan.sides;
				const int32_t corners [ 4 ] = { base + i * plan.sides + k, base + i * plan.sides + beside, base + next * plan.sides + beside, base + next * plan.sides + k };

				strands_face ( shape, corners, pair, 4 );

			}

		}

		for ( int32_t end = 0; end < 2 && !line.closed; end++ ) {

			int32_t at = end == 0 ? 0 : line.count - 1;

			round.clear ( );
			colors.fill ( plan.sides, line.first + at < tints.count ( ) ? tints [ line.first + at ] : -1 );

			for ( int32_t k = 0; k < plan.sides; k++ )
				round.push ( base + at * plan.sides + ( end == 0 ? plan.sides - 1 - k : k ) );

			strands_face ( shape, round.data ( ), colors.data ( ), plan.sides );

		}

	}

}