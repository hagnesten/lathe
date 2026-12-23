#include "play/serving/serving.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/jointing/jointing.h"
#include "play/moving/moving.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::serving_read ( const world::world& in, world::entity one, shared_joint& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.servo );
	physics::joint_definition& made = out.made;
	bool turns = made.kind == physics::joint_kind::HINGE;

	made.settled = made.exact;

	if ( !cell || !( turns || made.kind == physics::joint_kind::SLIDER ) )
		return;

	lathe::servo what;

	stock::bytes_copy ( &what, cell, sizeof ( what ) );
	out.set = stock::hash_bytes ( &what, sizeof ( what ), out.set );
	made.exact = true;
	made.settled = true;
	made.motor = false;
	made.drive.on = what.hertz > 0.0f;
	made.drive.lifts = what.lift;
	made.drive.hertz = what.hertz;
	made.drive.damping = what.damping;
	made.drive.most = what.strength > 0.0f ? what.strength : FRAMES_HUGE;
	made.drive.target = turns ? stock::radians ( what.goal ) : what.goal;

}

void play::serving_run ( world::world& in, shared_space& of, float step ) {

	stock::list < world::entity > reaching;

	moving_gather ( in, in.types.servo_reach, reaching );

	for ( world::entity one : reaching )
		serving_reach ( in, of, one );

	for ( const shared_joint& one : of.joints )
		if ( one.joint != SPACE_NONE && of.space.joints [ one.joint ].drive.on )
			serving_move ( in, of, one, step );

}

void play::serving_reach ( world::world& in, shared_space& of, world::entity one ) {

	lathe::servo_reach what;
	physics::arm_goal goal;
	physics::arm arm;
	stock::list < int32_t > joints;
	int32_t body = sharing_find ( of, one );

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.servo_reach ), sizeof ( what ) );

	if ( body == SPACE_NONE || !what.on || !serving_aim ( in, what, enclosing_of ( in, one ), of.space.bodies [ body ].block, of.flat, goal ) )
		return;

	const physics::pose& from = of.space.bodies [ body ].place;
	stock::vector3 tip = stock::vector3 { what.tip.x, what.tip.y, of.flat ? 0.0f : what.tip.z } * drawing_place ( in, one ).scale;

	arm.tip = physics::pose_point ( from, tip );
	arm.facing = from.rotation;
	serving_arm ( of, body, arm, joints );

	float left = stock::length ( goal.place - arm.tip );

	if ( stock::abs ( left - what.left ) > SERVING_SAME ) {

		what.left = left;
		stock::bytes_copy ( world::world_write ( in, one, in.types.servo_reach ), &what, sizeof ( what ) );

	}

	physics::arms_reach ( arm, goal );

	for ( const shared_joint& each : of.joints )
		for ( int32_t i = 0; i < joints.count ( ); i++ )
			if ( joints [ i ] == each.joint )
				serving_target ( in, each.one, arm.links [ i ].slides ? arm.links [ i ].at : stock::degrees ( arm.links [ i ].at ) );

}

bool play::serving_aim ( const world::world& in, const lathe::servo_reach& what, world::entity within, stock::vector3 block, bool flat, physics::arm_goal& out ) {

	world::entity to;

	stock::bytes_copy ( &to, &what.to, 8 );
	out.place = stock::vector3 { what.goal.x, what.goal.y, what.goal.z } - ( to.valid ( ) ? stock::vector3 ( ) : block );

	if ( to.valid ( ) ) {

		if ( !world::entities_alive ( in.entities, to ) )
			return false;

		world::placed_transform placed = enclosing_seen ( in, within, to );

		out.facing = stock::normalize ( placed.rotation );
		out.place = stock::relative ( placed.position, stock::precise ( block ) ) + stock::rotate ( out.facing, out.place * placed.scale );

	}

	out.turns = what.turns;

	if ( flat )
		out.place.z = 0.0f;

	return true;

}

void play::serving_arm ( const shared_space& of, int32_t body, physics::arm& out, stock::list < int32_t >& joints ) {

	stock::vector3 block = of.space.bodies [ body ].block;

	for ( int32_t passed = 0; passed < of.joints.count ( ); passed++ ) {

		int32_t held = serving_holder ( of, body );

		if ( held == SPACE_NONE )
			return;

		const physics::joint& joint = of.space.joints [ held ];
		const physics::body& holder = of.space.bodies [ joint.a ];

		if ( joint.drive.on ) {

			physics::arm_link& link = out.links.emplace ( );

			joints.push ( held );
			link.slides = joint.kind == physics::joint_kind::SLIDER;
			link.anchor = physics::pose_point ( physics::bodies_pose ( of.space.bodies [ body ], block ), joint.local_anchor_b );
			link.axis = stock::rotate ( holder.place.rotation * joint.frame_a, { 0.0f, 0.0f, 1.0f } );
			link.at = jointing_moved ( of.space, joint );
			link.at = link.slides ? link.at : stock::radians ( link.at );
			link.limit = joint.limit;
			link.lower = joint.lower;
			link.upper = joint.upper;

		}

		body = joint.a;

		if ( holder.kind != physics::body_kind::DYNAMIC )
			return;

	}

}

int32_t play::serving_holder ( const shared_space& of, int32_t body ) {

	for ( const shared_joint& one : of.joints )
		if ( one.joint != SPACE_NONE && one.made.kind != physics::joint_kind::GEAR && of.space.joints [ one.joint ].b == body )
			return one.joint;

	return SPACE_NONE;

}

void play::serving_target ( world::world& in, world::entity one, float target ) {

	lathe::servo what;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.servo ), sizeof ( what ) );

	if ( stock::abs ( what.target - target ) <= SERVING_SAME )
		return;

	what.target = target;
	stock::bytes_copy ( world::world_write ( in, one, in.types.servo ), &what, sizeof ( what ) );

}

void play::serving_move ( world::world& in, shared_space& of, const shared_joint& one, float step ) {

	lathe::servo what;
	physics::joint& joint = of.space.joints [ one.joint ];
	bool turns = joint.kind == physics::joint_kind::HINGE;

	stock::bytes_copy ( &what, world::world_read ( in, one.one, in.types.servo ), sizeof ( what ) );

	float before = what.started ? what.goal : jointing_moved ( of.space, joint );
	float far = what.speed > 0.0f ? what.speed * step : FRAMES_HUGE;
	float goal = before + stock::clamp ( what.target - before, -far, far );

	if ( joint.limit )
		goal = stock::clamp ( goal, turns ? stock::degrees ( joint.lower ) : joint.lower, turns ? stock::degrees ( joint.upper ) : joint.upper );

	joint.drive.target = turns ? stock::radians ( goal ) : goal;

	if ( what.started && goal == what.goal )
		return;

	what.started = true;
	what.goal = goal;
	stock::bytes_copy ( world::world_write ( in, one.one, in.types.servo ), &what, sizeof ( what ) );
	physics::space_wake ( of.space, joint.a );
	physics::space_wake ( of.space, joint.b );

}