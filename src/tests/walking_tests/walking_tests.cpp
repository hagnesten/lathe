#include "tests/walking_tests/walking_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"

int32_t tests::walking_box ( physics::space& into, stock::vector3 at, stock::vector3 half, stock::quaternion turned ) {

	physics::body_definition made;

	made.kind = physics::body_kind::STATIC;
	made.position = at;
	made.rotation = turned;
	made.collider.half = half;

	return physics::space_add_body ( into, made );

}

void tests::walking_go ( physics::space& in, const physics::walk_settings& how, const stock::list < physics::walk_order >& keys, double seconds, int32_t rate, walked& out ) {

	double step = 1.0 / static_cast < double > ( rate );
	int32_t ticks = static_cast < int32_t > ( seconds * static_cast < double > ( rate ) + 0.5 );
	int32_t next = 0;
	physics::walk_order held;
	stock::list < physics::walk_order > orders;
	stock::list < physics::walk_event > events;

	for ( int32_t tick = 0; tick < ticks; tick++ ) {

		double from = static_cast < double > ( tick ) * step;

		orders.clear ( );
		events.clear ( );
		held.time = 0.0;
		held.jump = false;
		orders.push ( held );

		while ( next < keys.count ( ) && keys [ next ].time < from + step ) {

			held = keys [ next++ ];
			held.time = stock::max ( held.time - from, 0.0 );
			orders.push ( held );

		}

		physics::walking_step ( in, how, orders.data ( ), orders.count ( ), step, out.state, events );

		for ( physics::walk_event& one : events ) {

			one.time += from;
			out.events.push ( one );

		}

	}

}

int32_t tests::walking_count ( const walked& of, physics::walk_happening kind ) {

	int32_t count = 0;

	for ( const physics::walk_event& one : of.events )
		count += one.kind == kind ? 1 : 0;

	return count;

}

const physics::walk_event* tests::walking_event ( const walked& of, physics::walk_happening kind, int32_t which ) {

	for ( const physics::walk_event& one : of.events )
		if ( one.kind == kind && which-- == 0 )
			return &one;

	return nullptr;

}

void tests::walking_reaches_speed_and_stops_where_the_sums_say ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked one;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );
	one.state.grounded = true;
	how.quicken = 20.0;
	how.slow = 40.0;
	keys.push ( { 0.1037, { 1.0, 0.0, 0.0 } } );
	walking_go ( ground, how, keys, 1.0, 64, one );
	report.close ( one.state.place.x, 0.5 * 5.0 * 0.25 + 5.0 * ( 1.0 - 0.1037 - 0.25 ), 1.0e-6, "a key pressed at 103.7 ms gains 20 m/s each second up to 5 and is where the sums put it at one second" );
	report.close ( one.state.velocity.x, 5.0, 1.0e-9, "at full speed" );

	double before = one.state.place.x;

	keys.clear ( );
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	keys.push ( { 0.0113, { } } );
	walking_go ( ground, how, keys, 1.0, 64, one );
	report.close ( one.state.place.x - before, 5.0 * 0.0113 + 5.0 * 5.0 / ( 2.0 * 40.0 ), 1.0e-6, "let go 11.3 ms into a tick it stops v squared over twice the braking further on" );
	report.expect ( one.state.velocity.x == 0.0 && one.state.place.z == 0.0 && stock::abs ( one.state.place.y ) < 1.0e-6, "and stands still on the ground" );

}

void tests::walking_jumps_as_high_and_far_as_the_sums_say ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked one;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );
	one.state.grounded = true;
	one.state.velocity.x = 5.0;
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	keys.push ( { 0.2071, { 1.0, 0.0, 0.0 }, true } );

	double rise = stock::sqrt ( 2.0 * 9.81 * how.jump_height );
	double aloft = 2.0 * rise / 9.81;

	walking_go ( ground, how, keys, 0.75, 128, one );

	double since = 0.75 - 0.2071;

	report.close ( one.state.place.y, rise * since - 0.5 * 9.81 * since * since, 1.0e-5, "a jump is on its parabola from the moment of the press" );
	keys.clear ( );
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	walking_go ( ground, how, keys, 0.75, 128, one );

	const physics::walk_event* landed = walking_event ( one, physics::walk_happening::LANDED, 0 );

	if ( !report.expect ( landed && walking_count ( one, physics::walk_happening::JUMPED ) == 1, "it lands once" ) )
		return;

	stock::writer line;

	line.add ( "0.75 s later it lands " ).fixed ( ( landed->time + 0.75 - ( 0.2071 + aloft ) ) * 1.0e6, 2 ).add ( " microseconds from two rises over g after the press, at the speed it left with" );
	report.expect ( stock::abs ( landed->time + 0.75 - ( 0.2071 + aloft ) ) < 2.0e-5 && stock::abs ( landed->speed - rise ) < 1.0e-3, line.get ( ) );

}

void tests::walking_is_the_same_at_every_tick_rate ( check& report ) {

	const physics::walk_happening kinds [ 3 ] = { physics::walk_happening::JUMPED, physics::walk_happening::LANDED, physics::walk_happening::LEFT };
	const int32_t rates [ WALKING_RATES ] = { 30, 60, 64, 128, 1000 };
	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked runs [ WALKING_RATES ];

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );
	walking_box ( ground, { 6.0f, 0.1f, 0.0f }, { 1.0f, 0.1f, 5.0f } );
	walking_box ( ground, { 7.5f, 0.2f, 0.0f }, { 0.5f, 0.2f, 5.0f } );
	walking_box ( ground, { 12.0f, 1.0f, 0.0f }, { 0.25f, 1.0f, 8.0f } );
	walking_box ( ground, { 8.0f, 0.0f, 14.0f }, { 8.0f, 0.5f, 5.0f }, stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, -0.3f ) );
	keys.push ( { 0.0137, { 1.0, 0.0, 0.0 } } );
	keys.push ( { 0.5211, { 1.0, 0.0, 0.3 }, true } );
	keys.push ( { 1.4003, { 1.0, 0.0, 0.0 }, true } );
	keys.push ( { 1.9512, { 0.7, 0.0, 0.7 } } );
	keys.push ( { 2.7777, { 0.0, 0.0, 1.0 }, true } );
	keys.push ( { 3.9090, { -1.0, 0.0, 0.2 } } );
	keys.push ( { 4.6161, { -1.0, 0.0, 0.0 }, true } );
	keys.push ( { 5.5005, { } } );

	for ( int32_t r = 0; r < WALKING_RATES; r++ ) {

		runs [ r ].state.grounded = true;
		walking_go ( ground, how, keys, 6.0, rates [ r ], runs [ r ] );

	}

	const walked& first = runs [ WALKING_RATES - 1 ];

	for ( int32_t r = 0; r + 1 < WALKING_RATES; r++ ) {

		double apart = stock::length ( runs [ r ].state.place - first.state.place );
		double late = 0.0;
		bool same = true;

		for ( physics::walk_happening kind : kinds ) {

			same = same && walking_count ( runs [ r ], kind ) == walking_count ( first, kind );

			for ( int32_t i = 0; same && i < walking_count ( first, kind ); i++ )
				late = stock::max ( late, stock::abs ( walking_event ( runs [ r ], kind, i )->time - walking_event ( first, kind, i )->time ) );

		}

		stock::writer line;

		line.add ( "six seconds of running, steps, a wall, a slope and jumps at " ).number ( rates [ r ] ).add ( " ticks a second end within a millimeter of 1000, off by " ).fixed ( apart * 1000.0, 4 ).add ( " mm, with every jump, landing and edge within 0.2 ms, off by " ).fixed ( late * 1000.0, 4 );
		report.expect ( same && apart < 0.001 && late < 0.0002, line.get ( ) );

	}

	report.expect ( walking_count ( first, physics::walk_happening::JUMPED ) == 4 && walking_count ( first, physics::walk_happening::BUMPED ) > 0, "the run holds four jumps and meets the wall" );

}

void tests::walking_rounds_corners_alike_at_every_tick_rate ( check& report ) {

	const int32_t rates [ WALKING_RATES ] = { 30, 60, 64, 128, 1000 };
	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked runs [ WALKING_RATES ];

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );
	walking_box ( ground, { 4.0f, 1.0f, 0.0f }, { 1.0f, 1.0f, 1.0f } );
	keys.push ( { 0.0137, { 1.0, 0.0, 0.0 } } );

	for ( int32_t r = 0; r < WALKING_RATES; r++ ) {

		runs [ r ].state.grounded = true;
		runs [ r ].state.place.z = 1.2;
		walking_go ( ground, how, keys, 3.0, rates [ r ], runs [ r ] );

	}

	const walked& first = runs [ WALKING_RATES - 1 ];

	report.close ( first.state.place.z, 1.35, 0.01, "pushed at a corner it rolls around it until it is a radius beside the block" );

	for ( int32_t r = 0; r + 1 < WALKING_RATES; r++ ) {

		double apart = stock::length ( runs [ r ].state.place - first.state.place );
		stock::writer line;

		line.add ( "and at " ).number ( rates [ r ] ).add ( " ticks a second it comes out within a centimeter of 1000, off by " ).fixed ( apart * 1000.0, 3 ).add ( " mm" );
		report.expect ( apart < 0.01, line.get ( ) );

	}

}

void tests::walking_climbs_steps_and_slopes_and_stops_at_walls ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );

	for ( int32_t i = 0; i < 5; i++ )
		walking_box ( ground, { 3.0f + 0.3f * static_cast < float > ( i ), 0.1f + 0.1f * static_cast < float > ( i ), 0.0f }, { 0.15f, 0.1f + 0.1f * static_cast < float > ( i ), 1.0f } );

	walking_box ( ground, { 6.35f, 0.5f, 0.0f }, { 2.0f, 0.5f, 1.0f } );
	walking_box ( ground, { 3.0f, 0.2f, 10.0f }, { 0.5f, 0.2f, 1.0f } );

	stock::quaternion gentle = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::radians ( 30.0f ) );
	stock::quaternion sharp = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::radians ( 60.0f ) );

	walking_box ( ground, { 5.0f, 0.0f, 20.0f }, { 5.0f, 0.5f, 1.0f }, gentle );
	walking_box ( ground, { 5.0f, 0.0f, 30.0f }, { 5.0f, 0.5f, 1.0f }, sharp );
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );

	auto end = [ & ] ( double z ) {

		walked one;

		one.state.grounded = true;
		one.state.place.z = z;
		walking_go ( ground, how, keys, 1.2, 60, one );

		return one;

	};

	walked stairs = end ( 0.0 );

	report.expect ( stock::abs ( stairs.state.place.y - 1.0 ) < 1.0e-4 && stairs.state.place.x > 5.7, "five stairs of 20 cm are climbed at full speed" );

	walked ledge = end ( 10.0 );

	report.close ( ledge.state.place.x, 2.5 - how.radius, 0.003, "a ledge of 40 cm, more than the step, stops it a radius away" );

	walked hill = end ( 20.0 );
	double climb = hill.state.place.x;

	report.close ( hill.state.velocity.x, 5.0, 1.0e-6, "a slope of 30 degrees is walked up at full speed" );
	report.close ( hill.state.place.y, ( climb - 5.0 ) * stock::tan ( stock::radians ( 30.0 ) ) + 0.5 / stock::cos ( stock::radians ( 30.0 ) ) + how.radius * ( 1.0 / stock::cos ( stock::radians ( 30.0 ) ) - 1.0 ), 0.002, "on its surface" );

	walked cliff = end ( 30.0 );

	stock::writer line;

	line.add ( "and one of 60 degrees is not, at " ).fixed ( cliff.state.place.x, 4 ).letter ( ' ' ).fixed ( cliff.state.place.y, 4 ).letter ( ' ' ).fixed ( cliff.state.place.z, 4 ).add ( " with speed " ).fixed ( cliff.state.velocity.x, 6 );
	report.expect ( cliff.state.place.y < how.step && stock::abs ( cliff.state.velocity.x ) < 1.0e-6, line.get ( ) );

}

void tests::walking_leaves_edges_and_forgives_late_and_early_jumps ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	double edge = ( 2.0 + how.radius * ( 1.0 - WALKING_NARROW ) ) / 5.0;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 2.0f, 0.5f, 5.0f } );
	walking_box ( ground, { 10.0f, -3.5f, 0.0f }, { 20.0f, 0.5f, 5.0f } );

	auto run = [ & ] ( double press ) {

		stock::list < physics::walk_order > keys;
		walked one;

		one.state.grounded = true;
		one.state.velocity.x = 5.0;
		keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
		keys.push ( { press, { 1.0, 0.0, 0.0 }, true } );
		walking_go ( ground, how, keys, 1.9, 60, one );

		return one;

	};

	walked late = run ( edge + 0.09 );
	walked later = run ( edge + 0.11 );
	const physics::walk_event* left = walking_event ( late, physics::walk_happening::LEFT, 0 );

	report.expect ( left && stock::abs ( left->time - edge ) < 0.0005, "it leaves an edge when it no longer touches it" );
	report.same ( walking_count ( late, physics::walk_happening::JUMPED ), 1, "a jump 90 ms after the edge still counts" );
	report.same ( walking_count ( later, physics::walk_happening::JUMPED ), 0, "one 110 ms after does not" );

	double fall = stock::sqrt ( 2.0 * 3.0 / 9.81 );
	double lands = edge + fall;
	walked early = run ( lands - 0.09 );
	walked earlier = run ( lands - 0.11 );
	const physics::walk_event* landed = walking_event ( early, physics::walk_happening::LANDED, 0 );
	const physics::walk_event* jumped = walking_event ( early, physics::walk_happening::JUMPED, 0 );

	report.expect ( landed && jumped && landed->time == jumped->time && stock::abs ( landed->time - lands ) < 0.0005, "a jump asked for 90 ms before landing happens at the landing" );
	report.same ( walking_count ( earlier, physics::walk_happening::JUMPED ), 0, "one asked for 110 ms before does not" );

}

void tests::walking_crouches_under_and_stands_when_it_fits ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked tall;
	walked low;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );
	walking_box ( ground, { 4.0f, 2.0f, 0.0f }, { 2.0f, 0.5f, 5.0f } );
	tall.state.grounded = true;
	low.state.grounded = true;
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	walking_go ( ground, how, keys, 1.5, 60, tall );
	report.expect ( tall.state.place.x < 2.0, "standing it does not fit under a beam at 1.5 meters" );
	keys [ 0 ].crouch = true;
	walking_go ( ground, how, keys, 1.5, 60, low );
	report.expect ( stock::abs ( low.state.place.x - ( 2.5 * 1.5 - 2.5 * 2.5 / 100.0 ) ) < 1.0e-6, "crouched it walks under at its crouching speed" );
	keys [ 0 ].crouch = false;
	walking_go ( ground, how, keys, 0.1, 60, low );
	report.expect ( low.state.crouched, "and stays down while the beam is over it" );
	walking_go ( ground, how, keys, 1.5, 60, low );
	report.expect ( !low.state.crouched && low.state.place.x > 6.0, "until it comes out and stands up by itself" );

}

void tests::walking_rides_what_it_stands_on ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked one;

	physics::space_start ( ground, { } );
	physics::body_definition made;

	made.kind = physics::body_kind::KINEMATIC;
	made.position = { 0.0f, -0.25f, 0.0f };
	made.collider.half = { 2.0f, 0.25f, 2.0f };
	made.velocity = { 1.0f, 0.5f, 0.0f };
	made.angular_velocity = { 0.0f, 0.5f, 0.0f };
	physics::space_add_body ( ground, made );
	one.state.grounded = true;
	one.state.place.x = 1.0;

	for ( int32_t tick = 0; tick < 60; tick++ ) {

		walking_go ( ground, how, keys, 1.0 / 60.0, 60, one );
		physics::space_step ( ground, 1.0f / 60.0f );

	}

	walking_go ( ground, how, keys, 1.0 / 60.0, 60, one );
	report.close ( one.state.place.y, 0.5, 0.001, "a lift that rises half a meter takes the one on it along" );
	report.close ( one.state.place.x, 1.0 + stock::cos ( 0.5 ), 0.002, "with its slide and its turn" );
	report.close ( one.state.place.z, -stock::sin ( 0.5 ), 0.002, "about its middle" );
	keys.push ( { 0.0, { }, true } );
	walking_go ( ground, how, keys, 1.0 / 60.0, 60, one );
	report.close ( one.state.velocity.y + 9.81 / 60.0, 0.5 + stock::sqrt ( 2.0 * 9.81 ), 0.001, "and a jump from it keeps its speed" );

}

int32_t tests::walking_pool ( physics::space& into, stock::vector3 at, stock::vector3 half ) {

	physics::body_definition made;

	made.kind = physics::body_kind::STATIC;
	made.position = at;
	made.collider.half = half;
	made.collider.sensor = true;

	return physics::space_add_body ( into, made );

}

void tests::walking_swims_as_the_sums_say ( check& report ) {

	physics::space ground;
	physics::walk_settings how;
	stock::list < physics::walk_order > keys;
	walked one;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -10.5f, 0.0f }, { 50.0f, 0.5f, 50.0f } );

	physics::walk_water pool = { walking_pool ( ground, { 0.0f, -5.0f, 0.0f }, { 20.0f, 5.0f, 20.0f } ), 0.0, { 0.0, 0.0, 0.5 } };

	how.waters = &pool;
	how.water_count = 1;
	one.state.place.y = 2.0;
	keys.push ( { 0.0, { 0.0, 0.0, 0.0 } } );
	walking_go ( ground, how, keys, 1.0, 64, one );

	const physics::walk_event* began = walking_event ( one, physics::walk_happening::SWIM_BEGAN, 0 );

	report.expect ( began && one.state.swimming && !one.state.grounded, "a fall into water becomes a swim" );
	report.close ( began ? began->time : 0.0, stock::sqrt ( 2.0 * 3.35 / 9.81 ), 1.0e-6, "once 1.35 of its 1.8 meters are under, 3.35 meters down" );
	keys.clear ( );
	walking_go ( ground, how, keys, 9.0, 64, one );
	report.close ( one.state.place.y, -1.35, 1.0e-6, "it rises again and floats with three quarters under water" );
	report.close ( one.state.velocity.z, 0.5, 1.0e-6, "and drifts with the current" );
	one.state.place.z = 0.0;
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	walking_go ( ground, how, keys, 1.0, 64, one );
	report.close ( one.state.velocity.x, 2.0, 1.0e-6, "it swims at two meters a second" );

	double from = one.state.place.y;
	double highest = from;

	keys.clear ( );
	keys.push ( { 0.0, { }, true } );
	one.events.clear ( );

	for ( int32_t i = 0; i < 100; i++ ) {

		walking_go ( ground, how, keys, 0.01, 1000, one );
		keys.clear ( );
		highest = stock::max ( highest, one.state.place.y );

	}

	report.close ( highest - from, 1.6, 0.0005, "a jump at the surface lifts it 1.6 meters out" );
	report.expect ( walking_count ( one, physics::walk_happening::SWIM_ENDED ) == 1 && walking_count ( one, physics::walk_happening::JUMPED ) == 1, "which ends the swim" );
	keys.push ( { 0.0, { 0.0, -1.0, 0.0 } } );
	walking_go ( ground, how, keys, 6.0, 64, one );
	report.close ( one.state.place.y, -10.0, 0.01, "asked to go down it reaches the bottom" );
	report.expect ( one.state.swimming && !one.state.grounded, "and still swims there" );
	keys.clear ( );
	keys.push ( { 0.0, { 1.0, 0.0, 0.0 } } );
	one.state.place = { 18.0, -5.0, 0.0 };
	one.state.velocity = { };
	walking_go ( ground, how, keys, 1.5, 64, one );
	report.expect ( !one.state.swimming && one.state.place.x > 20.0 && one.state.velocity.y < 0.0, "past the side of the water it falls" );

}

void tests::walking_swims_alike_at_every_tick_rate ( check& report ) {

	const int32_t rates [ WALKING_RATES ] = { 30, 60, 64, 128, 1000 };
	walked runs [ WALKING_RATES ];

	for ( int32_t r = 0; r < WALKING_RATES; r++ ) {

		physics::space ground;
		physics::walk_settings how;
		stock::list < physics::walk_order > keys;

		physics::space_start ( ground, { } );
		walking_box ( ground, { -5.0f, -2.5f, 0.0f }, { 5.0f, 2.5f, 5.0f } );
		walking_box ( ground, { 6.0f, -5.5f, 0.0f }, { 12.0f, 0.5f, 5.0f } );
		walking_box ( ground, { 7.373f, -2.989f, 0.0f }, { 6.0f, 0.5f, 5.0f }, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::radians ( 25.0f ) ) );
		walking_box ( ground, { 17.6f, -2.5f, 0.0f }, { 5.0f, 2.5f, 5.0f } );

		physics::walk_water pool = { walking_pool ( ground, { 6.3f, -2.6f, 0.0f }, { 6.3f, 2.4f, 5.0f } ), -0.2, { } };

		how.waters = &pool;
		how.water_count = 1;
		runs [ r ].state.place.x = -2.0;
		runs [ r ].state.grounded = true;
		keys.push ( { 0.0137, { 1.0, 0.0, 0.0 } } );
		keys.push ( { 1.8071, { 0.6, -0.8, 0.0 } } );
		keys.push ( { 2.5333, { 1.0, 1.0, 0.0 } } );
		keys.push ( { 5.7119, { 1.0, 0.0, 0.3 } } );
		walking_go ( ground, how, keys, 7.0, rates [ r ], runs [ r ] );

	}

	const walked& best = runs [ WALKING_RATES - 1 ];

	report.expect ( best.state.grounded && stock::abs ( best.state.place.y ) < 0.001 && best.state.place.x > 13.0, "off a deck, under water, up again and over a ramp it walks ashore" );
	report.expect ( walking_count ( best, physics::walk_happening::SWIM_BEGAN ) == 1 && walking_count ( best, physics::walk_happening::SWIM_ENDED ) == 1, "in one swim" );

	for ( int32_t r = 0; r + 1 < WALKING_RATES; r++ ) {

		double apart = stock::length ( runs [ r ].state.place - best.state.place );
		double late = 0.0;

		for ( int32_t k = 0; k < 2; k++ ) {

			const physics::walk_event* mine = walking_event ( runs [ r ], k == 0 ? physics::walk_happening::SWIM_BEGAN : physics::walk_happening::SWIM_ENDED, 0 );
			const physics::walk_event* wanted = walking_event ( best, k == 0 ? physics::walk_happening::SWIM_BEGAN : physics::walk_happening::SWIM_ENDED, 0 );

			late = stock::max ( late, mine && wanted ? stock::abs ( mine->time - wanted->time ) : 1.0 );

		}

		report.expect ( apart < 0.005, stock::writer ( ).add ( "it ends within 5 mm at " ).number ( rates [ r ] ).add ( " and 1000 ticks a second, off by " ).fixed ( apart * 1000.0, 4 ).add ( " mm" ).get ( ) );
		report.expect ( late < 0.002, stock::writer ( ).add ( "with the swim's ends within 2 ms, off by " ).fixed ( late * 1000.0, 4 ).add ( " ms" ).get ( ) );

	}

}

void tests::walking_starts_on_the_ground_it_touches ( check& report ) {

	const double depths [ 4 ] = { 0.0, 0.0000001, 0.002, 0.2 };
	stock::list < physics::walk_order > keys;
	physics::walk_settings how;

	how.radius = 0.3;

	for ( double deep : depths ) {

		int32_t fallen = 0;

		for ( int32_t i = 0; i < 200; i++ ) {

			float across = static_cast < float > ( i ) * 0.0371f - 3.7f;
			physics::space ground;
			walked one;

			physics::space_start ( ground, { } );
			walking_box ( ground, { across, -0.5f, 1.0f - across * 0.3f }, { 4.5f, 0.5f, 4.5f } );
			one.state.place = { 0.0, -deep, -0.8 };
			walking_go ( ground, how, keys, 0.5, 60, one );
			fallen += one.state.grounded && stock::abs ( one.state.place.y ) < 0.00001 ? 0 : 1;

		}

		report.expect ( fallen == 0, stock::writer ( ).add ( "a walker that starts " ).fixed ( deep * 1000.0, 4 ).add ( " mm inside the ground stands on it wherever the ground lies, " ).number ( fallen ).add ( " of 200 fell" ).get ( ) );

	}

	physics::space high;
	walked one;

	physics::space_start ( high, { } );
	walking_box ( high, { 0.0f, 0.5f, 0.0f }, { 4.0f, 0.5f, 4.0f } );
	one.state.place = { 0.0, 0.2, 0.0 };
	walking_go ( high, how, keys, 0.25, 60, one );
	report.expect ( !one.state.grounded && one.state.place.y < 0.2, "one deeper inside than it can step is not lifted out" );

	const double heights [ 3 ] = { 0.0004, 0.05, 1.5 };

	for ( double above : heights ) {

		physics::space ground;
		walked falling;

		physics::space_start ( ground, { } );
		walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 4.0f, 0.5f, 4.0f } );
		falling.state.place = { 0.0, above, 0.0 };
		walking_go ( ground, how, keys, 1.0, 60, falling );
		report.expect ( falling.state.grounded && stock::abs ( falling.state.place.y ) < 0.00001 && walking_count ( falling, physics::walk_happening::LANDED ) == 1, stock::writer ( ).add ( "one that starts " ).fixed ( above * 1000.0, 1 ).add ( " mm above the ground lands on it once" ).get ( ) );

		const physics::walk_event* landed = walking_event ( falling, physics::walk_happening::LANDED, 0 );

		if ( landed && above > 0.01 )
			report.expect ( landed->time <= stock::sqrt ( 2.0 * above / how.gravity ) && landed->time > stock::sqrt ( 2.0 * ( above - ARCS_SKIN * 1.1 ) / how.gravity ), "after the time the fall takes, to its last millimeter" );

	}

	physics::space walled;
	walked stuck;

	physics::space_start ( walled, { } );
	walking_box ( walled, { 0.0f, 1.5f, 0.0f }, { 2.0f, 1.5f, 2.0f } );
	stuck.state.place = { 0.0, 1.0, 0.0 };
	walking_go ( walled, how, keys, 0.1, 60, stuck );
	report.expect ( !stuck.state.grounded && stuck.state.place.y < 1.0 && walking_count ( stuck, physics::walk_happening::LANDED ) == 0, "one deep inside a wall does not count as standing" );

}

void tests::walking_tests ( suite& into ) {

	into.add ( "walking_reaches_speed_and_stops_where_the_sums_say", walking_reaches_speed_and_stops_where_the_sums_say );
	into.add ( "walking_jumps_as_high_and_far_as_the_sums_say", walking_jumps_as_high_and_far_as_the_sums_say );
	into.add ( "walking_is_the_same_at_every_tick_rate", walking_is_the_same_at_every_tick_rate );
	into.add ( "walking_rounds_corners_alike_at_every_tick_rate", walking_rounds_corners_alike_at_every_tick_rate );
	into.add ( "walking_climbs_steps_and_slopes_and_stops_at_walls", walking_climbs_steps_and_slopes_and_stops_at_walls );
	into.add ( "walking_swims_as_the_sums_say", walking_swims_as_the_sums_say );
	into.add ( "walking_swims_alike_at_every_tick_rate", walking_swims_alike_at_every_tick_rate );
	into.add ( "walking_leaves_edges_and_forgives_late_and_early_jumps", walking_leaves_edges_and_forgives_late_and_early_jumps );
	into.add ( "walking_crouches_under_and_stands_when_it_fits", walking_crouches_under_and_stands_when_it_fits );
	into.add ( "walking_rides_what_it_stands_on", walking_rides_what_it_stands_on );
	into.add ( "walking_starts_on_the_ground_it_touches", walking_starts_on_the_ground_it_touches );

}