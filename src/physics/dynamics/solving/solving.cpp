#include "physics/dynamics/solving/solving.h"
#include "physics/dynamics/stopping/stopping.h"
#include "physics/dynamics/surfaces/surfaces.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

void physics::solving_run ( space& in, float step, jobs::pool* workers ) {

	step_room& room = in.room;
	solve_step now;

	now.whole = step;
	now.small = step / static_cast < float > ( in.settings.substeps );
	now.inverse = 1.0f / now.small;
	now.turn_most = SPACE_ROTATION_MOST / now.small;

	float hertz = stock::min ( in.settings.contact_hertz, 0.25f * now.inverse );

	now.contact.loose = frames_soft ( hertz, in.settings.contact_damping, now.small );
	now.contact.firm = frames_soft ( 2.0f * hertz, in.settings.contact_damping, now.small );
	now.joint = frames_soft ( in.settings.joint_hertz, in.settings.joint_damping, now.small );
	solving_motions ( in );
	solving_contacts ( in );
	solving_joints ( in );
	solving_stages ( in );
	jobs::gang_run ( room.gang, workers, [ & ] ( int32_t s, int32_t block, int32_t ) {

		const solve_stage& stage = room.stages [ s ];
		int32_t from = block * stage.grain;

		solving_do ( in, now, stage, stage.from + from, stage.from + stock::min ( from + stage.grain, stage.count ) );

	} );

	for ( int32_t m = 1; m < room.motions.count ( ); m++ )
		space_place_box ( in, room.motions [ m ].body );

	stopping_run ( in );
	space_break ( in, room.active_joints );
	space_break ( in, room.active_gears );

}

void physics::solving_motions ( space& in ) {

	in.room.motions.clear ( );
	in.room.motions.emplace ( ).inverse_inertia = stock::diagonal ( { 0.0f, 0.0f, 0.0f } );

	for ( int32_t i = 0; i < in.bodies.count ( ); i++ ) {

		body& one = in.bodies [ i ];

		one.motion = BODIES_FIXED;

		if ( !one.alive || one.kind == body_kind::STATIC || one.sleeping )
			continue;

		one.motion = in.room.motions.count ( );
		in.room.motions.emplace ( ).body = i;

	}

}

void physics::solving_contacts ( space& in ) {

	step_room& room = in.room;
	coloring& colors = room.contact_colors;

	auto moving = [ & ] ( int32_t index ) {

		return in.bodies [ index ].kind == body_kind::DYNAMIC ? in.bodies [ index ].motion : BODIES_FIXED;

	};

	room.pushing.clear ( );
	colors_start ( colors, room.motions.count ( ) );

	for ( int32_t c = 0; c < in.contacts.count ( ); c++ ) {

		const contact& touch = in.contacts [ c ];
		int32_t a = moving ( touch.a );
		int32_t b = moving ( touch.b );

		if ( touch.sensor || touch.found.count == 0 || ( a == BODIES_FIXED && b == BODIES_FIXED ) )
			continue;

		room.pushing.push ( c );
		colors_add ( colors, a, b );

	}

	colors_finish ( colors );
	room.groups.clear ( );
	room.group_starts.clear ( );

	for ( int32_t c = 0; c < colors_count ( colors ); c++ ) {

		int32_t width = c < COLORS_MOST ? WIDE_LANES : 1;

		room.group_starts.push ( room.groups.count ( ) );

		for ( int32_t i = colors.starts [ c ]; i < colors.starts [ c + 1 ]; i += width )
			room.groups.push ( lane_group { i, stock::min ( width, colors.starts [ c + 1 ] - i ) } );

	}

	room.group_starts.push ( room.groups.count ( ) );
	room.lanes.resize ( room.groups.count ( ) );

}

void physics::solving_joints ( space& in ) {

	step_room& room = in.room;

	auto active = [ & ] ( int32_t index ) {

		return in.bodies [ index ].kind == body_kind::DYNAMIC && in.bodies [ index ].motion != BODIES_FIXED;

	};

	auto by_key = [ & ] ( int32_t x, int32_t y ) {

		return in.joints [ x ].key < in.joints [ y ].key || ( in.joints [ x ].key == in.joints [ y ].key && x < y );

	};

	room.active_joints.clear ( );
	room.active_gears.clear ( );

	for ( int32_t j = 0; j < in.joints.count ( ); j++ ) {

		const joint& link = in.joints [ j ];

		if ( link.alive && ( active ( link.a ) || active ( link.b ) ) )
			( link.kind == joint_kind::GEAR ? room.active_gears : room.active_joints ).push ( j );

	}

	stock::sort_stable ( room.active_joints, by_key );
	stock::sort_stable ( room.active_gears, by_key );
	colors_start ( room.joint_colors, room.motions.count ( ) );

	for ( int32_t j : room.active_joints )
		colors_add ( room.joint_colors, in.bodies [ in.joints [ j ].a ].motion, in.bodies [ in.joints [ j ].b ].motion );

	colors_finish ( room.joint_colors );
	exact_plan ( in );

}

void physics::solving_stages ( space& in ) {

	step_room& room = in.room;
	int32_t motions = room.motions.count ( ) - 1;
	int32_t groups = room.groups.count ( );
	int32_t joints = room.active_joints.count ( );
	int32_t gears = room.active_gears.count ( );
	int32_t exact = room.exact.groups.count ( );

	room.stages.clear ( );
	jobs::gang_clear ( room.gang );
	solving_add ( in, solve_work::MOTIONS_READY, 1, motions, SOLVING_BODIES );
	solving_add ( in, solve_work::JOINTS_READY, 0, joints, SOLVING_JOINTS );
	solving_add ( in, solve_work::GEARS_READY, 0, gears, gears );
	solving_add ( in, solve_work::CONTACTS_READY, 0, groups, SOLVING_GROUPS );

	for ( int32_t round = 0; round < in.settings.substeps; round++ ) {

		solving_add ( in, solve_work::PULL, 1, motions, SOLVING_BODIES );
		solving_add_joints ( in, solve_work::JOINTS_WARM, solve_work::GEARS_WARM );
		solving_add_contacts ( in, solve_work::CONTACTS_WARM );
		solving_add_joints ( in, solve_work::JOINTS_SOLVE, solve_work::GEARS_SOLVE, true );
		solving_add ( in, solve_work::EXACT_SOLVE, 0, exact, 1, true );
		solving_add_contacts ( in, solve_work::CONTACTS_SOLVE, true );
		solving_add ( in, solve_work::MOVE, 1, motions, SOLVING_BODIES );
		solving_add ( in, solve_work::EXACT_SETTLE, 0, room.exact.settles ? exact : 0, 1 );
		solving_add_joints ( in, solve_work::JOINTS_SOLVE, solve_work::GEARS_SOLVE, false );
		solving_add ( in, solve_work::EXACT_SOLVE, 0, exact, 1, false );
		solving_add_contacts ( in, solve_work::CONTACTS_SOLVE, false );

	}

	solving_add ( in, solve_work::JOINTS_DONE, 0, joints, SOLVING_JOINTS );
	solving_add ( in, solve_work::GEARS_DONE, 0, gears, gears );
	solving_add_contacts ( in, solve_work::BOUNCE );
	solving_add ( in, solve_work::CONTACTS_DONE, 0, groups, SOLVING_GROUPS );
	solving_add ( in, solve_work::MOTIONS_DONE, 1, motions, SOLVING_BODIES );

}

void physics::solving_add ( space& in, solve_work work, int32_t from, int32_t count, int32_t grain, bool use_bias ) {

	if ( count == 0 )
		return;

	in.room.stages.push ( solve_stage { work, use_bias, from, count, grain } );
	jobs::gang_add ( in.room.gang, count, grain );

}

void physics::solving_add_joints ( space& in, solve_work work, solve_work gears, bool use_bias ) {

	const coloring& colors = in.room.joint_colors;
	int32_t geared = in.room.active_gears.count ( );

	for ( int32_t c = 0; c < colors_count ( colors ); c++ ) {

		int32_t count = colors.starts [ c + 1 ] - colors.starts [ c ];

		solving_add ( in, work, colors.starts [ c ], count, c < COLORS_MOST ? SOLVING_JOINTS : count, use_bias );

	}

	solving_add ( in, gears, 0, geared, geared, use_bias );

}

void physics::solving_add_contacts ( space& in, solve_work work, bool use_bias ) {

	const stock::list < int32_t >& starts = in.room.group_starts;

	for ( int32_t c = 0; c + 1 < starts.count ( ); c++ ) {

		int32_t count = starts [ c + 1 ] - starts [ c ];

		solving_add ( in, work, starts [ c ], count, c < COLORS_MOST ? SOLVING_GROUPS : count, use_bias );

	}

}

void physics::solving_do ( space& in, const solve_step& step, const solve_stage& stage, int32_t from, int32_t to ) {

	step_room& room = in.room;

	auto colored = [ & ] ( int32_t i ) -> joint& {

		return in.joints [ room.active_joints [ room.joint_colors.order [ i ] ] ];

	};

	auto gear = [ & ] ( int32_t i ) -> joint& {

		return in.joints [ room.active_gears [ i ] ];

	};

	for ( int32_t i = from; i < to; i++ ) {

		switch ( stage.work ) {

			case solve_work::MOTIONS_READY: {

				int32_t owner = room.motions [ i ].body;

				room.motions [ i ] = bodies_motion ( in.bodies [ owner ] );
				room.motions [ i ].body = owner;
				room.motions [ i ].frame = in.bodies [ owner ].frame;

				if ( room.motions [ i ].moves )
					bodies_pull ( in.bodies [ owner ], space_pull ( in, in.bodies [ owner ].frame, bodies_center ( in.bodies [ owner ], { } ), in.bodies [ owner ].gravity_scale ), step.small, room.motions [ i ] );

				break;

			}

			case solve_work::JOINTS_READY:

				joints_prepare ( colored ( i ), in.bodies [ colored ( i ).a ], in.bodies [ colored ( i ).b ], step.joint, step.small );

				break;

			case solve_work::GEARS_READY:

				gears_prepare ( gear ( i ), in.joints, in.bodies, room.motions, step.joint, step.small );

				break;

			case solve_work::CONTACTS_READY:

				solving_ready ( in, step, i );

				break;

			case solve_work::PULL:

				if ( room.motions [ i ].moves )
					solving_pull ( in, step, room.motions [ i ] );

				break;

			case solve_work::JOINTS_WARM:

				joints_warm ( colored ( i ), room.motions );

				break;

			case solve_work::GEARS_WARM:

				gears_warm ( gear ( i ), in.joints, room.motions );

				break;

			case solve_work::CONTACTS_WARM:

				lanes_warm ( room.lanes [ i ], room.motions );

				break;

			case solve_work::JOINTS_SOLVE:

				joints_solve ( colored ( i ), room.motions, step.small, step.inverse, stage.use_bias );

				break;

			case solve_work::GEARS_SOLVE:

				gears_solve ( gear ( i ), in.joints, room.motions, stage.use_bias );

				break;

			case solve_work::EXACT_SOLVE:

				exact_solve ( in, room.exact.groups [ i ], step.small, stage.use_bias );

				break;

			case solve_work::EXACT_SETTLE:

				exact_settle ( in, room.exact.groups [ i ] );

				break;

			case solve_work::CONTACTS_SOLVE:

				lanes_solve ( room.lanes [ i ], room.motions, step.inverse, in.settings.push_most, stage.use_bias );

				break;

			case solve_work::MOVE: {

				motion& one = room.motions [ i ];

				one.delta_position = one.delta_position + one.velocity * step.small;
				one.delta_rotation = frames_integrate ( one.delta_rotation, one.angular_velocity, step.small );

				break;

			}

			case solve_work::JOINTS_DONE:

				joints_measure ( colored ( i ), room.motions, step.inverse );

				break;

			case solve_work::GEARS_DONE:

				gears_measure ( gear ( i ), in.joints, step.inverse );

				break;

			case solve_work::BOUNCE:

				lanes_bounce ( room.lanes [ i ], room.motions, in.settings.bounce_threshold );

				break;

			case solve_work::CONTACTS_DONE:

				lanes_store ( room.lanes [ i ], in.contacts );

				break;

			case solve_work::MOTIONS_DONE:

				solving_finish ( in, step.whole, room.motions [ i ] );

				break;

		}

	}

}

void physics::solving_pull ( const space& in, const solve_step& step, motion& one ) {

	one.velocity = one.velocity * one.linear_keep + one.pull;
	one.angular_velocity = one.angular_velocity * one.angular_keep + one.twist;

	if ( one.frame > 0 )
		solving_turn ( in.frames [ one.frame - 1 ], in.bodies [ one.body ].locks, step.small, one );

	float speed = stock::length ( one.velocity );
	float spin = stock::length ( one.angular_velocity );

	if ( speed > in.settings.speed_most )
		one.velocity = one.velocity * ( in.settings.speed_most / speed );

	if ( spin > step.turn_most )
		one.angular_velocity = one.angular_velocity * ( step.turn_most / spin );

}

void physics::solving_turn ( const space_frame& of, uint32_t locks, float step, motion& one ) {

	stock::vector3 loose = bodies_angular_free ( locks );
	float spin = stock::length ( of.spin );

	one.angular_velocity = one.angular_velocity - of.spinning_up * loose * step;

	if ( !( spin > 0.0f ) )
		return;

	stock::vector3 moved = stock::rotate ( stock::axis_angle ( of.spin / spin, spin * step * -2.0f ), one.velocity ) - one.velocity;
	stock::vector3 turned = stock::rotate ( stock::axis_angle ( of.spin / spin, -spin * step ), one.angular_velocity ) - one.angular_velocity;

	one.velocity = one.velocity + bodies_held ( one, moved * bodies_linear_free ( locks ) );
	one.angular_velocity = one.angular_velocity + turned * loose;

}

void physics::solving_ready ( space& in, const solve_step& step, int32_t group ) {

	step_room& room = in.room;
	const lane_group& from = room.groups [ group ];
	contact_lanes& one = room.lanes [ group ];

	one = contact_lanes ( );

	for ( int32_t lane = 0; lane < from.count; lane++ )
		one.contacts [ lane ] = room.pushing [ room.contact_colors.order [ from.first + lane ] ];

	lanes_prepare ( in.contacts, in.bodies, room.motions, step.contact, one );

	if ( one.driven )
		surfaces_lanes ( in, one );

}

void physics::solving_finish ( space& in, float step, const motion& state ) {

	body& one = in.bodies [ state.body ];
	pose place;

	one.velocity = state.velocity;
	one.angular_velocity = state.angular_velocity;
	place.rotation = stock::normalize ( state.delta_rotation * one.place.rotation );
	place.position = one.center + state.delta_position - stock::rotate ( place.rotation, one.local_center );
	bodies_place ( one, place, one.block );
	one.force = { 0.0f, 0.0f, 0.0f };
	one.torque = { 0.0f, 0.0f, 0.0f };
	space_measure_box ( in, one );

	if ( one.kind != body_kind::DYNAMIC )
		return;

	float speed = stock::length ( one.velocity ) + one.reach * stock::length ( one.angular_velocity );

	if ( !one.can_sleep || !one.has_shape || !in.settings.sleeping || speed > in.settings.sleep_speed )
		one.sleep_time = 0.0f;
	else
		one.sleep_time += step;

}