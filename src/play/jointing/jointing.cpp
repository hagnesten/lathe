#include "play/jointing/jointing.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/serving/serving.h"
#include "world/events/events.h"
#include "world/resources/resources.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::jointing_enter ( world::world& in, shared_space& of ) {

	int32_t count = 0;

	jointing_gather ( in, of );

	const uint8_t* records = jointing_records ( in, of, count );

	for ( shared_joint& one : of.joints )
		if ( one.made.kind != physics::joint_kind::GEAR )
			jointing_put ( in, of, one, records, count );

	for ( shared_joint& one : of.joints )
		if ( one.made.kind == physics::joint_kind::GEAR )
			jointing_put ( in, of, one, records, count );

	jointing_wake_left ( of, records, count );

}

void play::jointing_leave ( world::world& in, shared_space& of ) {

	physics::space& space = of.space;

	of.saved.clear ( );

	for ( const physics::joint_event& broke : space.broken ) {

		for ( const shared_joint& one : of.joints ) {

			if ( one.joint != broke.joint )
				continue;

			lathe::joint_break told;
			physics::joint last;

			last.force = broke.force;
			last.torque = broke.torque;
			stock::bytes_copy ( &told.joint, &one.one, 8 );
			told.force = broke.force;
			told.torque = broke.torque;
			jointing_write ( in, of.flat, one.one, last, 0.0f, true );
			world::events_post ( in, in.types.joint_break, &told, sizeof ( told ) );

		}

	}

	for ( const shared_joint& one : of.joints ) {

		const physics::joint* link = physics::space_joint ( space, one.joint );

		if ( !link )
			continue;

		jointing_record kept;

		kept.key = link->key;
		kept.ends [ 0 ] = space.bodies [ link->a ].key;
		kept.ends [ 1 ] = space.bodies [ link->b ].key;
		kept.placed = one.placed;
		kept.set = one.set;
		kept.length = link->length;
		kept.phase = link->phase;
		kept.hold = *link;
		kept.memory = *link;
		of.saved.add ( reinterpret_cast < const uint8_t* > ( &kept ), JOINTING_RECORD_BYTES );

		if ( space.bodies [ link->a ].motion != BODIES_FIXED || space.bodies [ link->b ].motion != BODIES_FIXED )
			jointing_write ( in, of.flat, one.one, *link, jointing_moved ( space, *link ), false );

	}

	bodies_save ( in, of.flat ? BODIES_JOINTS_2D : BODIES_JOINTS_3D, of.saved );
	space.joints.clear ( );
	space.free_joints.clear ( );
	space.broken.clear ( );

}

void play::jointing_gather ( const world::world& in, shared_space& of ) {

	int32_t type = of.flat ? in.types.joint_2d : in.types.joint_3d;
	bool ordered = true;

	of.joints.clear ( );

	for ( const world::table& rows : in.tables ) {

		if ( rows.rows == 0 || world::table_column_of ( rows, type ) == TABLE_NO_COLUMN || world::world_rests ( in, rows ) )
			continue;

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

			const world::entity* ids = world::table_entities ( rows, c );

			for ( int32_t r = 0; r < rows.chunks [ c ].rows; r++ ) {

				shared_joint made;

				jointing_read ( in, ids [ r ], of.flat, made );

				if ( made.broken )
					continue;

				ordered = ordered && ( of.joints.empty ( ) || of.joints.back ( ).made.key < made.made.key );
				of.joints.push ( made );

			}

		}

	}

	if ( !ordered )
		stock::sort_stable ( of.joints, [ ] ( const shared_joint& a, const shared_joint& b ) {

			return a.made.key < b.made.key;

		} );

}

void play::jointing_read ( const world::world& in, world::entity one, bool flat, shared_joint& out ) {

	const uint8_t* cell = world::world_read ( in, one, flat ? in.types.joint_2d : in.types.joint_3d );

	out.one = one;

	if ( flat )
		jointing_read_2d ( cell, out );
	else
		jointing_read_3d ( in, one, cell, out );

	serving_read ( in, one, out );
	out.made.key = bodies_key ( one );

	if ( !out.body.valid ( ) )
		out.body = one;

}

void play::jointing_read_3d ( const world::world& in, world::entity one, const uint8_t* cell, shared_joint& out ) {

	lathe::joint_3d read;
	physics::joint_definition& made = out.made;

	stock::bytes_copy ( &read, cell, sizeof ( read ) );
	out.broken = read.broken;
	read.broken = false;
	read.force = 0.0f;
	read.torque = 0.0f;
	read.moved = 0.0f;
	out.placed = stock::hash_bytes ( &read, __builtin_offsetof ( lathe::joint_3d, collide ), stock::hash_bytes ( &read.length, 4 ) );
	out.set = stock::hash_bytes ( &read, sizeof ( read ) );
	stock::bytes_copy ( &out.body, &read.body, 8 );
	stock::bytes_copy ( &out.to, &read.to, 8 );

	made.kind = static_cast < physics::joint_kind > ( stock::min ( read.kind, static_cast < uint32_t > ( lathe::JOINT_PER_AXIS ) ) );
	made.anchor_b = { read.anchor.x, read.anchor.y, read.anchor.z };
	made.anchor = { read.far_end.x, read.far_end.y, read.far_end.z };
	made.axis = { read.axis.x, read.axis.y, read.axis.z };
	made.side = { read.side.x, read.side.y, read.side.z };
	made.collide = read.collide;
	made.limit = read.limited;
	made.motor = read.motor;
	made.exact = read.exact;
	made.motor_most = read.motor_strength;
	made.length = read.length;
	made.hertz = read.hertz;
	made.damping = read.damping;
	made.teeth [ 0 ] = read.teeth.x;
	made.teeth [ 1 ] = read.teeth.y;
	made.strength = read.strength;
	made.turn_strength = read.turn_strength;
	made.axes.swing [ 0 ] = stock::radians ( read.swing.x );
	made.axes.swing [ 1 ] = stock::radians ( read.swing.y );

	bool turns = made.kind == physics::joint_kind::HINGE || made.kind == physics::joint_kind::CONE || made.kind == physics::joint_kind::PER_AXIS;
	bool spins = turns || made.kind == physics::joint_kind::WHEEL;

	made.lower = turns ? stock::radians ( read.lower ) : read.lower;
	made.upper = turns ? stock::radians ( read.upper ) : read.upper;
	made.motor_speed = spins ? stock::radians ( read.motor_speed ) : read.motor_speed;

	if ( made.kind == physics::joint_kind::PULL )
		jointing_pull ( read.hertz, read.damping, read.motor_strength, made.axes );

	if ( made.kind == physics::joint_kind::PER_AXIS )
		jointing_read_axes ( in, one, out );

	const uint8_t* posed = world::world_read ( in, one, in.types.joint_pose_3d );

	if ( posed && ( made.kind == physics::joint_kind::CONE || made.kind == physics::joint_kind::PER_AXIS ) ) {

		lathe::joint_pose_3d pose;

		stock::bytes_copy ( &pose, posed, sizeof ( pose ) );
		out.set = stock::hash_bytes ( &pose, sizeof ( pose ), out.set );
		made.axes.pose = true;
		made.axes.pose_hertz = pose.hertz;
		made.axes.pose_damping = pose.damping;
		made.axes.pose_most = pose.strength > 0.0f ? pose.strength : FRAMES_HUGE;
		made.axes.pose_target = stock::normalize ( stock::quaternion { pose.target.x, pose.target.y, pose.target.z, pose.target.w } );
		made.axes.pose_spin = { pose.spin.x, pose.spin.y, pose.spin.z };

	}

}

void play::jointing_read_2d ( const uint8_t* cell, shared_joint& out ) {

	const physics::joint_kind kinds [ 10 ] = { physics::joint_kind::FIXED, physics::joint_kind::HINGE, physics::joint_kind::SLIDER, physics::joint_kind::DISTANCE, physics::joint_kind::SPRING, physics::joint_kind::GEAR, physics::joint_kind::WHEEL, physics::joint_kind::PULL, physics::joint_kind::PER_AXIS, physics::joint_kind::PULL };
	const stock::vector3 up = { 0.0f, 0.0f, 1.0f };
	lathe::joint_2d read;
	physics::joint_definition& made = out.made;

	stock::bytes_copy ( &read, cell, sizeof ( read ) );
	out.broken = read.broken;
	read.broken = false;
	read.force = 0.0f;
	read.torque = 0.0f;
	read.moved = 0.0f;
	out.placed = stock::hash_bytes ( &read, __builtin_offsetof ( lathe::joint_2d, collide ), stock::hash_bytes ( &read.length, 4 ) );
	out.set = stock::hash_bytes ( &read, sizeof ( read ) );
	stock::bytes_copy ( &out.body, &read.body, 8 );
	stock::bytes_copy ( &out.to, &read.to, 8 );

	stock::vector3 along = { read.axis.x, read.axis.y, 0.0f };

	made.kind = kinds [ stock::min ( read.kind, static_cast < uint32_t > ( lathe::JOINT_2D_FOLLOW ) ) ];
	made.anchor_b = { read.anchor.x, read.anchor.y, 0.0f };
	made.anchor = { read.far_end.x, read.far_end.y, 0.0f };
	made.axis = made.kind == physics::joint_kind::SLIDER ? along : up;
	made.side = made.kind == physics::joint_kind::SLIDER ? up : along;
	made.collide = read.collide;
	made.limit = read.limited;
	made.motor = read.motor;
	made.exact = read.exact;
	made.motor_most = read.motor_strength;
	made.length = read.length;
	made.hertz = read.hertz;
	made.damping = read.damping;
	made.teeth [ 0 ] = read.teeth.x;
	made.teeth [ 1 ] = read.teeth.y;
	made.strength = read.strength;
	made.turn_strength = read.turn_strength;

	bool turns = made.kind == physics::joint_kind::HINGE;
	bool spins = turns || made.kind == physics::joint_kind::WHEEL;

	made.lower = turns ? stock::radians ( read.lower ) : read.lower;
	made.upper = turns ? stock::radians ( read.upper ) : read.upper;
	made.motor_speed = spins ? stock::radians ( read.motor_speed ) : read.motor_speed;

	if ( read.kind == lathe::JOINT_2D_PULL || read.kind == lathe::JOINT_2D_FOLLOW )
		jointing_pull ( read.hertz, read.damping, read.motor_strength, made.axes );

	if ( read.kind == lathe::JOINT_2D_FOLLOW ) {

		made.axes.pose = true;
		made.axes.pose_hertz = read.hertz;
		made.axes.pose_damping = read.damping;
		made.axes.pose_most = read.turn_most;
		made.axes.pose_target = stock::axis_angle ( up, stock::radians ( read.angle ) );

	}

	if ( read.kind == lathe::JOINT_2D_RUB ) {

		jointing_pull ( 0.0f, 0.0f, read.motor_strength, made.axes );
		made.limit = false;
		made.motor = true;
		made.motor_speed = 0.0f;
		made.motor_most = read.turn_most;

	}

}

void play::jointing_pull ( float hertz, float damping, float most, physics::joint_axes& out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		physics::joint_spring& spring = out.move_spring [ i ];

		out.move [ i ] = physics::axis_hold::LOOSE;
		spring.on = true;
		spring.hertz = hertz;
		spring.damping = damping;
		spring.most = FRAMES_HUGE;

	}

	out.move_most = most;

}

void play::jointing_read_axes ( const world::world& in, world::entity one, shared_joint& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.joint_axes_3d );
	lathe::joint_axes_3d read;
	physics::joint_axes& axes = out.made.axes;

	if ( cell )
		stock::bytes_copy ( &read, cell, sizeof ( read ) );

	out.set = stock::hash_bytes ( &read, sizeof ( read ), out.set );

	const uint32_t moves [ 3 ] = { read.move_side, read.move_across, read.move_along };
	const uint32_t turns [ 3 ] = { read.turn_side, read.turn_across, read.turn_along };
	const float lower [ 3 ] = { read.lower.x, read.lower.y, read.lower.z };
	const float upper [ 3 ] = { read.upper.x, read.upper.y, read.upper.z };
	const float target [ 3 ] = { read.target.x, read.target.y, read.target.z };
	const float hertz [ 3 ] = { read.hertz.x, read.hertz.y, read.hertz.z };
	const float damping [ 3 ] = { read.damping.x, read.damping.y, read.damping.z };
	const float strength [ 3 ] = { read.strength.x, read.strength.y, read.strength.z };

	for ( int32_t i = 0; i < 3; i++ ) {

		physics::joint_spring& spring = axes.move_spring [ i ];

		axes.move [ i ] = static_cast < physics::axis_hold > ( stock::min ( moves [ i ], static_cast < uint32_t > ( lathe::AXIS_HELD ) ) );
		axes.turn [ i ] = static_cast < physics::axis_hold > ( stock::min ( turns [ i ], static_cast < uint32_t > ( lathe::AXIS_HELD ) ) );
		axes.move_low [ i ] = lower [ i ];
		axes.move_high [ i ] = upper [ i ];
		spring.on = hertz [ i ] > 0.0f;
		spring.hertz = hertz [ i ];
		spring.damping = damping [ i ];
		spring.target = target [ i ];
		spring.most = strength [ i ] > 0.0f ? strength [ i ] : FRAMES_HUGE;

	}

}

const uint8_t* play::jointing_records ( const world::world& in, const shared_space& of, int32_t& count ) {

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, of.flat ? BODIES_JOINTS_2D : BODIES_JOINTS_3D, size );

	count = size / JOINTING_RECORD_BYTES;

	return bytes;

}

bool play::jointing_find ( const uint8_t* records, int32_t count, uint64_t key, jointing_record& out ) {

	int32_t low = 0;
	int32_t high = count;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;
		uint64_t held = 0;

		stock::bytes_copy ( &held, records + middle * JOINTING_RECORD_BYTES, 8 );

		if ( held < key )
			low = middle + 1;
		else
			high = middle;

	}

	if ( low == count )
		return false;

	stock::bytes_copy ( &out, records + low * JOINTING_RECORD_BYTES, JOINTING_RECORD_BYTES );

	return out.key == key;

}

uint64_t play::jointing_ground_key ( stock::vector3 block ) {

	const float places [ 3 ] = { block.x, block.y, block.z };
	uint64_t code = 0;

	for ( float place : places )
		code = ( code << 10 ) | static_cast < uint64_t > ( stock::clamp ( stock::round_to_int32 ( place / FRAMES_BLOCK ), -( JOINTING_BLOCKS / 2 ), JOINTING_BLOCKS / 2 ) & JOINTING_BLOCKS );

	return JOINTING_GROUND - code;

}

bool play::jointing_ground_named ( uint64_t key ) {

	return key >> 32 == JOINTING_GROUND >> 32;

}

stock::vector3 play::jointing_ground_block ( uint64_t key ) {

	uint64_t code = JOINTING_GROUND - key;

	auto place = [ & ] ( int32_t shift ) {

		int32_t held = static_cast < int32_t > ( code >> shift ) & JOINTING_BLOCKS;

		return static_cast < float > ( held > JOINTING_BLOCKS / 2 ? held - JOINTING_BLOCKS - 1 : held ) * FRAMES_BLOCK;

	};

	return { place ( 20 ), place ( 10 ), place ( 0 ) };

}

int32_t play::jointing_ground ( shared_space& of, uint64_t key ) {

	for ( int32_t at : of.grounds )
		if ( of.space.bodies [ at ].key == key )
			return at;

	physics::body_definition made;

	made.key = key;
	made.kind = physics::body_kind::STATIC;
	made.block = jointing_ground_block ( key );
	made.has_shape = false;

	int32_t at = physics::space_add_body ( of.space, made );

	of.grounds.push ( at );
	of.owners.resize ( of.space.bodies.count ( ) );
	of.forms.resize ( of.space.bodies.count ( ) );
	of.owners [ at ] = world::entity ( );

	return at;

}

stock::vector3 play::jointing_block ( const world::world& in, bool flat, const shared_joint& one, const jointing_record* kept ) {

	if ( kept && kept->placed == one.placed && jointing_ground_named ( kept->ends [ 0 ] ) )
		return jointing_ground_block ( kept->ends [ 0 ] );

	stock::vector3d at = enclosing_seen ( in, enclosing_of ( in, one.body ), one.one ).position;

	return physics::frames_block ( { at.x, at.y, flat ? 0.0 : at.z } );

}

physics::joint play::jointing_make ( const physics::joint_definition& made, const physics::body& a, const physics::body& b ) {

	physics::joint link = physics::joints_make ( made, a, b );

	if ( made.kind == physics::joint_kind::PULL )
		link.local_anchor_b = physics::pose_point_back ( physics::bodies_pose ( b, made.block ), made.anchor_b );

	if ( made.kind == physics::joint_kind::PULL && made.axes.pose ) {

		link.frame_a = { };
		link.frame_b = { };

	}

	return link;

}

void play::jointing_put ( const world::world& in, shared_space& of, shared_joint& one, const uint8_t* records, int32_t count ) {

	static_assert ( sizeof ( jointing_record ) == JOINTING_RECORD_BYTES, "a joint record has no padding" );

	physics::space& space = of.space;
	physics::joint_definition& made = one.made;
	jointing_record kept;
	bool known = jointing_find ( records, count, made.key, kept );

	if ( made.kind == physics::joint_kind::GEAR ) {

		const world::entity turning [ 2 ] = { one.body, one.to };

		for ( int32_t g = 0; g < 2; g++ ) {

			int32_t at = stock::count_below ( of.joints, [ & ] ( const shared_joint& other ) {

				return other.made.key < bodies_key ( turning [ g ] );

			} );

			if ( at < of.joints.count ( ) && of.joints [ at ].one == turning [ g ] )
				made.gears [ g ] = of.joints [ at ].joint;

		}

		if ( !physics::gears_fit ( space.joints, made ) )
			return;

		made.a = space.joints [ made.gears [ 0 ] ].b;
		made.b = space.joints [ made.gears [ 1 ] ].b;

	} else {

		bool grounded = !one.to.valid ( ) || ( one.body.valid ( ) && one.to == enclosing_of ( in, one.body ) );

		made.a = grounded ? jointing_ground ( of, jointing_ground_key ( jointing_block ( in, of.flat, one, known ? &kept : nullptr ) ) ) : sharing_find ( of, one.to );
		made.b = sharing_find ( of, one.body );

		if ( !grounded && made.a != SPACE_NONE && made.b != SPACE_NONE && space.bodies [ made.a ].frame != space.bodies [ made.b ].frame )
			return;

	}

	if ( made.a == SPACE_NONE || made.b == SPACE_NONE || made.a == made.b )
		return;

	const physics::body& a = space.bodies [ made.a ];
	const physics::body& b = space.bodies [ made.b ];
	bool same = known && kept.placed == one.placed && kept.ends [ 0 ] == a.key && kept.ends [ 1 ] == b.key;

	if ( !same )
		jointing_place ( in, of.flat, one.one, one.body, one.to, made );

	physics::joint link = jointing_make ( made, a, b );

	if ( same ) {

		link.length = kept.length;
		link.phase = kept.phase;
		static_cast < physics::joint_hold& > ( link ) = kept.hold;

	}

	if ( known )
		static_cast < physics::joint_memory& > ( link ) = kept.memory;

	one.joint = space.joints.count ( );
	space.joints.push ( link );

	if ( same && kept.set == one.set )
		return;

	physics::space_wake ( space, made.a );
	physics::space_wake ( space, made.b );

}

void play::jointing_wake_left ( shared_space& of, const uint8_t* records, int32_t count ) {

	int32_t next = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		jointing_record kept;

		stock::bytes_copy ( &kept, records + i * JOINTING_RECORD_BYTES, JOINTING_RECORD_BYTES );

		while ( next < of.joints.count ( ) && of.joints [ next ].made.key < kept.key )
			next++;

		if ( next < of.joints.count ( ) && of.joints [ next ].made.key == kept.key && of.joints [ next ].joint != SPACE_NONE )
			continue;

		for ( uint64_t end : kept.ends )
			if ( !jointing_ground_named ( end ) )
				physics::space_wake ( of.space, sharing_find ( of, world::entity { static_cast < uint32_t > ( end >> 32 ), static_cast < uint32_t > ( end ) } ) );

	}

}

void play::jointing_place ( const world::world& in, bool flat, world::entity one, world::entity held, world::entity to, physics::joint_definition& made ) {

	world::entity within = enclosing_of ( in, held );

	auto place_of = [ & ] ( world::entity which ) {

		world::placed_transform placed = enclosing_seen ( in, within, which );

		placed.rotation = stock::normalize ( placed.rotation );

		if ( flat )
			placed.position.z = 0.0;

		return placed;

	};

	auto point_in = [ & ] ( const world::placed_transform& placed, stock::vector3 point ) {

		return stock::relative ( placed.position, stock::precise ( made.block ) ) + stock::rotate ( placed.rotation, point * placed.scale );

	};

	bool apart = made.kind == physics::joint_kind::DISTANCE || made.kind == physics::joint_kind::SPRING || made.kind == physics::joint_kind::PULL;
	world::placed_transform placed = place_of ( one );

	made.block = physics::frames_block ( placed.position );
	made.anchor_b = point_in ( placed, made.anchor_b );
	made.axis = stock::rotate ( placed.rotation, made.axis );
	made.side = stock::rotate ( placed.rotation, made.side );

	if ( !apart )
		made.anchor = made.anchor_b;
	else if ( to.valid ( ) )
		made.anchor = point_in ( place_of ( to ), made.anchor );
	else
		made.anchor = made.anchor - made.block;

}

void play::jointing_write ( world::world& in, bool flat, world::entity one, const physics::joint& link, float moved, bool broken ) {

	int32_t type = flat ? in.types.joint_2d : in.types.joint_3d;
	int32_t size = flat ? static_cast < int32_t > ( sizeof ( lathe::joint_2d ) ) : static_cast < int32_t > ( sizeof ( lathe::joint_3d ) );
	int32_t flag = flat ? static_cast < int32_t > ( __builtin_offsetof ( lathe::joint_2d, broken ) ) : static_cast < int32_t > ( __builtin_offsetof ( lathe::joint_3d, broken ) );
	const float told [ 3 ] = { link.force, link.torque, moved };
	const uint8_t* before = world::world_read ( in, one, type );

	if ( ( before [ flag ] != 0 ) == broken && stock::bytes_equal ( before + size - 12, told, 12 ) )
		return;

	uint8_t* cell = world::world_write ( in, one, type );

	stock::bytes_copy ( cell + size - 12, told, 12 );
	cell [ flag ] = broken ? 1 : 0;

}

float play::jointing_moved ( const physics::space& in, const physics::joint& link ) {

	const physics::body& a = in.bodies [ link.a ];
	const physics::body& b = in.bodies [ link.b ];
	stock::quaternion frame_a = a.place.rotation * link.frame_a;
	stock::quaternion frame_b = b.place.rotation * link.frame_b;
	stock::vector3 apart = physics::pose_point ( physics::bodies_pose ( b, a.block ), link.local_anchor_b ) - physics::pose_point ( a.place, link.local_anchor_a );

	switch ( link.kind ) {

		case physics::joint_kind::HINGE:
		case physics::joint_kind::CONE:
		case physics::joint_kind::PER_AXIS:

			return stock::degrees ( physics::joints_twist ( frame_a, frame_b ) );

		case physics::joint_kind::SLIDER:

			return stock::dot ( apart, stock::rotate ( frame_a, { 0.0f, 0.0f, 1.0f } ) );

		case physics::joint_kind::WHEEL:

			return stock::dot ( apart, stock::rotate ( frame_a, { 1.0f, 0.0f, 0.0f } ) );

		case physics::joint_kind::DISTANCE:
		case physics::joint_kind::SPRING:
		case physics::joint_kind::PULL:

			return stock::length ( apart );

		default:

			return 0.0f;

	}

}