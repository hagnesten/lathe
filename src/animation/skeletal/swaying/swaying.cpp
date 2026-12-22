#include "animation/skeletal/swaying/swaying.h"
#include "animation/skeletal/limbs/limbs.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

void animation::swaying_chain ( const skeleton& bones, int32_t joint, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t one : bones.order )
		if ( one == joint || ( bones.joints [ one ].parent >= 0 && out.find ( bones.joints [ one ].parent ) >= 0 ) )
			out.push ( one );

}

stock::vector3 animation::swaying_end ( const skeleton& bones, const pose& posed, int32_t joint ) {

	stock::vector3 middle;
	float children = 0.0f;

	for ( int32_t j = 0; j < bones.joints.count ( ); j++ ) {

		if ( bones.joints [ j ].parent != joint )
			continue;

		middle = middle + posed.locals [ j ].position;
		children += 1.0f;

	}

	if ( children > 0.0f )
		return middle * ( 1.0f / children );

	const stock::transform& rest = bones.joints [ joint ].rest;

	return stock::rotate ( stock::conjugate ( stock::normalize ( rest.rotation ) ), rest.position );

}

stock::vector3 animation::swaying_hold ( const sway_hold& held, const stock::list < hit_capsule >& around, stock::vector3 tip ) {

	for ( const hit_capsule& one : around ) {

		stock::vector3 near = hitboxes_closest ( one.a, one.b, tip );
		float room = stock::min ( one.radius, stock::length ( held.goal - hitboxes_closest ( one.a, one.b, held.goal ) ) );
		float away = stock::length ( tip - near );

		if ( away < room && away > SWAYING_SHORTEST )
			tip = near + ( tip - near ) * ( room / away );

	}

	stock::vector3 toward = tip - held.from;
	stock::vector3 straight = held.goal - held.from;

	if ( stock::length ( toward ) < SWAYING_SHORTEST )
		return held.goal;

	stock::quaternion turn = limbs_clamp ( limbs_between ( stock::normalize ( straight ), stock::normalize ( toward ) ), held.limit );

	return held.from + stock::rotate ( turn, straight );

}

void animation::swaying_step ( const skeleton& bones, pose& posed, const stock::transform& body, stock::vector3d origin, const sway_rule& rule, const stock::list < int32_t >& chain, const stock::list < hit_capsule >& around, float step, stock::list < sway_tip >& tips ) {

	stock::list < stock::transform > places;
	bool fresh = tips.count ( ) != chain.count ( );
	float turns = stock::tau_float * stock::max ( rule.pull, 0.0f );
	float stiff = turns * turns;
	float drag = 2.0f * stock::max ( rule.damping, 0.0f ) * turns;
	float still = 1.0f - stock::clamp ( rule.air, 0.0f, 1.0f );
	float weight = stock::clamp ( rule.weight, 0.0f, 1.0f );

	if ( fresh )
		tips.fill ( chain.count ( ), sway_tip ( ) );

	skeletons_places ( bones, posed, places );

	for ( int32_t i = 0; i < chain.count ( ); i++ ) {

		int32_t joint = chain [ i ];
		int32_t parent = bones.joints [ joint ].parent;
		stock::transform place = parent >= 0 ? stock::transform_combine ( places [ parent ], posed.locals [ joint ] ) : posed.locals [ joint ];
		stock::vector3 end = swaying_end ( bones, posed, joint );
		sway_tip& tip = tips [ i ];
		sway_hold held;

		places [ joint ] = place;
		held.from = stock::transform_point ( body, place.position );
		held.goal = stock::transform_point ( body, stock::transform_point ( place, end ) );
		held.reach = stock::length ( held.goal - held.from );
		held.limit = stock::max ( rule.limit, 0.0f );

		stock::vector3 was = { static_cast < float > ( tip.at.x - origin.x ), static_cast < float > ( tip.at.y - origin.y ), static_cast < float > ( tip.at.z - origin.z ) };

		if ( fresh || ( step > 0.0f && stock::length ( was - held.goal ) > held.reach + SWAYING_JUMP ) ) {

			was = held.goal;
			tip.speed = stock::vector3 ( );
			tip.trail = stock::vector3 ( );

		}

		stock::vector3 now = step > 0.0f ? was : held.goal - tip.trail;

		if ( step > 0.0f ) {

			stock::vector3 carried = ( held.goal - was - tip.trail ) * ( still / step );
			stock::vector3 push = ( held.goal - was ) * stiff + carried * drag + stock::vector3 { 0.0f, -SWAYING_GRAVITY * rule.gravity, 0.0f };

			now = was + ( tip.speed + push * step ) * ( step / ( 1.0f + step * drag + step * step * stiff ) );

		}

		if ( held.reach < SWAYING_SHORTEST )
			now = held.goal;
		else
			now = swaying_hold ( held, around, now );

		if ( step > 0.0f )
			tip.speed = ( now - was ) * ( 1.0f / step );

		if ( step > 0.0f || fresh ) {

			tip.trail = held.goal - now;
			tip.at = { origin.x + static_cast < double > ( now.x ), origin.y + static_cast < double > ( now.y ), origin.z + static_cast < double > ( now.z ) };

		}

		stock::quaternion facing = stock::conjugate ( stock::normalize ( body.rotation ) );
		stock::quaternion turn = limbs_part ( limbs_between ( stock::rotate ( facing, held.goal - held.from ), stock::rotate ( facing, now - held.from ) ), weight );

		limbs_turn ( bones, posed, places, joint, turn );
		places [ joint ].rotation = stock::normalize ( turn * place.rotation );

	}

}