#include "animation/skeletal/muscles/muscles.h"
#include "physics/geometry/frames/frames.h"
#include "stock/math/scalar/scalar.h"

void animation::muscles_drive ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, int32_t frame, uint64_t key, float muscle, float carry, float step ) {

	stock::list < muscles_goal > goals;

	if ( wanted.bodies.count ( ) != plan.parts.count ( ) || bodies.count ( ) != plan.parts.count ( ) )
		return;

	muscles_hold hold = muscles_carried ( space, plan, wanted, bodies, carry, step );

	muscles_goals ( space, plan, wanted, bodies, muscle, step, goals );

	if ( hold.body >= 0 )
		muscles_hang ( space, bodies, hold, muscles_support ( space, plan, bodies, muscle, step, hold, goals ), frame, key, carry );

	for ( int32_t pass = 0; pass < MUSCLES_PASSES; pass++ ) {

		if ( hold.body >= 0 )
			muscles_steady ( space, bodies, hold );

		for ( muscles_goal& goal : goals )
			muscles_pull ( space, plan, bodies, goal );

	}

}

void animation::muscles_goals ( const physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, float muscle, float step, stock::list < muscles_goal >& out ) {

	int32_t count = plan.parts.count ( );

	for ( int32_t p = 0; p < count; p++ ) {

		const ragdoll_part& part = plan.parts [ p ];
		float strength = muscle * part.muscle;

		if ( part.parent < 0 || part.parent >= count || !( strength > 0.0f ) )
			continue;

		const physics::body* child = physics::space_body ( space, bodies [ p ] );
		const physics::body* parent = physics::space_body ( space, bodies [ part.parent ] );

		if ( !child || !parent )
			continue;

		muscles_goal made;
		stock::quaternion relative = stock::conjugate ( wanted.bodies [ part.parent ].rotation ) * wanted.bodies [ p ].rotation;
		stock::vector3 way = muscles_way ( child->place.rotation, parent->place.rotation * relative ) * stock::min ( MUSCLES_RATE, 1.0f / step );
		stock::vector3 now = child->angular_velocity - parent->angular_velocity;

		made.part = p;
		made.block = parent->block;
		made.joint = parent->place.position + stock::rotate ( parent->place.rotation, part.anchor );
		made.spin = now + ( way - now ) * stock::min ( strength * MUSCLES_FIRM * step, 1.0f );

		if ( part.kind == RAGDOLLS_HINGE )
			made.axis = stock::normalize ( stock::rotate ( stock::normalize ( child->place.rotation * stock::conjugate ( ragdolls_frame ( part ).rotation ) ), part.axis ) );

		for ( int32_t q = 0; q < count; q++ )
			if ( const physics::body* one = physics::space_body ( space, bodies [ q ] ) )
				muscles_weigh ( *one, physics::bodies_center ( *one, made.block ) - made.joint, muscles_under ( plan, q, p ) ? made.below : made.above );

		made.left = strength * MUSCLES_STRONGEST * made.below.load * step;
		out.push ( made );

	}

}

animation::muscles_hold animation::muscles_carried ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& wanted, const stock::list < int32_t >& bodies, float carry, float step ) {

	int32_t root = 0;
	int32_t count = plan.parts.count ( );
	muscles_hold out;

	while ( root < count && plan.parts [ root ].parent >= 0 )
		root++;

	physics::body* hips = root < count ? physics::space_body ( space, bodies [ root ] ) : nullptr;

	if ( !hips || !( hips->mass > 0.0f ) || !( carry > 0.0f ) )
		return out;

	float rate = stock::min ( MUSCLES_RATE, 1.0f / step );
	float share = stock::min ( carry * MUSCLES_FIRM * step, 1.0f );

	out.body = bodies [ root ];

	stock::vector3 pull = physics::space_pull ( space, hips->frame, physics::bodies_center ( *hips, { } ), 1.0f ) * step;
	stock::vector3 up = stock::normalize ( -pull );
	stock::vector3 place = wanted.bodies [ root ].position + ( wanted.block - hips->block );
	float over = stock::max ( stock::dot ( hips->place.position - place, up ), 0.0f );
	float rising = stock::max ( stock::dot ( hips->velocity, up ), 0.0f );

	out.block = hips->block;
	out.place = place + up * over;
	out.facing = wanted.bodies [ root ].rotation;
	out.held.fill ( count, 0.0f );
	out.lift = carry * MUSCLES_LIFT * step;
	out.turn = carry * MUSCLES_SPIN * step;

	stock::vector3 change = ( ( place - hips->place.position ) * rate - hips->velocity ) * share;
	float down = -stock::dot ( change, up );
	float least = rising * share + stock::length ( pull ) * MUSCLES_SETTLE;

	out.velocity = hips->velocity + change + up * ( over > 0.0f ? stock::max ( down - least, 0.0f ) : 0.0f );
	out.spin = hips->angular_velocity + ( muscles_way ( hips->place.rotation, wanted.bodies [ root ].rotation ) * rate - hips->angular_velocity ) * share;
	out.share = stock::min ( carry * MUSCLES_LIFT / MUSCLES_WEIGHT, 1.0f );
	out.support = pull * -out.share;

	return out;

}

void animation::muscles_hang ( physics::space& space, const stock::list < int32_t >& bodies, const muscles_hold& hold, float hanging, int32_t frame, uint64_t key, float carry ) {

	muscles_side whole;
	muscles_side own;

	if ( !( hanging > 0.0f ) )
		return;

	const physics::body& hips = *physics::space_body ( space, hold.body );

	muscles_weigh ( hips, { }, own );

	for ( int32_t body : bodies )
		if ( const physics::body* one = physics::space_body ( space, body ) )
			muscles_weigh ( *one, physics::bodies_center ( *one, hold.block ) - hips.center, whole );

	float times = stock::sqrt ( whole.mass / own.mass );
	float turns = stock::sqrt ( stock::max ( muscles_turned ( whole ) / muscles_turned ( own ), 1.0f ) );
	physics::body_definition fixed;
	physics::joint_definition made;

	fixed.kind = physics::body_kind::STATIC;
	fixed.frame = frame;
	fixed.block = hold.block;
	fixed.position = hold.place;
	fixed.rotation = hold.facing;
	fixed.has_shape = false;
	fixed.key = key;

	made.kind = physics::joint_kind::PULL;
	made.a = physics::space_add_body ( space, fixed );
	made.b = hold.body;
	made.block = fixed.block;
	made.anchor = hold.place;
	made.key = key;

	for ( physics::joint_spring& spring : made.axes.move_spring ) {

		spring.on = true;
		spring.hertz = MUSCLES_HERTZ * times;
		spring.damping = times;
		spring.most = carry * MUSCLES_LIFT * hanging;

	}

	made.axes.pose = true;
	made.axes.pose_hertz = MUSCLES_HERTZ * turns;
	made.axes.pose_damping = turns;
	made.axes.pose_most = carry * MUSCLES_UPRIGHT * hanging;

	if ( physics::joint* one = physics::space_joint ( space, physics::space_add_joint ( space, made ) ) ) {

		one->local_anchor_a = { 0.0f, 0.0f, 0.0f };
		one->local_anchor_b = { 0.0f, 0.0f, 0.0f };
		one->frame_a = { };
		one->frame_b = { };

	}

}

float animation::muscles_turned ( const muscles_side& side ) {

	return ( side.inertia.columns [ 0 ].x + side.inertia.columns [ 1 ].y + side.inertia.columns [ 2 ].z ) / 3.0f;

}

float animation::muscles_support ( physics::space& space, const ragdoll_plan& plan, const stock::list < int32_t >& bodies, float muscle, float step, muscles_hold& hold, stock::list < muscles_goal >& goals ) {

	float weight = stock::length ( hold.support );
	float hanging = 0.0f;

	if ( !( weight > 0.0f ) )
		return 0.0f;

	for ( int32_t p = 0; p < plan.parts.count ( ); p++ ) {

		physics::body* one = physics::space_body ( space, bodies [ p ] );
		float held = 1.0f;

		if ( !one )
			continue;

		for ( int32_t q = p, turns = 0; q >= 0 && plan.parts [ q ].parent >= 0 && turns < RAGDOLLS_PARTS_MOST; q = plan.parts [ q ].parent, turns++ )
			held = stock::min ( held, muscle * plan.parts [ q ].muscle * MUSCLES_STRONGEST * step / weight );

		hold.held [ p ] = held;
		hanging += one->mass * ( 1.0f - held );
		one->velocity = one->velocity + hold.support * held;
		one->collider.friction *= 1.0f - held * hold.share;

		for ( muscles_goal& goal : goals )
			if ( muscles_under ( plan, p, goal.part ) )
				goal.left = stock::max ( goal.left - one->mass * stock::length ( physics::bodies_center ( *one, goal.block ) - goal.joint ) * weight * held, 0.0f );

	}

	hold.velocity = hold.velocity + hold.support;

	return hanging;

}

void animation::muscles_pull ( physics::space& space, const ragdoll_plan& plan, const stock::list < int32_t >& bodies, muscles_goal& goal ) {

	const physics::body* child = physics::space_body ( space, bodies [ goal.part ] );
	const physics::body* parent = physics::space_body ( space, bodies [ plan.parts [ goal.part ].parent ] );
	stock::vector3 change = goal.spin - ( child->angular_velocity - parent->angular_velocity );

	if ( plan.parts [ goal.part ].kind == RAGDOLLS_HINGE )
		change = goal.axis * stock::dot ( goal.axis, change );

	muscles_turn turn = muscles_share ( goal.below, goal.above, change, goal.left );

	goal.left -= turn.used;

	for ( int32_t q = 0; q < plan.parts.count ( ); q++ ) {

		physics::body* one = physics::space_body ( space, bodies [ q ] );

		if ( !one )
			continue;

		stock::vector3 spin = muscles_under ( plan, q, goal.part ) ? turn.below : turn.above;

		one->velocity = one->velocity + turn.shift + stock::cross ( spin, physics::bodies_center ( *one, goal.block ) - goal.joint );
		one->angular_velocity = one->angular_velocity + spin;

	}

}

void animation::muscles_steady ( physics::space& space, const stock::list < int32_t >& bodies, muscles_hold& hold ) {

	const physics::body& hips = *physics::space_body ( space, hold.body );
	stock::vector3 middle = hips.center;
	stock::vector3 shift = muscles_spend ( hold.velocity - hips.velocity, hold.lift );
	stock::vector3 spin = muscles_spend ( hold.spin - hips.angular_velocity, hold.turn );

	for ( int32_t p = 0; p < bodies.count ( ); p++ ) {

		physics::body* one = physics::space_body ( space, bodies [ p ] );

		if ( !one )
			continue;

		one->velocity = one->velocity + ( shift + stock::cross ( spin, physics::bodies_center ( *one, hold.block ) - middle ) ) * hold.held [ p ];
		one->angular_velocity = one->angular_velocity + spin * hold.held [ p ];

	}

}

stock::vector3 animation::muscles_spend ( stock::vector3 change, float& left ) {

	float size = stock::length ( change );
	float kept = size > left ? left / size : 1.0f;

	left = stock::max ( left - size * kept, 0.0f );

	return change * kept;

}

stock::vector3 animation::muscles_way ( stock::quaternion from, stock::quaternion to ) {

	stock::quaternion apart = stock::normalize ( to * stock::conjugate ( from ) );
	stock::vector3 axis;
	float angle = 0.0f;

	if ( apart.w < 0.0f )
		apart = { -apart.x, -apart.y, -apart.z, -apart.w };

	stock::to_axis_angle ( apart, axis, angle );

	return axis * angle;

}

bool animation::muscles_under ( const ragdoll_plan& plan, int32_t part, int32_t top ) {

	for ( int32_t turns = 0; part >= 0 && turns < RAGDOLLS_PARTS_MOST; turns++ ) {

		if ( part == top )
			return true;

		part = plan.parts [ part ].parent;

	}

	return false;

}

void animation::muscles_weigh ( const physics::body& one, stock::vector3 arm, muscles_side& into ) {

	stock::matrix3 inertia;

	if ( !stock::invert ( physics::frames_rotate_inertia ( one.inverse_inertia, one.place.rotation ), inertia ) )
		inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	float square = stock::dot ( arm, arm );

	if ( into.mass == 0.0f )
		into.inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	into.mass += one.mass;
	into.load += one.mass * stock::length ( arm );
	into.lean = into.lean + arm * one.mass;
	into.inertia = into.inertia + inertia + ( stock::diagonal ( { square, square, square } ) - stock::outer ( arm, arm ) ) * one.mass;

}

animation::muscles_turn animation::muscles_share ( const muscles_side& below, const muscles_side& above, stock::vector3 change, float most ) {

	muscles_turn out;
	float whole = below.mass + above.mass;

	if ( !( below.mass > 0.0f ) || !( above.mass > 0.0f ) )
		return out;

	stock::matrix3 lean = stock::skew ( below.lean );
	stock::matrix3 both = lean + stock::skew ( above.lean );
	stock::matrix3 inverse;

	if ( !stock::invert ( below.inertia + above.inertia + both * both * ( 1.0f / whole ), inverse ) )
		return out;

	out.above = -( inverse * ( ( below.inertia + both * lean * ( 1.0f / whole ) ) * change ) );
	out.below = out.above + change;
	out.shift = ( both * out.above + lean * change ) * ( 1.0f / whole );

	float turned = stock::length ( below.inertia * out.below + stock::cross ( below.lean, out.shift ) );
	float kept = turned > most ? most / turned : 1.0f;

	out.used = turned * kept;
	out.above = out.above * kept;
	out.below = out.below * kept;
	out.shift = out.shift * kept;

	return out;

}