#include "physics/geometry/sinking/sinking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

physics::sunk physics::sinking_shape ( const shape& one, const hull* solid, const pose& at, const water_line& line ) {

	shape filled = one;

	filled.density = 1.0f;

	mass_facts all = shapes_mass ( filled, solid );
	pose placed = pose_multiply ( at, one.offset );
	sunk made;

	made.volume = one.flat ? all.mass / ( 2.0f * one.half.z ) : all.mass;
	made.center = pose_point ( at, all.center );

	float depth = line.height - stock::dot ( line.up, made.center );
	float reach = shapes_reach ( one, solid, all.center );

	if ( depth >= reach )
		return made;

	if ( depth <= -reach )
		return sunk ( );

	if ( one.kind == shape_kind::SPHERE )
		return one.flat ? sinking_disc ( made.center, one.radius, line ) : sinking_ball ( made.center, one.radius, line );

	sink_sum sum;
	box_hull room;

	sum.line = line;
	sum.middle = made.center;
	sum.on_line = made.center + line.up * depth;

	if ( one.flat )
		sinking_outline ( sum, one, placed );
	else if ( one.kind == shape_kind::CAPSULE )
		sinking_capsule ( sum, one, placed );
	else
		sinking_hull ( sum, shapes_hull_view ( one, solid, room ), placed );

	float part = sum.whole != 0.0f ? sum.volume / sum.whole : 0.0f;

	if ( !( part > 0.0f ) )
		return sunk ( );

	made.volume = made.volume * part;
	made.center = sum.on_line + sum.moment / sum.volume;

	return made;

}

physics::sunk physics::sinking_ball ( stock::vector3 middle, float radius, const water_line& line ) {

	sunk made;
	float under = stock::clamp ( line.height - stock::dot ( line.up, middle ) + radius, 0.0f, 2.0f * radius );
	float over = 2.0f * radius - under;

	made.volume = stock::pi_float * under * under * ( 3.0f * radius - under ) / 3.0f;
	made.center = middle - line.up * ( 0.75f * over * over / ( 3.0f * radius - under ) );

	return made;

}

physics::sunk physics::sinking_disc ( stock::vector3 middle, float radius, const water_line& line ) {

	sunk made;
	float depth = stock::clamp ( line.height - stock::dot ( line.up, middle ), -radius, radius );
	float half = stock::sqrt ( stock::max ( radius * radius - depth * depth, 0.0f ) );

	made.volume = radius * radius * stock::acos ( -depth / radius ) + depth * half;
	made.center = middle;

	if ( made.volume > 0.0f )
		made.center = middle - line.up * ( 2.0f / 3.0f * half * half * half / made.volume );

	return made;

}

void physics::sinking_face ( sink_sum& sum, stock::vector3 a, stock::vector3 b, stock::vector3 c ) {

	const stock::vector3 corners [ 3 ] = { a, b, c };
	stock::vector3 kept [ 4 ];
	int32_t count = 0;

	sum.whole += stock::dot ( a - sum.middle, stock::cross ( b - sum.middle, c - sum.middle ) ) / 6.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector3 from = corners [ i ];
		stock::vector3 to = corners [ ( i + 1 ) % 3 ];
		float from_over = stock::dot ( sum.line.up, from - sum.on_line );
		float to_over = stock::dot ( sum.line.up, to - sum.on_line );

		if ( from_over <= 0.0f )
			kept [ count++ ] = from - sum.on_line;

		if ( ( from_over < 0.0f && to_over > 0.0f ) || ( from_over > 0.0f && to_over < 0.0f ) )
			kept [ count++ ] = from + ( to - from ) * ( from_over / ( from_over - to_over ) ) - sum.on_line;

	}

	for ( int32_t i = 2; i < count; i++ ) {

		float volume = stock::dot ( kept [ 0 ], stock::cross ( kept [ i - 1 ], kept [ i ] ) ) / 6.0f;

		sum.volume += volume;
		sum.moment = sum.moment + ( kept [ 0 ] + kept [ i - 1 ] + kept [ i ] ) * ( volume * 0.25f );

	}

}

void physics::sinking_side ( sink_sum& sum, stock::vector3 a, stock::vector3 b ) {

	stock::vector3 from = a - sum.on_line;
	stock::vector3 to = b - sum.on_line;
	float from_over = stock::dot ( sum.line.up, from );
	float to_over = stock::dot ( sum.line.up, to );

	sum.whole += stock::cross ( a - sum.middle, b - sum.middle ).z * 0.5f;

	if ( from_over >= 0.0f && to_over >= 0.0f )
		return;

	stock::vector3 meets = from + ( to - from ) * ( from_over / ( from_over - to_over ) );

	if ( from_over > 0.0f )
		from = meets;

	if ( to_over > 0.0f )
		to = meets;

	float area = stock::cross ( from, to ).z * 0.5f;

	sum.volume += area;
	sum.moment = sum.moment + ( from + to ) * ( area / 3.0f );

}

void physics::sinking_hull ( sink_sum& sum, const hull_view& form, const pose& at ) {

	for ( int32_t f = 0; f < form.face_count; f++ ) {

		int32_t first = form.faces [ f ].edge;
		stock::vector3 a = pose_point ( at, form.points [ form.edges [ first ].origin ] );
		int32_t edge = form.edges [ first ].next;
		stock::vector3 b = pose_point ( at, form.points [ form.edges [ edge ].origin ] );

		for ( edge = form.edges [ edge ].next; edge != first; edge = form.edges [ edge ].next ) {

			stock::vector3 c = pose_point ( at, form.points [ form.edges [ edge ].origin ] );

			sinking_face ( sum, a, b, c );
			b = c;

		}

	}

}

void physics::sinking_capsule ( sink_sum& sum, const shape& one, const pose& at ) {

	stock::vector3 below [ SINKING_SIDES ];

	for ( int32_t ring = 0; ring < 2 * SINKING_RINGS; ring++ ) {

		bool top = ring >= SINKING_RINGS;
		float rise = stock::half_pi_float * static_cast < float > ( top ? ring - SINKING_RINGS : ring - SINKING_RINGS + 1 ) / static_cast < float > ( SINKING_RINGS - 1 );
		float across = one.radius * SINKING_ROUND * stock::cos ( rise );
		float along = one.radius * stock::sin ( rise ) + ( top ? one.half_height : -one.half_height );
		stock::vector3 here [ SINKING_SIDES ];

		for ( int32_t side = 0; side < SINKING_SIDES; side++ ) {

			float turn = stock::tau_float * static_cast < float > ( side ) / static_cast < float > ( SINKING_SIDES );

			here [ side ] = pose_point ( at, { across * stock::cos ( turn ), along, across * stock::sin ( turn ) } );

		}

		for ( int32_t side = 0; ring > 0 && side < SINKING_SIDES; side++ ) {

			int32_t next = ( side + 1 ) % SINKING_SIDES;

			sinking_face ( sum, below [ side ], here [ side ], here [ next ] );
			sinking_face ( sum, below [ side ], here [ next ], below [ next ] );

		}

		for ( int32_t side = 0; side < SINKING_SIDES; side++ )
			below [ side ] = here [ side ];

	}

}

void physics::sinking_outline ( sink_sum& sum, const shape& one, const pose& at ) {

	stock::vector3 corners [ 2 * ( SINKING_SIDES + 1 ) ];
	int32_t count = 0;

	if ( one.kind == shape_kind::CAPSULE ) {

		for ( ; count < 2 * ( SINKING_SIDES + 1 ); count++ ) {

			bool top = count <= SINKING_SIDES;
			float turn = stock::pi_float * static_cast < float > ( top ? count : count - 1 ) / static_cast < float > ( SINKING_SIDES );

			corners [ count ] = { one.radius * stock::cos ( turn ), one.radius * stock::sin ( turn ) + ( top ? one.half_height : -one.half_height ), 0.0f };

		}

	} else {

		const stock::vector3 box [ 4 ] = { { -one.half.x, -one.half.y, 0.0f }, { one.half.x, -one.half.y, 0.0f }, { one.half.x, one.half.y, 0.0f }, { -one.half.x, one.half.y, 0.0f } };

		for ( ; count < 4; count++ )
			corners [ count ] = box [ count ];

	}

	for ( int32_t i = 0; i < count; i++ )
		sinking_side ( sum, pose_point ( at, corners [ i ] ), pose_point ( at, corners [ ( i + 1 ) % count ] ) );

}