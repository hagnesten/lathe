#include "physics/vehicles/driving/driving.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void physics::driving_step ( space& in, vehicle& of, float step ) {

	body* one = space_body ( in, of.body );

	if ( !one || one->kind != body_kind::DYNAMIC || !( step > 0.0f ) || !( one->inverse_mass > 0.0f ) )
		return;

	if ( driving_asleep ( in, of, step ) )
		return;

	driving_run run;
	stock::vector3 pull = space_pull ( in, one->frame, bodies_center ( *one, { } ), one->gravity_scale );
	int32_t count = driving_slices ( step );
	float slice = step / static_cast < float > ( count );

	run.axes = driving_axes_of ( one->place );
	run.velocity = one->velocity;
	run.turning = one->angular_velocity;
	of.speed = stock::dot ( run.velocity, run.axes.forward );
	driving_springs ( *one, of, stock::length ( pull ), run );
	driving_feel ( in, *one, of, run );

	for ( int32_t i = 0; i < count; i++ ) {

		of.speed = stock::dot ( run.velocity, run.axes.forward );
		driving_steer ( *one, of, slice );
		driving_choose_gear ( of, run, slice );
		driving_aim ( of, run );
		driving_wheels ( *one, of, run, slice );
		run.velocity = run.velocity + pull * slice;

		if ( of.kind == vehicle_kind::HOVER ) {

			driving_hover ( *one, of, run, slice );

		} else {

			driving_turn_shafts ( of, run, slice );
			driving_brakes ( of, run, slice );
			driving_join ( of, run, slice );

		}

		if ( of.balance > 0.0f )
			driving_balance ( *one, of, space_pull ( in, one->frame, bodies_center ( *one, { } ), 1.0f ), run, slice );

		driving_air ( *one, of, run, slice );
		driving_swing ( run, slice );

	}

	one->force = one->force + run.force / step;
	one->torque = one->torque + run.torque / step;

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		const query_hit& ground = of.wheels [ i ].ground;
		const body* under = ground.hit ? space_body ( in, ground.body ) : nullptr;
		stock::vector3 back = run.wheels [ i ].total / -step;

		if ( under && under->kind == body_kind::DYNAMIC )
			space_push ( in, ground.body, back, stock::cross ( ground.point - under->center, back ) );

	}

}

int32_t physics::driving_slices ( float step ) {

	return stock::max ( stock::round_to_int32 ( step * DRIVING_RATE + 0.4f ), 1 );

}

bool physics::driving_asleep ( space& in, vehicle& of, float step ) {

	const body& one = *space_body ( in, of.body );

	if ( !one.sleeping )
		return false;

	if ( of.throttle != 0.0f || stock::clamp ( of.steer, -1.0f, 1.0f ) != of.steered || driving_stirred ( in, one, of ) ) {

		space_wake ( in, of.body );

		return false;

	}

	int32_t count = of.kind == vehicle_kind::HOVER ? 0 : driving_slices ( step );

	for ( int32_t i = 0; i < count; i++ )
		of.engine_speed = engines_run ( of.drive, of.engine_speed, 0.0f, step / static_cast < float > ( count ) );

	return true;

}

bool physics::driving_stirred ( const space& in, const body& one, const vehicle& of ) {

	vehicle now = of;
	driving_run run;
	float carried = 0.0f;

	for ( const vehicle_wheel& wheel : of.wheels )
		carried += wheel.carries;

	if ( carried != of.carried )
		return true;

	run.axes = driving_axes_of ( one.place );
	run.wheels.resize ( of.wheels.count ( ) );
	driving_feel ( in, one, now, run );

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ )
		if ( now.wheels [ i ].touching != of.wheels [ i ].touching || stock::abs ( now.wheels [ i ].lift - of.wheels [ i ].lift ) > DRIVING_STIRRED )
			return true;

	return false;

}

physics::driving_axes physics::driving_axes_of ( const pose& place ) {

	driving_axes made;

	made.forward = pose_vector ( place, { 0.0f, 0.0f, -1.0f } );
	made.right = pose_vector ( place, { 1.0f, 0.0f, 0.0f } );
	made.up = pose_vector ( place, { 0.0f, 1.0f, 0.0f } );

	return made;

}

void physics::driving_share_out ( const body& one, vehicle& of ) {

	float even = one.mass / static_cast < float > ( stock::max ( of.wheels.count ( ), 1 ) );
	stock::matrix3 sums = { { { }, { }, { } } };

	for ( const vehicle_wheel& wheel : of.wheels ) {

		stock::vector3 at = { 1.0f, wheel.home.x - one.local_center.x, wheel.home.z - one.local_center.z };
		stock::matrix3 part = bodies_outer ( at );

		for ( int32_t c = 0; c < 3; c++ )
			sums.columns [ c ] = sums.columns [ c ] + part.columns [ c ];

	}

	stock::vector3 across = stock::cross ( sums.columns [ 1 ], sums.columns [ 2 ] );
	float size = stock::dot ( sums.columns [ 0 ], across );
	stock::vector3 plane = stock::abs ( size ) > FRAMES_TINY ? across * ( one.mass / size ) : stock::vector3 { even, 0.0f, 0.0f };

	for ( vehicle_wheel& wheel : of.wheels )
		wheel.carries = stock::max ( plane.x + plane.y * ( wheel.home.x - one.local_center.x ) + plane.z * ( wheel.home.z - one.local_center.z ), even * DRIVING_LEAST_SHARE );

}

void physics::driving_springs ( const body& one, vehicle& of, float gravity, driving_run& run ) {

	bool shared = true;

	for ( const vehicle_wheel& wheel : of.wheels )
		shared = shared && wheel.carries > 0.0f;

	if ( !shared )
		driving_share_out ( one, of );

	of.carried = 0.0f;

	for ( const vehicle_wheel& wheel : of.wheels )
		of.carried += wheel.carries;

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		const vehicle_wheel& wheel = of.wheels [ i ];
		driving_wheel& made = run.wheels.emplace ( );
		float swing = 6.2831853f * wheel.hertz;
		made.rest = wheel.carries * gravity;
		made.stiffness = wheel.carries * swing * swing;
		made.damping = 2.0f * wheel.damping * wheel.carries * swing;
		made.inertia = 0.5f * wheel.mass * wheel.radius * wheel.radius;

		for ( int32_t k = 0; k < of.wheels.count ( ); k++ )
			if ( k != i && stock::abs ( of.wheels [ k ].home.z - wheel.home.z ) < DRIVING_PAIR && ( of.wheels [ k ].home.x - one.local_center.x ) * ( wheel.home.x - one.local_center.x ) < 0.0f )
				made.pair = k;

	}

}

void physics::driving_steer ( const body& one, vehicle& of, float step ) {

	float eased = of.steer_ease > 0.0f ? 1.0f / ( 1.0f + stock::abs ( of.speed ) / of.steer_ease ) : 1.0f;
	float wanted = stock::clamp ( of.steer, -1.0f, 1.0f ) * eased;
	float most = of.steer_rate * step;
	float line = one.local_center.z;
	float still = 0.0f;
	int32_t fixed = 0;

	of.steered += stock::clamp ( wanted - of.steered, -most, most );

	for ( const vehicle_wheel& wheel : of.wheels ) {

		if ( wheel.turn_most != 0.0f )
			continue;

		still += wheel.home.z;
		fixed++;

	}

	if ( fixed > 0 )
		line = still / static_cast < float > ( fixed );

	for ( vehicle_wheel& wheel : of.wheels ) {

		float angle = wheel.turn_most * of.steered;
		float length = line - wheel.home.z;
		float slope = stock::tan ( angle );
		float side = length - ( wheel.home.x - one.local_center.x ) * slope;

		wheel.turn = angle;

		if ( length * side > 0.0f )
			wheel.turn = stock::atan2 ( stock::abs ( length ) * slope, stock::abs ( side ) );

	}

}

void physics::driving_choose_gear ( vehicle& of, driving_run& run, float step ) {

	float pedal = stock::clamp ( of.throttle, -1.0f, 1.0f );
	float radius = 0.0f;
	int32_t driven = 0;

	run.brake = stock::clamp ( of.brake, 0.0f, 1.0f );
	run.throttle = stock::max ( pedal, 0.0f );
	of.gear = stock::clamp ( of.gear, -1, of.box.gears );

	for ( const vehicle_wheel& wheel : of.wheels ) {

		if ( !wheel.driven )
			continue;

		radius += wheel.radius;
		driven++;

	}

	if ( of.automatic ) {

		int32_t before = of.gear;

		if ( pedal > 0.0f && of.gear < 1 && of.speed > -DRIVING_TURNING_BACK )
			of.gear = 1;

		if ( pedal < 0.0f && of.gear > -1 && of.speed < DRIVING_TURNING_BACK )
			of.gear = -1;

		bool back = of.gear < 0;

		run.throttle = stock::max ( back ? -pedal : pedal, 0.0f );
		run.brake = stock::max ( run.brake, back ? pedal : -pedal );

		if ( of.gear > 0 && before == of.gear && driven > 0 && !( of.shifting > 0.0f ) )
			of.gear = engines_shift ( of.box, of.gear, stock::max ( of.speed, 0.0f ) * static_cast < float > ( driven ) / radius );

		if ( before > 0 && before != of.gear )
			of.shifting = of.box.shift_time;

	}

	if ( of.shifting > 0.0f ) {

		of.shifting = stock::max ( of.shifting - step, 0.0f );
		run.throttle = 0.0f;

		return;

	}

	run.ratio = engines_ratio ( of.box, of.gear );

}

float physics::driving_eased ( const vehicle& of, float strain ) {

	return 1.0f - of.assist * stock::clamp ( strain - DRIVING_EASED, 0.0f, 1.0f );

}

float physics::driving_height ( const vehicle_wheel& of ) {

	return of.up + of.down;

}

void physics::driving_feel ( const space& in, const body& one, vehicle& of, driving_run& run ) {

	query_filter filter;

	of.block = one.block;
	filter.skip = of.body;
	filter.frame = one.frame;
	filter.block = one.block;
	filter.layers = in.settings.layers [ one.collider.layer ];

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		vehicle_wheel& wheel = of.wheels [ i ];
		driving_wheel& made = run.wheels [ i ];
		pose top;
		shape ball;
		float reach = driving_height ( wheel );
		stock::vector3 axle = run.axes.right * stock::cos ( wheel.turn ) - run.axes.forward * stock::sin ( wheel.turn );

		top.position = pose_point ( one.place, wheel.home + stock::vector3 { 0.0f, wheel.up, 0.0f } );
		ball.kind = shape_kind::SPHERE;
		ball.radius = wheel.radius;
		wheel.ground = query_hit ( );

		bool found = of.kind != vehicle_kind::HOVER && queries_cast ( in, ball, nullptr, top, run.axes.up * -reach, filter, wheel.ground );
		stock::vector3 middle = top.position - run.axes.up * ( reach * wheel.ground.fraction );
		float drop = found ? stock::clamp ( ( stock::dot ( top.position - wheel.ground.point, wheel.ground.normal ) - wheel.radius ) / stock::max ( stock::dot ( run.axes.up, wheel.ground.normal ), DRIVING_FACING ), 0.0f, reach ) : reach;

		if ( !found || stock::abs ( stock::dot ( wheel.ground.point - middle, axle ) ) > wheel.width * 0.5f ) {

			found = queries_ray ( in, top.position, top.position - run.axes.up * ( reach + wheel.radius ), filter, wheel.ground );
			drop = ( reach + wheel.radius ) * wheel.ground.fraction - wheel.radius;

		}

		made.normal = wheel.ground.normal;
		made.upright = stock::dot ( made.normal, run.axes.up );
		wheel.touching = found && made.upright > DRIVING_FACING;
		wheel.ground.hit = wheel.touching;
		wheel.lift = wheel.touching ? wheel.up - drop : -wheel.down;
		wheel.load = 0.0f;
		wheel.slip = 0.0f;
		wheel.skid = 0.0f;

		if ( !wheel.touching )
			continue;

		made.arm = wheel.ground.point - one.center;

		if ( const body* under = space_body ( in, wheel.ground.body ) )
			made.ground_speed = under->velocity + stock::cross ( under->angular_velocity, wheel.ground.point - bodies_center ( *under, one.block ) );

	}

}

void physics::driving_aim ( const vehicle& of, driving_run& run ) {

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		driving_wheel& made = run.wheels [ i ];

		if ( !of.wheels [ i ].touching )
			continue;

		stock::vector3 along = run.axes.forward * stock::cos ( of.wheels [ i ].turn ) + run.axes.right * stock::sin ( of.wheels [ i ].turn );

		made.along = stock::normalize ( along - made.normal * stock::dot ( along, made.normal ) );
		made.across = stock::cross ( made.along, made.normal );

	}

}

void physics::driving_swing ( driving_run& run, float step ) {

	stock::vector3 turn = run.turning * step;

	run.axes.forward = stock::normalize ( run.axes.forward + stock::cross ( turn, run.axes.forward ) );
	run.axes.right = stock::normalize ( run.axes.right + stock::cross ( turn, run.axes.right ) );
	run.axes.up = stock::cross ( run.axes.right, run.axes.forward );

	for ( driving_wheel& wheel : run.wheels )
		wheel.arm = wheel.arm + stock::cross ( turn, wheel.arm );

}

void physics::driving_push ( const body& one, driving_run& run, stock::vector3 force, stock::vector3 arm, float step ) {

	stock::vector3 torque = stock::cross ( arm, force );

	run.force = run.force + force * step;
	run.torque = run.torque + torque * step;
	run.velocity = run.velocity + force * ( one.inverse_mass * step );
	run.turning = run.turning + one.inverse_inertia * torque * step;

}

void physics::driving_wheels ( const body& one, vehicle& of, driving_run& run, float step ) {

	stock::vector3 velocity = run.velocity;
	stock::vector3 turning = run.turning;

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		vehicle_wheel& wheel = of.wheels [ i ];
		driving_wheel& made = run.wheels [ i ];

		if ( !wheel.touching ) {

			wheel.bend = tire_bend ( );
			made.strain = 0.0f;

			continue;

		}

		stock::vector3 passing = velocity + stock::cross ( turning, made.arm ) - made.ground_speed;
		float rising = -stock::dot ( passing, made.normal ) / made.upright;
		float spring = made.rest + made.stiffness * wheel.lift + made.damping * rising;

		if ( wheel.lift > wheel.up )
			spring += made.stiffness * DRIVING_STOP * ( wheel.lift - wheel.up );

		if ( made.pair >= 0 )
			spring += made.stiffness * of.sway * ( wheel.lift - of.wheels [ made.pair ].lift );

		wheel.lift = stock::max ( wheel.lift + rising * step, -wheel.down );
		wheel.load = wheel.lift > -wheel.down ? stock::max ( spring, 0.0f ) / made.upright : 0.0f;

		stock::vector3 force = made.normal * wheel.load;

		if ( of.kind != vehicle_kind::HOVER ) {

			tire_facts now;

			now.load = wheel.load;
			now.slip = wheel.spin * wheel.radius - stock::dot ( passing, made.along );
			now.side_slip = -stock::dot ( passing, made.across );
			now.rolling = wheel.spin * wheel.radius;
			now.mass = wheel.spin == 0.0f ? wheel.carries : made.inertia / ( wheel.radius * wheel.radius );
			now.side_mass = wheel.carries;

			tire_push push = tires_run ( wheel.grip, now, step, wheel.bend );
			stock::vector3 side = made.across * push.across;
			stock::vector3 raised = made.arm - run.axes.up * ( ( 1.0f - of.lean ) * stock::dot ( made.arm, run.axes.up ) );

			made.strain = stock::abs ( wheel.bend.along ) / ( stock::max ( wheel.grip.slip, TIRES_LEAST ) * TIRES_REACH );
			wheel.slip = stock::max ( wheel.slip, push.share );
			wheel.skid = stock::max ( wheel.skid, stock::sqrt ( now.slip * now.slip + now.side_slip * now.side_slip ) );
			wheel.spin -= push.along * wheel.radius * step / made.inertia;
			force = force + made.along * push.along;
			driving_push ( one, run, side, raised, step );
			made.total = made.total + side * step;

		}

		driving_push ( one, run, force, made.arm, step );
		made.total = made.total + force * step;

	}

}

void physics::driving_even ( vehicle& of, const driving_run& run, int32_t side, float most ) {

	float whole = 0.0f;
	float held = 0.0f;

	auto takes = [ & ] ( const vehicle_wheel& one ) {

		return side == 0 ? one.driven : one.home.x * static_cast < float > ( side ) > 0.0f;

	};

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		if ( !takes ( of.wheels [ i ] ) )
			continue;

		whole += of.wheels [ i ].spin * run.wheels [ i ].inertia;
		held += run.wheels [ i ].inertia;

	}

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ )
		if ( takes ( of.wheels [ i ] ) )
			of.wheels [ i ].spin += stock::clamp ( ( whole / held - of.wheels [ i ].spin ) * run.wheels [ i ].inertia, -most, most ) / run.wheels [ i ].inertia;

}

void physics::driving_turn_shafts ( vehicle& of, driving_run& run, float step ) {

	float mean = 0.0f;
	float ease = 0.0f;
	float strain = 0.0f;
	int32_t driven = 0;

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		if ( !of.wheels [ i ].driven )
			continue;

		strain = stock::max ( strain, run.wheels [ i ].strain );
		mean += of.wheels [ i ].spin;
		ease += 1.0f / run.wheels [ i ].inertia;
		driven++;

	}

	of.engine_speed = engines_run ( of.drive, of.engine_speed, run.throttle * driving_eased ( of, strain ), step );

	if ( driven > 0 && run.ratio != 0.0f ) {

		float shares = 1.0f / static_cast < float > ( driven );
		float input = mean * shares * run.ratio;
		float most = engines_clutch ( of.drive, of.engine_speed, input, run.throttle ) * step;
		float turned = stock::clamp ( ( of.engine_speed - input ) / ( 1.0f / of.drive.inertia + run.ratio * run.ratio * ease * shares * shares ), -most, most );

		of.engine_speed -= turned / of.drive.inertia;

		for ( int32_t i = 0; i < of.wheels.count ( ); i++ )
			if ( of.wheels [ i ].driven )
				of.wheels [ i ].spin += turned * run.ratio * shares / run.wheels [ i ].inertia;

	}

	if ( of.kind == vehicle_kind::TRACKS ) {

		float left = 0.0f;
		float right = 0.0f;
		float reach = 0.0f;
		float held = 0.0f;

		for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

			const vehicle_wheel& wheel = of.wheels [ i ];

			( wheel.home.x < 0.0f ? left : right ) = wheel.spin * wheel.radius;
			reach = stock::max ( reach, stock::abs ( wheel.home.x ) );
			held += run.wheels [ i ].inertia / ( wheel.radius * wheel.radius );

		}

		float most = of.turn_torque * step / stock::max ( reach, DRIVING_PAIR );
		float moved = stock::clamp ( ( of.steered * of.turn_speed * reach - ( left - right ) * 0.5f ) * held, -most, most ) / held;

		for ( vehicle_wheel& wheel : of.wheels )
			wheel.spin += ( wheel.home.x < 0.0f ? moved : -moved ) / wheel.radius;

	}

}

void physics::driving_join ( vehicle& of, const driving_run& run, float step ) {

	if ( of.kind == vehicle_kind::TRACKS ) {

		driving_even ( of, run, -1, FRAMES_HUGE );
		driving_even ( of, run, 1, FRAMES_HUGE );

	} else if ( of.split != vehicle_split::OPEN ) {

		driving_even ( of, run, 0, of.split == vehicle_split::LOCKED ? FRAMES_HUGE : of.split_torque * step );

	}

	for ( vehicle_wheel& wheel : of.wheels )
		wheel.roll = stock::wrap ( wheel.roll + wheel.spin * step, -3.1415927f, 3.1415927f );

}

void physics::driving_brakes ( vehicle& of, const driving_run& run, float step ) {

	for ( int32_t i = 0; i < of.wheels.count ( ); i++ ) {

		vehicle_wheel& wheel = of.wheels [ i ];
		float torque = wheel.brake * run.brake * driving_eased ( of, run.wheels [ i ].strain ) + wheel.hold * stock::clamp ( of.hold, 0.0f, 1.0f ) + wheel.rolling * wheel.load * wheel.radius;
		float most = torque * step / run.wheels [ i ].inertia;

		wheel.spin -= stock::clamp ( wheel.spin, -most, most );

	}

}

void physics::driving_hover ( const body& one, const vehicle& of, driving_run& run, float step ) {

	float share = 0.0f;

	for ( const vehicle_wheel& wheel : of.wheels )
		if ( wheel.load > 0.0f )
			share += 1.0f / static_cast < float > ( of.wheels.count ( ) );

	if ( !( share > 0.0f ) )
		return;

	float along = stock::dot ( run.velocity, run.axes.forward );
	float across = stock::dot ( run.velocity, run.axes.right );
	float slowed = of.thrust * run.brake * stock::clamp ( along, -1.0f, 1.0f );
	float push = of.thrust * stock::clamp ( of.throttle, -1.0f, 1.0f ) - slowed;
	stock::vector3 force = run.axes.forward * push - run.axes.right * ( across * of.glide * one.mass );
	float wanted = -of.steered * of.turn_speed - stock::dot ( run.turning, run.axes.up );
	float twist = stock::clamp ( wanted, -DRIVING_FACING, DRIVING_FACING ) / DRIVING_FACING * of.turn_torque * share;

	driving_push ( one, run, force * share, { }, step );
	run.torque = run.torque + run.axes.up * ( twist * step );
	run.turning = run.turning + one.inverse_inertia * run.axes.up * ( twist * step );

}

void physics::driving_balance ( const body& one, const vehicle& of, stock::vector3 gravity, driving_run& run, float step ) {

	stock::vector3 curving = stock::cross ( run.axes.up * stock::dot ( run.turning, run.axes.up ), run.velocity );
	stock::vector3 above = curving - gravity;
	bool standing = false;

	for ( const vehicle_wheel& wheel : of.wheels )
		standing = standing || wheel.load > 0.0f;

	if ( !standing || !( stock::length ( above ) > FRAMES_TINY ) )
		return;

	float off = stock::dot ( stock::cross ( run.axes.up, stock::normalize ( above ) ), run.axes.forward );
	float rolling = stock::dot ( run.turning, run.axes.forward );
	float inertia = 1.0f / stock::dot ( run.axes.forward, one.inverse_inertia * run.axes.forward );
	stock::vector3 torque = run.axes.forward * ( of.balance * inertia * ( DRIVING_BALANCE * DRIVING_BALANCE * off - 2.0f * DRIVING_BALANCE * rolling ) );

	run.torque = run.torque + torque * step;
	run.turning = run.turning + one.inverse_inertia * torque * step;

}

void physics::driving_air ( const body& one, const vehicle& of, driving_run& run, float step ) {

	float speed = stock::length ( run.velocity );
	float along = stock::dot ( run.velocity, run.axes.forward );

	driving_push ( one, run, run.velocity * ( -of.drag * speed ) - run.axes.up * ( of.press * along * along ), { }, step );

}