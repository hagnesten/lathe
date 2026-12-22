#include "animation/skeletal/limbs/limbs.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool animation::limbs_solve ( const skeleton& bones, pose& posed, const limb_goal& goal ) {

	if ( goal.joint < 0 || goal.joint >= bones.joints.count ( ) || !( goal.weight > 0.0f ) || goal.kind > LIMBS_LOOK )
		return false;

	if ( goal.kind == LIMBS_TWO_BONE )
		return limbs_two_bone ( bones, posed, goal.joint, goal.target, goal.pole, stock::min ( goal.weight, 1.0f ) );

	return limbs_aim ( bones, posed, goal.joint, goal.axis, goal.target, goal.kind == LIMBS_LOOK ? 1 : goal.chain, goal.weights, goal.limit, stock::min ( goal.weight, 1.0f ) );

}

bool animation::limbs_two_bone ( const skeleton& bones, pose& posed, int32_t end, stock::vector3 target, stock::vector3 pole, float weight ) {

	int32_t middle = end >= 0 && end < bones.joints.count ( ) ? bones.joints [ end ].parent : -1;
	int32_t top = middle >= 0 ? bones.joints [ middle ].parent : -1;
	stock::list < stock::transform > places;

	if ( top < 0 || !skeletons_fits ( bones, posed ) )
		return false;

	skeletons_places ( bones, posed, places );

	stock::quaternion top_before = posed.locals [ top ].rotation;
	stock::quaternion middle_before = posed.locals [ middle ].rotation;
	stock::quaternion end_before = posed.locals [ end ].rotation;

	if ( !limbs_bend ( bones, posed, { .top = top, .middle = middle, .end = end }, target, pole, places [ end ].rotation ) )
		return false;

	if ( weight < 1.0f ) {

		posed.locals [ top ].rotation = stock::nlerp ( top_before, posed.locals [ top ].rotation, weight );
		posed.locals [ middle ].rotation = stock::nlerp ( middle_before, posed.locals [ middle ].rotation, weight );
		posed.locals [ end ].rotation = stock::nlerp ( end_before, posed.locals [ end ].rotation, weight );

	}

	return true;

}

bool animation::limbs_bend ( const skeleton& bones, pose& posed, const limb_links& links, stock::vector3 target, stock::vector3 pole, stock::quaternion held ) {

	stock::list < stock::transform > places;
	int32_t top = links.top;
	int32_t middle = links.middle;
	int32_t end = links.end;

	skeletons_places ( bones, posed, places );

	stock::vector3 a = places [ top ].position;

	if ( middle < 0 ) {

		limbs_turn ( bones, posed, places, top, limbs_between ( places [ end ].position - a, target - a ) );
		skeletons_places ( bones, posed, places );
		posed.locals [ end ].rotation = stock::normalize ( stock::conjugate ( places [ bones.joints [ end ].parent ].rotation ) * held );

		return true;

	}

	stock::vector3 b = places [ middle ].position;
	stock::vector3 c = places [ end ].position;
	float upper = stock::length ( b - a );
	float lower = stock::length ( c - b );
	stock::vector3 toward = target - a;
	float reach = stock::length ( toward );

	if ( upper < LIMBS_SHORTEST || lower < LIMBS_SHORTEST || reach < LIMBS_SHORTEST )
		return false;

	stock::vector3 along = toward / reach;
	float spread = stock::clamp ( reach, stock::abs ( upper - lower ) + LIMBS_SHORTEST, upper + lower - LIMBS_SHORTEST );
	float cosine = stock::clamp ( ( upper * upper + spread * spread - lower * lower ) / ( 2.0f * upper * spread ), -1.0f, 1.0f );
	float sine = stock::sqrt ( stock::max ( 1.0f - cosine * cosine, 0.0f ) );
	stock::vector3 hint = stock::length_squared ( pole ) > LIMBS_SHORTEST ? pole : b - a;
	stock::vector3 side = hint - along * stock::dot ( hint, along );

	if ( stock::length_squared ( side ) < LIMBS_SHORTEST * LIMBS_SHORTEST )
		side = stock::any_perpendicular ( along );

	side = stock::normalize ( side );

	stock::vector3 knee = a + along * ( upper * cosine ) + side * ( upper * sine );
	stock::vector3 reached = a + along * spread;

	limbs_turn ( bones, posed, places, top, limbs_between ( b - a, knee - a ) );
	skeletons_places ( bones, posed, places );
	limbs_turn ( bones, posed, places, middle, limbs_between ( places [ end ].position - places [ middle ].position, reached - places [ middle ].position ) );
	skeletons_places ( bones, posed, places );
	posed.locals [ end ].rotation = stock::normalize ( stock::conjugate ( places [ bones.joints [ end ].parent ].rotation ) * held );

	return true;

}

bool animation::limbs_aim ( const skeleton& bones, pose& posed, int32_t end, stock::vector3 axis, stock::vector3 target, int32_t chain, const float* weights, float limit, float weight ) {

	int32_t links [ LIMBS_CHAIN_MOST ] = { };
	stock::quaternion before [ LIMBS_CHAIN_MOST ];
	int32_t count = 0;
	stock::list < stock::transform > places;

	if ( end < 0 || end >= bones.joints.count ( ) || !skeletons_fits ( bones, posed ) || stock::length_squared ( axis ) < LIMBS_SHORTEST )
		return false;

	for ( int32_t joint = end; joint >= 0 && count < stock::clamp ( chain, 1, LIMBS_CHAIN_MOST ); joint = bones.joints [ joint ].parent ) {

		before [ count ] = posed.locals [ joint ].rotation;
		links [ count++ ] = joint;

	}

	axis = stock::normalize ( axis );
	skeletons_places ( bones, posed, places );

	stock::vector3 start = places [ end ].position;
	stock::vector3 pointing = stock::rotate ( places [ end ].rotation, axis );
	stock::vector3 wanted = target - start;
	float far = stock::length ( wanted );

	if ( far < LIMBS_SHORTEST )
		return false;

	if ( limit > 0.0f ) {

		stock::quaternion whole = limbs_clamp ( limbs_between ( pointing, wanted / far ), limit );

		target = start + stock::rotate ( whole, pointing ) * far;

	}

	for ( int32_t round = 0; round < LIMBS_ROUNDS * 3; round++ ) {

		for ( int32_t k = count - 1; k >= 0; k-- ) {

			skeletons_places ( bones, posed, places );

			stock::vector3 from = places [ end ].position;
			stock::vector3 aim = stock::rotate ( places [ end ].rotation, axis );
			stock::vector3 toward = target - from;

			if ( stock::length_squared ( toward ) < LIMBS_SHORTEST * LIMBS_SHORTEST )
				continue;

			limbs_turn ( bones, posed, places, links [ k ], limbs_part ( limbs_between ( aim, stock::normalize ( toward ) ), stock::clamp ( weights [ k ], 0.0f, 1.0f ) ) );

		}

	}

	if ( weight < 1.0f )
		for ( int32_t k = 0; k < count; k++ )
			posed.locals [ links [ k ] ].rotation = stock::nlerp ( before [ k ], posed.locals [ links [ k ] ].rotation, weight );

	return true;

}

void animation::limbs_turn ( const skeleton& bones, pose& posed, const stock::list < stock::transform >& places, int32_t joint, stock::quaternion turn ) {

	int32_t parent = bones.joints [ joint ].parent;
	stock::quaternion above = parent >= 0 ? places [ parent ].rotation : stock::quaternion ( );

	posed.locals [ joint ].rotation = stock::normalize ( stock::conjugate ( above ) * turn * above * posed.locals [ joint ].rotation );

}

stock::quaternion animation::limbs_between ( stock::vector3 from, stock::vector3 to ) {

	if ( stock::length_squared ( from ) < LIMBS_SHORTEST * LIMBS_SHORTEST || stock::length_squared ( to ) < LIMBS_SHORTEST * LIMBS_SHORTEST )
		return stock::quaternion ( );

	return stock::rotation_between ( from, to );

}

stock::quaternion animation::limbs_part ( stock::quaternion turn, float amount ) {

	if ( amount >= 1.0f )
		return turn;

	if ( amount <= 0.0f )
		return stock::quaternion ( );

	return stock::nlerp ( stock::quaternion ( ), turn, amount );

}

stock::quaternion animation::limbs_clamp ( stock::quaternion turn, float limit ) {

	stock::vector3 axis;
	float angle = 0.0f;

	stock::to_axis_angle ( turn, axis, angle );

	if ( stock::abs ( angle ) <= limit )
		return turn;

	return stock::axis_angle ( axis, angle < 0.0f ? -limit : limit );

}