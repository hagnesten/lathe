#include "tests/sight_tests/sight_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

net::sight_body tests::sight_standing ( double x, double y, double z, uint32_t net ) {

	net::sight_body made;

	made.used = true;
	made.net = net;
	made.center [ 0 ] = x;
	made.center [ 1 ] = y;
	made.center [ 2 ] = z;
	made.half [ 0 ] = 0.5f;
	made.half [ 1 ] = 1.0f;
	made.half [ 2 ] = 0.5f;
	made.speed = 8.0f;
	made.climb = 5.0f;

	return made;

}

bool tests::sight_inside ( const net::sight_wall& wall, const double* place ) {

	const stock::vector3 offset = { static_cast < float > ( place [ 0 ] - wall.center [ 0 ] ), static_cast < float > ( place [ 1 ] - wall.center [ 1 ] ), static_cast < float > ( place [ 2 ] - wall.center [ 2 ] ) };
	const stock::vector3 local = stock::rotate ( stock::conjugate ( wall.turn ), offset );

	return stock::abs ( local.x ) <= wall.half [ 0 ] && stock::abs ( local.y ) <= wall.half [ 1 ] && stock::abs ( local.z ) <= wall.half [ 2 ];

}

bool tests::sight_line_blocked ( const net::sight_wall& wall, const double* from, const double* to ) {

	double ends [ 2 ] [ 3 ] = { };
	double enter = 0.0;
	double leave = 1.0;

	for ( int32_t e = 0; e < 2; e++ ) {

		const double* place = e == 0 ? from : to;

		stock::vector3 local = stock::rotate ( stock::conjugate ( wall.turn ), stock::vector3 { static_cast < float > ( place [ 0 ] - wall.center [ 0 ] ), static_cast < float > ( place [ 1 ] - wall.center [ 1 ] ), static_cast < float > ( place [ 2 ] - wall.center [ 2 ] ) } );

		ends [ e ] [ 0 ] = local.x;
		ends [ e ] [ 1 ] = local.y;
		ends [ e ] [ 2 ] = local.z;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		double start = ends [ 0 ] [ i ];
		double step = ends [ 1 ] [ i ] - start;

		if ( step == 0.0 && stock::abs ( start ) > wall.half [ i ] )
			return false;

		if ( step == 0.0 )
			continue;

		double one = ( -wall.half [ i ] - start ) / step;
		double other = ( wall.half [ i ] - start ) / step;

		enter = stock::max ( enter, stock::min ( one, other ) );
		leave = stock::min ( leave, stock::max ( one, other ) );

	}

	return enter <= leave;

}

void tests::a_wall_hides_only_what_nobody_can_see_soon ( check& report ) {

	net::sight_wall wall;

	wall.half [ 0 ] = 10.0f;
	wall.half [ 1 ] = 5.0f;
	wall.half [ 2 ] = 0.2f;

	net::sight_body near = sight_standing ( 0.0, 0.0, -5.0, 1 );
	net::sight_body far = sight_standing ( 0.0, 0.0, 5.0, 2 );

	report.expect ( net::sight_between ( wall, near, far ), "a wall 20 m wide hides two players standing on either side of its middle" );
	far.center [ 2 ] = -8.0;
	report.expect ( !net::sight_between ( wall, near, far ), "but not two on the same side" );
	far.center [ 2 ] = 5.0;
	far.center [ 0 ] = 19.0;
	report.expect ( !net::sight_between ( wall, near, far ), "nor one seen past its end: the line from 0.5 m right of the middle to 19.5 m right crosses the wall's plane at 10 m" );
	far.center [ 0 ] = 15.0;
	report.expect ( net::sight_between ( wall, near, far ), "at 15 m that line still crosses inside the wall" );
	far.lead = 0.25f;
	report.expect ( !net::sight_between ( wall, near, far ), "until both may run 2 m further in the quarter second it takes to tell a client" );
	near.center [ 2 ] = -0.8;
	far.center [ 0 ] = 0.0;
	far.center [ 2 ] = 0.8;
	report.expect ( net::sight_between ( wall, near, far ), "two against the wall's faces stay hidden, since neither can run through it" );

}

void tests::a_hidden_player_could_not_have_been_seen ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 4711 );
	int32_t hidden = 0;
	int32_t open = 0;
	int32_t lines = 0;
	int32_t seen = 0;

	for ( int32_t round = 0; round < 4000; round++ ) {

		net::sight_wall wall;
		net::sight_body ends [ 2 ];

		wall.turn = stock::normalize ( stock::quaternion { stock::random_between ( dice, -0.2f, 0.2f ), stock::random_between ( dice, -1.0f, 1.0f ), stock::random_between ( dice, -0.2f, 0.2f ), stock::random_between ( dice, -1.0f, 1.0f ) } );
		wall.half [ 0 ] = stock::random_between ( dice, 2.0f, 12.0f );
		wall.half [ 1 ] = stock::random_between ( dice, 2.0f, 8.0f );
		wall.half [ 2 ] = stock::random_between ( dice, 0.1f, 2.0f );

		for ( int32_t e = 0; e < 2; e++ ) {

			ends [ e ] = sight_standing ( stock::random_between ( dice, -12.0f, 12.0f ), stock::random_between ( dice, -2.0f, 2.0f ), stock::random_between ( dice, -12.0f, 12.0f ), 1 + e );
			ends [ e ].turn = stock::normalize ( stock::quaternion { 0.0f, stock::random_between ( dice, -1.0f, 1.0f ), 0.0f, 1.0f } );
			ends [ e ].lead = stock::random_between ( dice, 0.0f, 0.3f );

		}

		if ( sight_inside ( wall, ends [ 0 ].center ) || sight_inside ( wall, ends [ 1 ].center ) )
			continue;

		if ( !net::sight_between ( wall, ends [ 0 ], ends [ 1 ] ) ) {

			open++;

			continue;

		}

		hidden++;

		for ( int32_t line = 0; line < 20; line++ ) {

			double places [ 2 ] [ 3 ] = { };
			bool reached = true;

			for ( int32_t e = 0; e < 2; e++ ) {

				const net::sight_body& one = ends [ e ];
				float lead = stock::max ( ends [ 0 ].lead, ends [ 1 ].lead );
				stock::vector3 part = stock::rotate ( one.turn, stock::vector3 { stock::random_between ( dice, -one.half [ 0 ], one.half [ 0 ] ), stock::random_between ( dice, -one.half [ 1 ], one.half [ 1 ] ), stock::random_between ( dice, -one.half [ 2 ], one.half [ 2 ] ) } );

				places [ e ] [ 0 ] = one.center [ 0 ] + part.x + stock::random_between ( dice, -0.7f, 0.7f ) * one.speed * lead;
				places [ e ] [ 1 ] = one.center [ 1 ] + part.y + stock::random_between ( dice, -1.0f, 1.0f ) * one.climb * lead;
				places [ e ] [ 2 ] = one.center [ 2 ] + part.z + stock::random_between ( dice, -0.7f, 0.7f ) * one.speed * lead;
				reached = reached && !sight_line_blocked ( wall, one.center, places [ e ] );

			}

			lines += reached ? 1 : 0;
			seen += reached && !sight_line_blocked ( wall, places [ 0 ], places [ 1 ] ) ? 1 : 0;

		}

	}

	report.expect ( hidden > 200 && open > 200 && lines > 1000, stock::text ( stock::writer ( ).number ( hidden ).add ( " pairs hidden and " ).number ( open ).add ( " not, among walls and players at random" ).get ( ) ).get ( ) );
	report.same ( seen, 0, stock::text ( stock::writer ( ).add ( "none of " ).number ( lines ).add ( " lines between points the hidden players could reach is open" ).get ( ) ).get ( ) );

}

void tests::a_player_behind_a_wall_is_not_sent_until_just_before_it_shows ( check& report ) {

	prediction_bench bench;
	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.02f;
	rough.seed = 61;

	if ( !report.expect ( prediction_open ( bench, &rough, 2.0 ), "a client connects through 40 ms each way" ) )
		return;

	world::type_registry& types = bench.server.types;
	double eye [ 3 ] = { };

	prediction_place ( bench.server, bench.avatar, eye );

	const int32_t parts [ 3 ] = { types.position, types.collider_3d, types.net_wall };
	const double middle [ 3 ] = { eye [ 0 ], 0.0, eye [ 2 ] + 6.0 };
	const float size [ 3 ] = { 12.0f, 20.0f, 0.4f };
	world::entity wall = world::world_create_with ( bench.server, parts, 3 );

	stock::bytes_copy ( world::world_write ( bench.server, wall, types.position ), middle, 24 );
	stock::bytes_copy ( world::world_write ( bench.server, wall, types.collider_3d ) + 4, size, 12 );
	world::world_add ( bench.server, bench.avatar, types.net_sight );

	world::entity runner = prediction_target ( bench, eye [ 0 ] - 1.0, eye [ 2 ] + 12.0, 0.0f, 100.0f );

	world::world_add ( bench.server, runner, types.net_sight );

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench, lathe::input ( ) );

	uint32_t net = net::ids_net ( bench.authority.replicas.ids, runner );

	report.expect ( net != 0 && bench.player.replicas.spawns == 1, "a second on, the client has heard of its own entity and of no other" );

	const float moving [ 2 ] = { 8.0f, 100.0f };

	stock::bytes_copy ( world::world_write ( bench.server, runner, bench.target ), moving, 8 );

	double told = 0.0;
	double shown = 0.0;

	for ( int32_t t = 0; t < PREDICTION_RATE * 3 && shown == 0.0; t++ ) {

		double place [ 3 ] = { };

		prediction_step ( bench, lathe::input ( ) );
		prediction_place ( bench.server, runner, place );

		double across = place [ 0 ] - eye [ 0 ];

		if ( told == 0.0 && net::ids_local ( bench.player.replicas.ids, net ).valid ( ) )
			told = across;

		if ( across > 11.5 )
			shown = across;

	}

	report.expect ( shown > 0.0, "it runs until its leading side, half a meter ahead, is past the wall's end as seen from the left side of the client's body, 11.6 m along" );
	report.expect ( told > 0.0 && told < 11.5 - 8.0 * 0.08, stock::text ( stock::writer ( ).add ( "the client has it before then, by more than the 80 ms round trip: at " ).fixed ( told, 2 ).add ( " m" ).get ( ) ).get ( ) );
	report.expect ( told > 2.0, "but not from the start" );

}

void tests::teammates_are_always_sent ( check& report ) {

	net::sight_book book;
	net::sight_wall wall;

	wall.half [ 0 ] = 10.0f;
	wall.half [ 1 ] = 5.0f;
	wall.half [ 2 ] = 0.2f;
	book.walls.push ( wall );
	book.bodies.push ( sight_standing ( 0.0, 0.0, -5.0, 1 ) );
	book.bodies.push ( sight_standing ( 0.0, 0.0, 5.0, 2 ) );
	report.expect ( net::sight_hidden ( book, 0, 1, 1 ) && net::sight_hidden ( book, 1, 0, 1 ), "two players on no team are hidden from each other" );
	book.bodies [ 0 ].team = 3;
	report.expect ( net::sight_hidden ( book, 0, 1, 2 ), "so are two on different teams" );
	book.bodies [ 1 ].team = 3;
	report.expect ( !net::sight_hidden ( book, 0, 1, 3 ), "teammates are not" );
	book.bodies [ 1 ].team = 4;
	book.bodies [ 1 ].used = false;
	report.expect ( !net::sight_hidden ( book, 0, 1, 4 ), "nor is an entity without net_sight" );

}

void tests::the_wall_that_hid_a_pair_is_tried_first ( check& report ) {

	net::sight_book book;

	book.hold = 16;

	for ( int32_t i = 0; i < 200; i++ ) {

		net::sight_wall wall;

		wall.center [ 0 ] = i * 40.0;
		wall.half [ 0 ] = 10.0f;
		wall.half [ 1 ] = 5.0f;
		wall.half [ 2 ] = 0.2f;
		book.walls.push ( wall );

	}

	for ( int32_t i = 0; i < 64; i++ )
		book.bodies.push ( sight_standing ( 150.0 * 40.0 + ( i % 8 ) * 0.5, 0.0, i % 2 == 0 ? -5.0 : 5.0, 1 + i ) );

	int32_t hidden = 0;

	for ( uint32_t snapshot = 1; snapshot <= 2; snapshot++ ) {

		book.tested = 0;
		hidden = 0;

		for ( int32_t a = 0; a < 64; a++ )
			for ( int32_t b = 0; b < 64; b++ )
				hidden += a != b && net::sight_hidden ( book, a, b, snapshot ) ? 1 : 0;

	}

	report.same ( hidden, 64 * 32, "each of 64 players is hidden from the 32 on the other side of wall 151" );
	report.expect ( book.tested == 64 * 32, stock::text ( stock::writer ( ).add ( "and from the second snapshot on that takes one wall a pair, not 200, and none for the pairs in sight: " ).number ( book.tested ).get ( ) ).get ( ) );

}

void tests::sight_tests ( suite& into ) {

	into.add ( "a_wall_hides_only_what_nobody_can_see_soon", a_wall_hides_only_what_nobody_can_see_soon );
	into.add ( "a_hidden_player_could_not_have_been_seen", a_hidden_player_could_not_have_been_seen );
	into.add ( "a_player_behind_a_wall_is_not_sent_until_just_before_it_shows", a_player_behind_a_wall_is_not_sent_until_just_before_it_shows );
	into.add ( "teammates_are_always_sent", teammates_are_always_sent );
	into.add ( "the_wall_that_hid_a_pair_is_tried_first", the_wall_that_hid_a_pair_is_tried_first );

}