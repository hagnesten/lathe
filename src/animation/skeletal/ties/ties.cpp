#include "animation/skeletal/ties/ties.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

bool animation::ties_solve ( const skeleton& bones, pose& posed, const tie_rule& rule ) {

	int32_t count = bones.joints.count ( );

	if ( rule.joint < 0 || rule.joint >= count || rule.source >= count || rule.source == rule.joint || !( rule.weight > 0.0f ) || !skeletons_fits ( bones, posed ) )
		return false;

	if ( rule.kind == TIES_FOLLOW )
		return ties_follow ( bones, posed, rule );

	if ( rule.kind == TIES_POINT )
		return ties_point ( bones, posed, rule );

	return rule.kind == TIES_TWIST && ties_twist ( bones, posed, rule );

}

stock::transform animation::ties_source ( const stock::list < stock::transform >& places, const tie_rule& rule ) {

	return rule.source >= 0 ? places [ rule.source ] : rule.place;

}

bool animation::ties_follow ( const skeleton& bones, pose& posed, const tie_rule& rule ) {

	stock::list < stock::transform > places;
	stock::transform beside;
	int32_t parent = bones.joints [ rule.joint ].parent;
	float weight = stock::min ( rule.weight, 1.0f );

	skeletons_places ( bones, posed, places );

	stock::transform source = ties_source ( places, rule );

	if ( rule.keep && rule.source >= 0 ) {

		pose rest;
		stock::list < stock::transform > resting;

		skeletons_rest ( bones, rest );
		skeletons_places ( bones, rest, resting );
		beside.position = stock::transform_point ( stock::transform_inverse ( resting [ rule.source ] ), resting [ rule.joint ].position );
		beside.rotation = stock::normalize ( stock::conjugate ( resting [ rule.source ].rotation ) * resting [ rule.joint ].rotation );

	}

	const stock::transform& here = places [ rule.joint ];
	stock::vector3 wanted = stock::transform_point ( source, beside.position + rule.offset );
	stock::quaternion facing = stock::normalize ( source.rotation * beside.rotation * rule.turned );
	stock::vector3 moved = here.position + ( wanted - here.position ) * rule.across * weight;
	stock::quaternion turned = stock::slerp ( here.rotation, facing, stock::clamp ( rule.turn, 0.0f, 1.0f ) * weight );
	stock::transform above = parent >= 0 ? places [ parent ] : stock::transform ( );

	posed.locals [ rule.joint ].position = stock::transform_point ( stock::transform_inverse ( above ), moved );
	posed.locals [ rule.joint ].rotation = stock::normalize ( stock::conjugate ( above.rotation ) * turned );

	return true;

}

bool animation::ties_point ( const skeleton& bones, pose& posed, const tie_rule& rule ) {

	stock::list < stock::transform > places;
	int32_t parent = bones.joints [ rule.joint ].parent;

	skeletons_places ( bones, posed, places );

	const stock::transform& here = places [ rule.joint ];
	stock::vector3 toward = stock::transform_point ( ties_source ( places, rule ), rule.offset ) - here.position;

	if ( stock::length ( toward ) < TIES_SHORTEST || stock::length ( rule.axis ) < TIES_SHORTEST )
		return false;

	stock::vector3 along = stock::normalize ( toward );
	stock::quaternion turned = stock::normalize ( stock::rotation_between ( stock::rotate ( here.rotation, stock::normalize ( rule.axis ) ), along ) * here.rotation );

	if ( stock::length ( rule.up ) >= TIES_SHORTEST ) {

		const stock::vector3 sky = { 0.0f, 1.0f, 0.0f };
		stock::vector3 side = stock::rotate ( turned, stock::normalize ( rule.up ) );
		stock::vector3 from = side - along * stock::dot ( side, along );
		stock::vector3 to = sky - along * stock::dot ( sky, along );

		if ( stock::length ( from ) >= TIES_SHORTEST && stock::length ( to ) >= TIES_SHORTEST ) {

			from = stock::normalize ( from );
			to = stock::normalize ( to );
			turned = stock::normalize ( stock::axis_angle ( along, stock::atan2 ( stock::dot ( stock::cross ( from, to ), along ), stock::dot ( from, to ) ) ) * turned );

		}

	}

	turned = stock::slerp ( here.rotation, turned * rule.turned, stock::clamp ( rule.turn, 0.0f, 1.0f ) * stock::min ( rule.weight, 1.0f ) );
	posed.locals [ rule.joint ].rotation = stock::normalize ( stock::conjugate ( parent >= 0 ? places [ parent ].rotation : stock::quaternion ( ) ) * turned );

	return true;

}

bool animation::ties_twist ( const skeleton& bones, pose& posed, const tie_rule& rule ) {

	if ( rule.source < 0 || stock::length ( rule.axis ) < TIES_SHORTEST )
		return false;

	pose rest;
	stock::list < stock::transform > resting;
	stock::vector3 axis = stock::normalize ( rule.axis );

	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, resting );

	stock::vector3 along = stock::rotate ( stock::conjugate ( resting [ rule.source ].rotation ) * resting [ rule.joint ].rotation, axis );
	float angle = ties_twist_angle ( stock::conjugate ( rest.locals [ rule.source ].rotation ) * posed.locals [ rule.source ].rotation, along );

	posed.locals [ rule.joint ].rotation = stock::normalize ( posed.locals [ rule.joint ].rotation * stock::axis_angle ( axis, angle * stock::clamp ( rule.turn, -1.0f, 1.0f ) * stock::min ( rule.weight, 1.0f ) ) );

	return true;

}

float animation::ties_twist_angle ( stock::quaternion turn, stock::vector3 axis ) {

	float along = turn.x * axis.x + turn.y * axis.y + turn.z * axis.z;
	float sign = turn.w < 0.0f ? -1.0f : 1.0f;

	if ( stock::abs ( along ) < TIES_SHORTEST && stock::abs ( turn.w ) < TIES_SHORTEST )
		return 0.0f;

	return 2.0f * stock::atan2 ( along * sign, turn.w * sign );

}