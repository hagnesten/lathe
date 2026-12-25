#include "play/joint_lines/joint_lines.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/jointing/jointing.h"
#include "play/serving/serving.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

bool play::joint_lines ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	shared_joint link;
	joint_sketch at;

	out.clear ( );

	if ( !world::world_has ( in, one, flat ? in.types.joint_2d : in.types.joint_3d ) )
		return false;

	jointing_read ( in, one, flat, link );

	if ( link.made.kind == physics::joint_kind::GEAR ) {

		if ( !link.body.valid ( ) || !link.to.valid ( ) )
			return false;

		out.push ( drawing_place ( in, link.body ).position );
		out.push ( drawing_place ( in, link.to ).position );

		return true;

	}

	if ( !joint_lines_place ( in, link, flat, at ) )
		return false;

	world::entity within = enclosing_of ( in, link.body );

	out.push ( enclosing_seen ( in, within, link.body ).position );
	out.push ( stock::offset ( at.origin, at.second.position ) );
	out.push ( stock::offset ( at.origin, at.first.position ) );
	out.push ( stock::offset ( at.origin, at.second.position ) );

	if ( link.to.valid ( ) ) {

		out.push ( enclosing_seen ( in, within, link.to ).position );
		out.push ( stock::offset ( at.origin, at.first.position ) );

	}

	switch ( link.made.kind ) {

		case physics::joint_kind::HINGE:

			joint_lines_turn ( link.made, at, out );

			break;

		case physics::joint_kind::SLIDER:

			joint_lines_range ( link.made, at, out );

			break;

		case physics::joint_kind::WHEEL:

			bodies_ring ( at.second, { }, JOINT_LINES_SIZE, 2, at.origin, out );
			joint_lines_range ( link.made, at, out );

			break;

		case physics::joint_kind::CONE:

			joint_lines_cone ( link.made, at, out );

			break;

		case physics::joint_kind::PER_AXIS:

			joint_lines_axes ( link.made, at, out );

			break;

		case physics::joint_kind::FIXED:

			for ( int32_t i = 0; i < 4; i++ ) {

				float half = JOINT_LINES_SIZE * 0.5f;
				stock::vector3 from = { i == 0 || i == 3 ? -half : half, i < 2 ? -half : half, 0.0f };

				bodies_segment ( at.first, from, { -from.y, from.x, 0.0f }, at.origin, out );

			}

			break;

		case physics::joint_kind::BALL:

			for ( int32_t axis = 0; axis < 3; axis++ )
				bodies_ring ( at.first, { }, JOINT_LINES_SIZE * 0.5f, axis, at.origin, out );

			break;

		default:

			bodies_ring ( at.first, { }, JOINT_LINES_SIZE * 0.25f, 2, at.origin, out );
			bodies_ring ( at.second, { }, JOINT_LINES_SIZE * 0.25f, 2, at.origin, out );

			if ( link.made.axes.pose ) {

				bodies_segment ( at.first, { }, stock::rotate ( link.made.axes.pose_target, stock::vector3 { at.size, 0.0f, 0.0f } ), at.origin, out );
				bodies_segment ( at.second, { }, { at.size, 0.0f, 0.0f }, at.origin, out );

			}

			break;

	}

	joint_lines_servo ( in, one, link.made.kind, at, out );
	joint_lines_reach ( in, one, flat, out );
	enclosing_lines ( in, within, 0, out );

	return true;

}

bool play::joint_lines_place ( const world::world& in, const shared_joint& of, bool flat, joint_sketch& out ) {

	if ( !world::entities_alive ( in.entities, of.body ) || ( of.to.valid ( ) && !world::entities_alive ( in.entities, of.to ) ) )
		return false;

	physics::joint_definition made = of.made;
	physics::body ends [ 2 ];
	const world::entity which [ 2 ] = { of.to, of.body };
	jointing_record kept;
	int32_t size = 0;
	const uint8_t* saved = bodies_saved ( in, flat ? BODIES_JOINTS_2D : BODIES_JOINTS_3D, size );

	bool known = jointing_find ( saved, size / JOINTING_RECORD_BYTES, made.key, kept );

	ends [ 0 ].block = jointing_ground_block ( jointing_ground_key ( jointing_block ( in, flat, of, known ? &kept : nullptr ) ) );

	for ( int32_t i = 0; i < 2; i++ ) {

		if ( !which [ i ].valid ( ) )
			continue;

		world::placed_transform placed = enclosing_seen ( in, enclosing_of ( in, of.body ), which [ i ] );

		ends [ i ].place.position = physics::frames_split ( placed.position, ends [ i ].block );
		ends [ i ].place.rotation = stock::normalize ( placed.rotation );

	}

	if ( !known || kept.placed != of.placed ) {

		jointing_place ( in, flat, of.one, of.body, of.to, made );
		kept.hold = jointing_make ( made, ends [ 0 ], ends [ 1 ] );

	}

	out.origin = stock::precise ( ends [ 1 ].block );
	out.first = physics::pose_multiply ( physics::bodies_pose ( ends [ 0 ], ends [ 1 ].block ), { kept.hold.local_anchor_a, kept.hold.frame_a } );
	out.second = physics::pose_multiply ( ends [ 1 ].place, { kept.hold.local_anchor_b, kept.hold.frame_b } );

	return true;

}

void play::joint_lines_range ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out ) {

	bool wheel = of.kind == physics::joint_kind::WHEEL;
	float ends [ 2 ] = { of.limit ? of.lower : -at.size, of.limit ? of.upper : at.size };

	auto along = [ & ] ( float far, float across ) {

		return wheel ? stock::vector3 { far, across, 0.0f } : stock::vector3 { across, 0.0f, far };

	};

	bodies_segment ( at.first, along ( ends [ 0 ], 0.0f ), along ( ends [ 1 ], 0.0f ), at.origin, out );

	if ( of.limit )
		for ( float end : ends )
			bodies_segment ( at.first, along ( end, -at.size * 0.25f ), along ( end, at.size * 0.25f ), at.origin, out );

}

void play::joint_lines_turn ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out ) {

	bodies_segment ( at.first, { 0.0f, 0.0f, -at.size }, { 0.0f, 0.0f, at.size }, at.origin, out );
	bodies_segment ( at.second, { }, { at.size, 0.0f, 0.0f }, at.origin, out );

	if ( !of.limit ) {

		bodies_ring ( at.first, { }, at.size, 2, at.origin, out );

		return;

	}

	auto point = [ & ] ( int32_t step ) {

		float angle = of.lower + ( of.upper - of.lower ) * static_cast < float > ( step ) / static_cast < float > ( JOINT_LINES_STEPS );

		return stock::vector3 { stock::cos ( angle ) * at.size, stock::sin ( angle ) * at.size, 0.0f };

	};

	for ( int32_t step = 0; step < JOINT_LINES_STEPS; step++ )
		bodies_segment ( at.first, point ( step ), point ( step + 1 ), at.origin, out );

	bodies_segment ( at.first, { }, point ( 0 ), at.origin, out );
	bodies_segment ( at.first, { }, point ( JOINT_LINES_STEPS ), at.origin, out );

}

void play::joint_lines_servo ( const world::world& in, world::entity one, physics::joint_kind kind, const joint_sketch& at, stock::list < stock::vector3d >& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.servo );
	lathe::servo what;

	if ( !cell )
		return;

	stock::bytes_copy ( &what, cell, sizeof ( what ) );

	if ( kind == physics::joint_kind::HINGE ) {

		float angle = stock::radians ( what.target );
		stock::vector3 toward = { stock::cos ( angle ), stock::sin ( angle ), 0.0f };

		bodies_segment ( at.first, toward * at.size, toward * ( at.size * 1.5f ), at.origin, out );

	} else if ( kind == physics::joint_kind::SLIDER )
		bodies_segment ( at.first, { -at.size * 0.5f, 0.0f, what.target }, { at.size * 0.5f, 0.0f, what.target }, at.origin, out );

}

void play::joint_lines_reach ( const world::world& in, world::entity one, bool flat, stock::list < stock::vector3d >& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.servo_reach );
	lathe::servo_reach what;
	physics::arm_goal goal;
	physics::pose at;

	if ( !cell )
		return;

	stock::bytes_copy ( &what, cell, sizeof ( what ) );

	if ( !what.on || !serving_aim ( in, what, enclosing_of ( in, one ), { }, flat, goal ) )
		return;

	world::placed_transform placed = enclosing_place ( in, one );
	stock::vector3d tip = stock::offset ( placed.position, stock::rotate ( placed.rotation, stock::vector3 { what.tip.x, what.tip.y, flat ? 0.0f : what.tip.z } * placed.scale ) );

	out.push ( tip );
	out.push ( { goal.place.x, goal.place.y, goal.place.z } );
	at.position = goal.place;

	for ( int32_t axis = 0; axis < 3; axis++ )
		bodies_ring ( at, { }, JOINT_LINES_SIZE * 0.25f, axis, { }, out );

}

void play::joint_lines_cone ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out ) {

	const stock::vector3 tip = { 0.0f, 0.0f, at.size * 2.0f };

	auto rim = [ & ] ( int32_t step ) {

		float around = 2.0f * stock::pi_float * static_cast < float > ( step ) / static_cast < float > ( JOINT_LINES_STEPS );
		stock::vector3 swing = { of.axes.swing [ 0 ] * stock::cos ( around ), of.axes.swing [ 1 ] * stock::sin ( around ), 0.0f };
		float angle = stock::length ( swing );

		return angle > 0.0f ? stock::rotate ( stock::axis_angle ( swing / angle, angle ), tip ) : tip;

	};

	for ( int32_t step = 0; step < JOINT_LINES_STEPS; step++ ) {

		bodies_segment ( at.first, rim ( step ), rim ( step + 1 ), at.origin, out );

		if ( step % ( JOINT_LINES_STEPS / 4 ) == 0 )
			bodies_segment ( at.first, { }, rim ( step ), at.origin, out );

	}

	bodies_segment ( at.second, { }, tip, at.origin, out );

}

void play::joint_lines_axes ( const physics::joint_traits& of, const joint_sketch& at, stock::list < stock::vector3d >& out ) {

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		if ( of.axes.move [ axis ] == physics::axis_hold::HELD )
			continue;

		bool ranged = of.axes.move [ axis ] == physics::axis_hold::RANGED;
		float low = ranged ? of.axes.move_low [ axis ] : -at.size;
		float high = ranged ? of.axes.move_high [ axis ] : at.size;

		auto along = [ & ] ( float far ) {

			return axis == 0 ? stock::vector3 { far, 0.0f, 0.0f } : axis == 1 ? stock::vector3 { 0.0f, far, 0.0f } : stock::vector3 { 0.0f, 0.0f, far };

		};

		bodies_segment ( at.first, along ( low ), along ( high ), at.origin, out );

	}

	if ( of.axes.turn [ 0 ] == physics::axis_hold::RANGED || of.axes.turn [ 1 ] == physics::axis_hold::RANGED )
		joint_lines_cone ( of, at, out );

	if ( of.axes.turn [ 2 ] != physics::axis_hold::HELD )
		joint_lines_turn ( of, at, out );

}