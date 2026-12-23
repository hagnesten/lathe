#include "play/vehicles/vehicles.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "sdk/lathe/lathe.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::vehicles_prepare ( world::world& in ) {

	stock::list < world::entity > found;

	moving_gather ( in, in.types.vehicle_wheel, found );

	for ( world::entity one : found )
		if ( !world::world_has ( in, one, in.types.rotation ) )
			world::world_add ( in, one, in.types.rotation );

}

void play::vehicles_run ( world::world& in, shared_space& of, float step ) {

	stock::list < world::entity > found;
	stock::list < world::entity > wheels;

	if ( of.flat )
		return;

	moving_gather ( in, in.types.vehicle, found );

	for ( world::entity one : found ) {

		physics::vehicle car;

		car.body = sharing_find ( of, one );

		if ( car.body == SPACE_NONE )
			continue;

		stock::vector3 scale = drawing_place ( in, one ).scale;

		vehicles_read ( in, one, car );
		vehicles_wheels ( in, one, wheels );

		for ( world::entity wheel : wheels )
			vehicles_read_wheel ( in, wheel, scale, car.wheels.emplace ( ) );

		physics::driving_step ( of.space, car, step );
		vehicles_write ( in, one, car );

		for ( int32_t i = 0; i < wheels.count ( ); i++ )
			vehicles_write_wheel ( in, of, wheels [ i ], scale, car.block, car.wheels [ i ] );

	}

}

void play::vehicles_wheels ( const world::world& in, world::entity one, stock::list < world::entity >& out ) {

	const world::entity* below = nullptr;
	int32_t count = world::hierarchy_children ( in, one, below );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		if ( world::world_has ( in, below [ i ], in.types.vehicle_wheel ) && world::world_has ( in, below [ i ], in.types.position ) )
			out.push ( below [ i ] );

}

void play::vehicles_read ( const world::world& in, world::entity one, physics::vehicle& out ) {

	lathe::vehicle what;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.vehicle ), sizeof ( what ) );
	out.kind = what.kind == lathe::VEHICLE_TRACKS ? physics::vehicle_kind::TRACKS : what.kind == lathe::VEHICLE_HOVER ? physics::vehicle_kind::HOVER : physics::vehicle_kind::WHEELS;
	out.split = what.split == lathe::SPLIT_LIMITED ? physics::vehicle_split::LIMITED : what.split == lathe::SPLIT_LOCKED ? physics::vehicle_split::LOCKED : physics::vehicle_split::OPEN;
	out.throttle = what.throttle;
	out.steer = what.steer;
	out.brake = what.brake;
	out.hold = what.hold;
	out.steer_rate = stock::max ( what.steer_rate, 0.0f );
	out.steer_ease = what.steer_ease;
	out.drive.torque = stock::max ( what.torque, 0.0f );
	out.drive.idle = stock::max ( what.idle, 1.0f ) * VEHICLES_TURN;
	out.drive.peak = what.peak * VEHICLES_TURN;
	out.drive.limit = stock::max ( what.limit, what.idle + 1.0f ) * VEHICLES_TURN;
	out.drive.inertia = stock::max ( what.engine_inertia, VEHICLES_LEAST );
	out.drive.drag = stock::max ( what.engine_drag, 0.0f );
	out.box.gears = static_cast < int32_t > ( stock::clamp ( what.gears, 1u, static_cast < uint32_t > ( ENGINES_GEARS_MOST ) ) );
	out.box.low = stock::max ( what.low_gear, VEHICLES_LEAST );
	out.box.high = stock::max ( what.high_gear, VEHICLES_LEAST );
	out.box.reverse = what.reverse_gear;
	out.box.axle = what.final_gear;
	out.box.shift_up = what.shift_up * VEHICLES_TURN;
	out.box.shift_down = what.shift_down * VEHICLES_TURN;
	out.box.shift_time = what.shift_time;
	out.split_torque = stock::max ( what.split_torque, 0.0f );
	out.assist = stock::clamp ( what.assist, 0.0f, 1.0f );
	out.drag = what.drag;
	out.press = what.press;
	out.lean = what.lean;
	out.sway = what.sway;
	out.balance = stock::clamp ( what.balance, 0.0f, 1.0f );
	out.turn_torque = stock::max ( what.turn_torque, 0.0f );
	out.turn_speed = what.turn_speed * VEHICLES_DEGREE;
	out.thrust = what.thrust;
	out.glide = what.glide;
	out.gear = what.gear;
	out.engine_speed = what.engine_speed * VEHICLES_TURN;
	out.shifting = what.shifting;
	out.steered = what.steered;
	out.carried = what.carried;
	out.speed = what.speed;
	out.automatic = what.automatic;

}

void play::vehicles_read_wheel ( const world::world& in, world::entity one, stock::vector3 scale, physics::vehicle_wheel& out ) {

	lathe::vehicle_wheel what;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.vehicle_wheel ), sizeof ( what ) );
	out.home = { what.home.x, what.home.y, what.home.z };
	out.carries = what.homed ? what.carries : 0.0f;

	if ( !what.homed ) {

		stock::vector3d placed;

		stock::bytes_copy ( &placed, world::world_read ( in, one, in.types.position ), sizeof ( placed ) );
		out.home = stock::rough ( placed ) * scale;

	}

	out.radius = stock::max ( what.radius, VEHICLES_LEAST );
	out.width = stock::max ( what.width, VEHICLES_LEAST );
	out.mass = stock::max ( what.mass, VEHICLES_LEAST );
	out.up = stock::max ( what.up, 0.0f );
	out.down = stock::max ( what.down, VEHICLES_LEAST );
	out.hertz = stock::max ( what.hertz, VEHICLES_LEAST );
	out.damping = stock::max ( what.damping, 0.0f );
	out.turn_most = what.turn * VEHICLES_DEGREE;
	out.driven = what.driven;
	out.brake = stock::max ( what.brake, 0.0f );
	out.hold = stock::max ( what.hold, 0.0f );
	out.rolling = stock::max ( what.rolling, 0.0f );
	out.grip.grip = stock::max ( what.grip, 0.0f );
	out.grip.side_grip = stock::max ( what.side_grip, 0.0f );
	out.grip.slip = what.peak_slip;
	out.grip.side_slip = what.side_peak_slip;
	out.grip.slide = stock::clamp ( what.slide, 0.0f, 1.0f );
	out.spin = what.spin;
	out.roll = what.roll;
	out.lift = what.lift;
	out.bend = { what.bend, what.side_bend };
	out.turn = what.turned * VEHICLES_DEGREE;
	out.touching = what.touching;
	out.load = what.load;
	out.slip = what.slip;
	out.skid = what.skid;

}

void play::vehicles_write ( world::world& in, world::entity one, const physics::vehicle& from ) {

	lathe::vehicle what;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.vehicle ), sizeof ( what ) );
	what.gear = from.gear;
	what.engine_speed = from.engine_speed / VEHICLES_TURN;
	what.shifting = from.shifting;
	what.steered = from.steered;
	what.carried = from.carried;
	what.speed = from.speed;
	vehicles_put ( in, one, in.types.vehicle, &what, sizeof ( what ) );

}

void play::vehicles_write_wheel ( world::world& in, const shared_space& of, world::entity one, stock::vector3 scale, stock::vector3 block, const physics::vehicle_wheel& from ) {

	lathe::vehicle_wheel what;
	stock::vector3 at = from.home + stock::vector3 { 0.0f, from.lift, 0.0f };
	stock::vector3d place = stock::precise ( stock::vector3 { at.x / scale.x, at.y / scale.y, at.z / scale.z } );
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, -from.turn ) * stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -from.roll );

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.vehicle_wheel ), sizeof ( what ) );
	what.home = { from.home.x, from.home.y, from.home.z };
	what.carries = from.carries;
	what.spin = from.spin;
	what.roll = from.roll;
	what.lift = from.lift;
	what.bend = from.bend.along;
	what.side_bend = from.bend.across;
	what.turned = from.turn / VEHICLES_DEGREE;
	what.load = from.load;
	what.slip = from.slip;
	what.skid = from.skid;
	what.homed = true;
	what.touching = from.touching;

	if ( from.ground.hit ) {

		stock::vector3d point = enclosing_point ( in, enclosing_of ( in, one ), physics::frames_whole ( from.ground.point, block ) );
		world::entity ground = of.owners [ from.ground.body ];

		stock::bytes_copy ( &what.point, &point, sizeof ( point ) );
		stock::bytes_copy ( &what.ground, &ground, sizeof ( ground ) );

	} else if ( !from.touching ) {

		what.ground = lathe::entity ( );

	}

	vehicles_put ( in, one, in.types.vehicle_wheel, &what, sizeof ( what ) );
	vehicles_put ( in, one, in.types.position, &place, sizeof ( place ) );
	vehicles_put ( in, one, in.types.rotation, &turned, sizeof ( turned ) );

}

void play::vehicles_put ( world::world& in, world::entity one, int32_t type, const void* bytes, int32_t size ) {

	if ( !stock::bytes_equal ( world::world_read ( in, one, type ), bytes, size ) )
		stock::bytes_copy ( world::world_write ( in, one, type ), bytes, size );

}