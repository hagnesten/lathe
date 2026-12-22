#include "animation/skeletal/striding/striding.h"
#include "animation/skeletal/limbs/limbs.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void animation::striding_feet ( const skeleton& bones, stock::list < int32_t >& out ) {

	pose rest;
	stock::list < stock::transform > places;
	stock::list < bool > held;
	float low = 0.0f;
	float high = 0.0f;
	bool first = true;

	out.clear ( );
	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, places );
	held.resize ( bones.joints.count ( ) );

	for ( int32_t joint : bones.skinned ) {

		float y = places [ joint ].position.y;

		low = first ? y : stock::min ( low, y );
		high = first ? y : stock::max ( high, y );
		first = false;

		if ( bones.joints [ joint ].parent >= 0 )
			held [ bones.joints [ joint ].parent ] = true;

	}

	for ( int32_t joint : bones.skinned )
		if ( !held [ joint ] && places [ joint ].position.y <= low + ( high - low ) * STRIDING_LOW && out.count ( ) < STRIDING_FEET_MOST )
			out.push ( joint );

}

bool animation::striding_plan ( const skeleton& bones, const stock::list < int32_t >& feet, int32_t groups, stride_plan& out ) {

	pose rest;
	stock::list < stock::transform > places;

	out = stride_plan ( );

	if ( feet.count ( ) < STRIDING_FEET_LEAST || feet.count ( ) > STRIDING_FEET_MOST )
		return false;

	skeletons_rest ( bones, rest );
	skeletons_places ( bones, rest, places );

	for ( int32_t foot : feet ) {

		if ( foot < 0 || foot >= bones.joints.count ( ) || feet.find ( foot ) != out.limbs.count ( ) )
			return false;

		stride_limb limb = striding_limb ( bones, places, feet, foot );

		if ( limb.top < 0 || limb.top == limb.end )
			return false;

		out.length += limb.length / static_cast < float > ( feet.count ( ) );
		out.limbs.push ( limb );

	}

	int32_t shared = bones.joints [ out.limbs [ 0 ].top ].parent;
	bool holds = false;

	while ( shared >= 0 && !holds ) {

		holds = true;

		for ( const stride_limb& limb : out.limbs )
			holds = holds && skeletons_above ( bones, shared, limb.top );

		if ( !holds )
			shared = bones.joints [ shared ].parent;

	}

	out.body = shared;
	striding_groups ( groups, out );

	return shared >= 0;

}

animation::stride_limb animation::striding_limb ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < int32_t >& feet, int32_t foot ) {

	stride_limb made;
	int32_t top = foot;

	for ( int32_t parent = bones.joints [ foot ].parent; parent >= 0; parent = bones.joints [ parent ].parent ) {

		bool shared = false;

		for ( int32_t other : feet )
			shared = shared || ( other != foot && skeletons_above ( bones, parent, other ) );

		if ( shared )
			break;

		top = parent;

	}

	made.end = foot;
	made.top = top;
	made.height = places [ foot ].position.y;
	made.home = { places [ foot ].position.x, 0.0f, places [ foot ].position.z };

	if ( top == foot )
		return made;

	stock::vector3 whole = places [ foot ].position - places [ top ].position;
	float far = stock::length ( whole );
	stock::vector3 along = far > STRIDING_SHORTEST ? whole / far : stock::vector3 { 0.0f, -1.0f, 0.0f };
	float best = -1.0f;

	for ( int32_t joint = foot; joint != top; joint = bones.joints [ joint ].parent ) {

		int32_t parent = bones.joints [ joint ].parent;

		made.length += stock::length ( places [ joint ].position - places [ parent ].position );

		if ( parent == top )
			continue;

		stock::vector3 apart = places [ parent ].position - places [ top ].position;
		float down = stock::dot ( apart, along );
		float out = stock::length ( apart - along * down ) + far * STRIDING_CENTER * ( 1.0f - stock::abs ( 2.0f * down / stock::max ( far, STRIDING_SHORTEST ) - 1.0f ) );

		if ( stock::length ( apart ) > STRIDING_SHORTEST && out > best ) {

			best = out;
			made.middle = parent;

		}

	}

	return made;

}

void animation::striding_groups ( int32_t groups, stride_plan& into ) {

	int32_t used = stock::clamp ( groups, 1, STRIDING_GROUPS_MOST );

	for ( stride_limb& limb : into.limbs ) {

		bool right = limb.home.x < 0.0f;
		int32_t rank = 0;

		for ( const stride_limb& other : into.limbs )
			if ( &other != &limb && ( other.home.x < 0.0f ) == right && ( other.home.z > limb.home.z || ( other.home.z == limb.home.z && &other < &limb ) ) )
				rank++;

		limb.group = ( rank + ( right ? used / 2 : 0 ) ) % used;

	}

}

void animation::striding_read ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_state& state, float step, stride_reading& out ) {

	bool known = state.legs.count ( ) == plan.limbs.count ( );
	float size = stock::abs ( body.scale.y );
	float turns = static_cast < float > ( stock::max ( stock::clamp ( rule.groups, 1, STRIDING_GROUPS_MOST ), 2 ) - 1 );

	out.stride = rule.stride > 0.0f ? rule.stride : plan.length * size * STRIDING_STRIDE_SHARE;
	out.lift = rule.lift > 0.0f ? rule.lift : plan.length * size * STRIDING_LIFT_SHARE;
	out.up = stock::rotate ( body.rotation, { 0.0f, 1.0f, 0.0f } );
	out.speed = 0.0f;
	out.homes.clear ( );
	out.leads.clear ( );

	for ( int32_t l = 0; l < plan.limbs.count ( ); l++ ) {

		stock::vector3d home = striding_to_world ( body, plan.limbs [ l ].home );
		stock::vector3 moved = known && step > 0.0f ? striding_apart ( home, state.legs [ l ].home ) / step : stock::vector3 ( );

		if ( stock::length ( moved ) * step > out.stride * STRIDING_LOST )
			moved = stock::vector3 ( );

		moved = moved - out.up * stock::dot ( moved, out.up );
		out.homes.push ( home );
		out.leads.push ( moved );
		out.speed = stock::max ( out.speed, stock::length ( moved ) );

	}

	out.time = stock::max ( rule.time, STRIDING_SHORTEST );

	if ( out.speed * out.time * turns > out.stride * STRIDING_HURRY )
		out.time = out.stride * STRIDING_HURRY / ( out.speed * turns );

	out.wait = stock::max ( out.stride - out.speed * out.time * turns, out.stride * STRIDING_TIDY * 0.5f );

	if ( out.speed < out.stride * STRIDING_TIDY )
		out.wait = out.stride * STRIDING_TIDY;

	for ( int32_t l = 0; l < out.leads.count ( ); l++ ) {

		float part = known ? state.legs [ l ].part : 0.0f;
		float left = out.time * ( part < 1.0f ? 1.0f - part : 1.0f );

		out.leads [ l ] = out.leads [ l ] * ( left + out.time * turns * 0.5f );

	}

}

void animation::striding_carry ( const stride_reading& reading, stride_state& state ) {

	for ( int32_t l = 0; l < state.legs.count ( ) && l < reading.homes.count ( ); l++ ) {

		stride_leg& leg = state.legs [ l ];
		stock::vector3d moved = reading.homes [ l ] - leg.home;

		leg.planted = leg.planted + moved;
		leg.from = leg.from + moved;
		leg.home = reading.homes [ l ];

	}

}

stock::vector3d animation::striding_aim ( const stride_reading& reading, const stride_state& state, int32_t leg ) {

	if ( state.legs.count ( ) != reading.homes.count ( ) )
		return reading.homes [ leg ];

	stock::vector3 lead = reading.leads [ leg ];

	return reading.homes [ leg ] + stock::vector3d { static_cast < double > ( lead.x ), static_cast < double > ( lead.y ), static_cast < double > ( lead.z ) };

}

void animation::striding_step ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_reading& reading, const stock::list < stride_ground >& grounds, float step, stride_state& state, stock::list < int32_t >& landed ) {

	int32_t count = plan.limbs.count ( );
	bool fresh = state.legs.count ( ) != count;
	stock::list < float > behind;
	stock::list < bool > wants;

	landed.clear ( );

	if ( fresh ) {

		state = stride_state ( );
		state.legs.resize ( count );

	}

	for ( int32_t l = 0; l < count; l++ ) {

		stride_leg& leg = state.legs [ l ];
		stock::vector3 apart = striding_apart ( leg.planted, reading.homes [ l ] );
		float fall = stock::dot ( apart, reading.up );
		float far = stock::length ( apart - reading.up * fall );

		if ( fresh || stock::length ( apart ) > reading.stride * STRIDING_LOST + plan.limbs [ l ].length * stock::abs ( body.scale.y ) ) {

			leg.planted = grounds [ l ].point;
			leg.from = leg.planted;
			leg.up = grounds [ l ].up;
			leg.part = 1.0f;
			far = 0.0f;

		} else if ( leg.part < 1.0f ) {

			float before = leg.part;

			leg.part = stock::min ( before + step / reading.time, 1.0f );
			leg.up = stock::normalize ( leg.up + ( grounds [ l ].up - leg.up ) * ( ( leg.part - before ) / ( 1.0f - before ) ) );
			leg.planted = grounds [ l ].point;
			far = 0.0f;

			if ( leg.part >= 1.0f && grounds [ l ].hit )
				landed.push ( l );

		}

		behind.push ( far );
		wants.push ( far > reading.wait );
		leg.home = reading.homes [ l ];

	}

	if ( step > 0.0f && !fresh )
		striding_start ( plan, reading, behind, wants, state );

	striding_settle ( plan, rule, body, fresh ? 1.0f : rule.settle > 0.0f ? 1.0f - stock::exp ( -step / rule.settle ) : 1.0f, state );

}

void animation::striding_start ( const stride_plan& plan, const stride_reading& reading, const stock::list < float >& behind, const stock::list < bool >& wants, stride_state& state ) {

	int32_t group = -1;
	bool moving = false;
	float most = 0.0f;

	for ( const stride_leg& leg : state.legs )
		moving = moving || leg.part < 1.0f;

	for ( int32_t l = 0; l < state.legs.count ( ) && !moving; l++ ) {

		if ( !wants [ l ] || behind [ l ] <= most )
			continue;

		most = behind [ l ];
		group = plan.limbs [ l ].group;

	}

	for ( int32_t l = 0; l < state.legs.count ( ); l++ ) {

		bool turn = plan.limbs [ l ].group == group && behind [ l ] > reading.stride * STRIDING_TIDY * 0.5f;
		bool late = behind [ l ] > reading.stride * STRIDING_LATE;

		if ( state.legs [ l ].part < 1.0f || ( !turn && !late ) )
			continue;

		state.legs [ l ].from = state.legs [ l ].planted;
		state.legs [ l ].part = 0.0f;

	}

}

void animation::striding_settle ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, float share, stride_state& state ) {

	float count = static_cast < float > ( plan.limbs.count ( ) );
	stock::list < stock::vector3 > stood;
	stock::vector3 middle;
	float xx = 0.0f;
	float xz = 0.0f;
	float zz = 0.0f;
	float xy = 0.0f;
	float zy = 0.0f;

	for ( int32_t l = 0; l < plan.limbs.count ( ); l++ ) {

		stock::vector3 at = striding_to_model ( body, state.legs [ l ].planted );

		stood.push ( { plan.limbs [ l ].home.x, at.y, plan.limbs [ l ].home.z } );
		middle = middle + stood [ l ] / count;

	}

	for ( const stock::vector3& at : stood ) {

		stock::vector3 off = at - middle;

		xx += off.x * off.x;
		xz += off.x * off.z;
		zz += off.z * off.z;
		xy += off.x * off.y;
		zy += off.z * off.y;

	}

	float firm = plan.length * plan.length * STRIDING_FIRM * count;
	float tilt = plan.limbs.count ( ) > STRIDING_FEET_LEAST ? rule.tilt : 0.0f;

	xx += firm;
	zz += firm;

	float whole = xx * zz - xz * xz;
	float along_x = whole > STRIDING_SHORTEST ? ( xy * zz - zy * xz ) / whole : 0.0f;
	float along_z = whole > STRIDING_SHORTEST ? ( zy * xx - xy * xz ) / whole : 0.0f;
	stride_lean& lean = state.lean;

	along_x = stock::clamp ( along_x, -STRIDING_SLOPE_MOST, STRIDING_SLOPE_MOST ) * tilt;
	along_z = stock::clamp ( along_z, -STRIDING_SLOPE_MOST, STRIDING_SLOPE_MOST ) * tilt;
	lean.rise += ( middle.y * rule.ride - lean.rise ) * share;
	lean.along_x += ( along_x - lean.along_x ) * share;
	lean.along_z += ( along_z - lean.along_z ) * share;

}

bool animation::striding_lay ( const skeleton& bones, const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_reading& reading, const stride_state& state, pose& posed ) {

	stock::list < stock::transform > places;
	float weight = stock::clamp ( rule.weight, 0.0f, 1.0f );

	if ( !( weight > 0.0f ) || state.legs.count ( ) != plan.limbs.count ( ) || !skeletons_fits ( bones, posed ) )
		return false;

	skeletons_places ( bones, posed, places );

	stock::list < stock::transform > before = posed.locals;
	stock::list < stock::transform > feet;

	for ( int32_t l = 0; l < plan.limbs.count ( ); l++ ) {

		stock::vector3 up = stock::rotate ( stock::conjugate ( stock::normalize ( body.rotation ) ), state.legs [ l ].up );
		stock::transform foot;

		foot.position = striding_to_model ( body, striding_foot ( reading, state.legs [ l ] ) ) + up * plan.limbs [ l ].height;
		foot.rotation = limbs_between ( { 0.0f, 1.0f, 0.0f }, up ) * places [ plan.limbs [ l ].end ].rotation;
		feet.push ( foot );

	}

	striding_ride ( bones, plan, state, posed );
	striding_lower ( bones, plan, feet, stock::clamp ( rule.ride, 0.0f, 1.0f ), posed );

	for ( int32_t l = 0; l < plan.limbs.count ( ); l++ )
		limbs_bend ( bones, posed, { .top = plan.limbs [ l ].top, .middle = plan.limbs [ l ].middle, .end = plan.limbs [ l ].end }, feet [ l ].position, rule.pole, feet [ l ].rotation );


	for ( int32_t j = 0; weight < 1.0f && j < before.count ( ); j++ ) {

		posed.locals [ j ].position = before [ j ].position + ( posed.locals [ j ].position - before [ j ].position ) * weight;
		posed.locals [ j ].rotation = stock::nlerp ( before [ j ].rotation, posed.locals [ j ].rotation, weight );

	}

	return true;

}

void animation::striding_lower ( const skeleton& bones, const stride_plan& plan, const stock::list < stock::transform >& feet, float share, pose& posed ) {

	stock::list < stock::transform > places;
	float drop = 0.0f;

	skeletons_places ( bones, posed, places );

	for ( int32_t l = 0; l < plan.limbs.count ( ); l++ ) {

		const stride_limb& limb = plan.limbs [ l ];
		stock::vector3 top = places [ limb.top ].position;
		stock::vector3 knee = limb.middle >= 0 ? places [ limb.middle ].position : top;
		stock::vector3 apart = top - feet [ l ].position;
		float reach = ( stock::length ( knee - top ) + stock::length ( places [ limb.end ].position - knee ) ) * STRIDING_STRAIGHT;
		float high = stock::sqrt ( stock::max ( reach * reach - apart.x * apart.x - apart.z * apart.z, 0.0f ) );

		drop = stock::max ( drop, stock::min ( apart.y - high, reach * 0.5f ) );

	}

	if ( drop > 0.0f )
		striding_move ( bones, places, plan.body, { 0.0f, -drop * share, 0.0f }, posed );

}

void animation::striding_move ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint, stock::vector3 by, pose& posed ) {

	int32_t parent = bones.joints [ joint ].parent;
	stock::transform above = parent >= 0 ? places [ parent ] : stock::transform ( );
	stock::vector3 moved = stock::rotate ( stock::conjugate ( above.rotation ), by );

	posed.locals [ joint ].position = posed.locals [ joint ].position + stock::vector3 {

		stock::abs ( above.scale.x ) > STRIDING_SHORTEST ? moved.x / above.scale.x : moved.x,
		stock::abs ( above.scale.y ) > STRIDING_SHORTEST ? moved.y / above.scale.y : moved.y,
		stock::abs ( above.scale.z ) > STRIDING_SHORTEST ? moved.z / above.scale.z : moved.z

	};

}

void animation::striding_ride ( const skeleton& bones, const stride_plan& plan, const stride_state& state, pose& posed ) {

	stock::list < stock::transform > places;
	stock::vector3 middle;

	skeletons_places ( bones, posed, places );

	for ( const stride_limb& limb : plan.limbs )
		middle = middle + limb.home / static_cast < float > ( plan.limbs.count ( ) );

	stock::quaternion turn = limbs_between ( { 0.0f, 1.0f, 0.0f }, stock::normalize ( stock::vector3 { -state.lean.along_x, 1.0f, -state.lean.along_z } ) );
	stock::vector3 wanted = middle + stock::rotate ( turn, places [ plan.body ].position - middle ) + stock::vector3 { 0.0f, state.lean.rise, 0.0f };

	striding_move ( bones, places, plan.body, wanted - places [ plan.body ].position, posed );
	limbs_turn ( bones, posed, places, plan.body, turn );

}

stock::vector3d animation::striding_foot ( const stride_reading& reading, const stride_leg& one ) {

	if ( one.part >= 1.0f )
		return one.planted;

	stock::vector3 whole = striding_apart ( one.planted, one.from );
	float climb = stock::dot ( whole, reading.up );
	stock::vector3 across = whole - reading.up * climb;
	float rising = climb > 0.0f ? stock::min ( one.part * 1.6f, 1.0f ) : stock::max ( ( one.part - 0.375f ) * 1.6f, 0.0f );
	float lift = reading.lift * 4.0f * one.part * ( 1.0f - one.part ) + climb * stock::smoothstep ( 0.0f, 1.0f, rising );
	stock::vector3 moved = across * stock::smoothstep ( 0.0f, 1.0f, one.part ) + reading.up * lift;

	return one.from + stock::vector3d { static_cast < double > ( moved.x ), static_cast < double > ( moved.y ), static_cast < double > ( moved.z ) };

}

stock::vector3 animation::striding_apart ( stock::vector3d to, stock::vector3d from ) {

	return { static_cast < float > ( to.x - from.x ), static_cast < float > ( to.y - from.y ), static_cast < float > ( to.z - from.z ) };

}

stock::vector3 animation::striding_to_model ( const stride_body& body, stock::vector3d point ) {

	stock::vector3 turned = stock::rotate ( stock::conjugate ( stock::normalize ( body.rotation ) ), striding_apart ( point, body.origin ) );

	return {

		stock::abs ( body.scale.x ) > STRIDING_SHORTEST ? turned.x / body.scale.x : turned.x,
		stock::abs ( body.scale.y ) > STRIDING_SHORTEST ? turned.y / body.scale.y : turned.y,
		stock::abs ( body.scale.z ) > STRIDING_SHORTEST ? turned.z / body.scale.z : turned.z

	};

}

stock::vector3d animation::striding_to_world ( const stride_body& body, stock::vector3 point ) {

	stock::vector3 turned = stock::rotate ( stock::normalize ( body.rotation ), point * body.scale );

	return { body.origin.x + static_cast < double > ( turned.x ), body.origin.y + static_cast < double > ( turned.y ), body.origin.z + static_cast < double > ( turned.z ) };

}