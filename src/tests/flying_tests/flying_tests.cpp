#include "tests/flying_tests/flying_tests.h"
#include "tests/walking_tests/walking_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::flying_go ( const physics::space& in, const physics::fly_settings& how, double release, double seconds, int32_t rate, physics::fly_state& state, stock::list < physics::fly_event >& events ) {

	double step = 1.0 / static_cast < double > ( rate );
	stock::list < physics::fly_event > now;

	for ( int32_t tick = 0; static_cast < double > ( tick ) * step < release + seconds; tick++ ) {

		double from = static_cast < double > ( tick ) * step;

		if ( from + step <= release )
			continue;

		now.clear ( );
		physics::flying_step ( in, how, stock::max ( release - from, 0.0 ), step, state, now );

		for ( physics::fly_event& one : now ) {

			one.time += from - release;
			events.push ( one );

		}

	}

}

void tests::flying_lands_where_the_sums_say_from_any_moment ( check& report ) {

	physics::space ground;
	physics::fly_settings how;
	double worst = 0.0;
	double late = 0.0;

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 60.0f, 0.5f, 60.0f } );

	double fall = ( 6.0 + stock::sqrt ( 36.0 + 2.0 * 9.81 * 1.5 ) ) / 9.81;

	for ( int32_t i = 0; i < 40; i++ ) {

		physics::fly_state state;
		stock::list < physics::fly_event > events;

		state.place = { 0.0, 1.6, 0.0 };
		state.velocity = { 12.0, 6.0, -3.0 };
		flying_go ( ground, how, 0.1 + 0.00137 * static_cast < double > ( i ), 1.6, 64, state, events );

		if ( !report.expect ( events.count ( ) > 0, "every throw lands" ) )
			return;

		worst = stock::max ( worst, stock::max ( stock::abs ( static_cast < double > ( events [ 0 ].point.x ) - 12.0 * fall ), stock::abs ( static_cast < double > ( events [ 0 ].point.z ) + 3.0 * fall ) ) );
		late = stock::max ( late, stock::abs ( events [ 0 ].time - fall ) );

	}

	stock::writer line;

	line.add ( "forty throws let go of at moments spread over three ticks land within 3 mm of the place and 0.2 ms of the time the sums give, off by " ).fixed ( worst * 1000.0, 3 ).add ( " mm and " ).fixed ( late * 1000.0, 4 ).add ( " ms" );
	report.expect ( worst < 0.003 && late < 0.0002, line.get ( ) );

}

void tests::flying_keeps_what_a_rolling_ball_keeps ( check& report ) {

	physics::space ground;
	physics::fly_settings how;
	const double across [ 2 ] = { 3.5, 35.0 };

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 60.0f, 0.5f, 60.0f } );

	for ( double speed : across ) {

		physics::fly_state state;
		stock::list < physics::fly_event > events;
		double into = stock::sqrt ( 2.0 * 9.81 * 2.0 );

		state.place = { -20.0, 2.1, 0.0 };
		state.velocity = { speed, 0.0, 0.0 };
		flying_go ( ground, how, 0.0, 0.7, 60, state, events );
		report.expect ( events.count ( ) == 1, "it has bounced once" );
		report.close ( state.velocity.x, speed == 3.5 ? 2.5 : speed - 0.3 * 1.4 * into, 0.001, "a slow ball starts to roll and keeps five sevenths of its speed; a fast one slips and loses what friction takes" );

	}

}

void tests::flying_bounces_and_rests_the_same_at_every_tick_rate ( check& report ) {

	const int32_t rates [ 4 ] = { 30, 64, 128, 1000 };
	physics::space ground;
	physics::fly_settings how;
	physics::fly_state ends [ 4 ];
	stock::list < physics::fly_event > events [ 4 ];

	physics::space_start ( ground, { } );
	walking_box ( ground, { 0.0f, -0.5f, 0.0f }, { 60.0f, 0.5f, 60.0f } );
	walking_box ( ground, { 8.0f, 2.0f, 0.0f }, { 0.5f, 2.0f, 10.0f } );

	for ( int32_t r = 0; r < 4; r++ ) {

		ends [ r ].place = { 0.0, 1.6, 0.0 };
		ends [ r ].velocity = { 9.0, 4.0, 2.0 };
		flying_go ( ground, how, 0.0123, 8.0, rates [ r ], ends [ r ], events [ r ] );

	}

	report.expect ( ends [ 3 ].resting && ends [ 3 ].place.x < 7.4 && events [ 3 ].count ( ) >= 4, "a ball thrown at a wall comes back off it, bounces, slides and lies still" );
	report.close ( ends [ 3 ].place.y, 0.1, 0.002, "a radius over the ground" );

	for ( int32_t r = 0; r < 3; r++ ) {

		double apart = stock::length ( ends [ r ].place - ends [ 3 ].place );
		double late = 0.0;
		bool same = events [ r ].count ( ) == events [ 3 ].count ( );
		stock::writer line;

		for ( int32_t i = 0; same && i < events [ r ].count ( ); i++ )
			late = stock::max ( late, stock::abs ( events [ r ] [ i ].time - events [ 3 ] [ i ].time ) );

		line.add ( "at " ).number ( rates [ r ] ).add ( " ticks a second it comes to rest within a millimeter of 1000 after the same " ).number ( events [ r ].count ( ) ).add ( " touches, off by " ).fixed ( apart * 1000.0, 4 ).add ( " mm and " ).fixed ( late * 1000.0, 4 ).add ( " ms" );
		report.expect ( same && apart < 0.001 && late < 0.0002, line.get ( ) );

	}

}

void tests::flying_tests ( suite& into ) {

	into.add ( "flying_lands_where_the_sums_say_from_any_moment", flying_lands_where_the_sums_say_from_any_moment );
	into.add ( "flying_keeps_what_a_rolling_ball_keeps", flying_keeps_what_a_rolling_ball_keeps );
	into.add ( "flying_bounces_and_rests_the_same_at_every_tick_rate", flying_bounces_and_rests_the_same_at_every_tick_rate );

}