#include "tests/streams_tests/streams_tests.h"
#include "world/cells/cells.h"
#include "stock/numbers/random/random.h"

constinit tests::streams_stage tests::streams_now;

void tests::streams_take ( lathe::context& at, streams_draws& into ) {

	lathe::random dice;

	dice.at = &at;
	into.own = dice.start ( ).next ( );

	for ( int32_t i = 0; i < 2; i++ )
		into.each [ i ] = dice.start ( streams_now.who [ i ] ).next ( );

}

void tests::streams_left ( lathe::context& at ) {

	streams_take ( at, streams_now.left );

}

void tests::streams_right ( lathe::context& at ) {

	streams_take ( at, streams_now.right );

}

int32_t tests::streams_entry ( lathe::registry* into ) {

	lathe::system_info left;
	lathe::system_info right;

	left.name = "streams_left";
	left.run = streams_left;
	right.name = "streams_right";
	right.run = streams_right;

	return into->calls->system_add ( into, &left ) >= 0 && into->calls->system_add ( into, &right ) >= 0 ? 0 : 1;

}

tests::streams_stage tests::streams_run ( int64_t tick, uint64_t seed, int32_t before, uint32_t shared, jobs::pool* on ) {

	world::world game;
	world::schedule plan;
	code::module_host host;
	stock::text why;
	lathe::tick step;
	lathe::random_settings settings;

	streams_now = streams_stage ( );
	world::world_start ( game );
	code::module_host_start ( host, game, plan );

	if ( !code::module_register ( host, streams_entry, why ) )
		return streams_now;

	for ( int32_t i = 0; i < before; i++ )
		world::world_create ( game );

	for ( int32_t i = 0; i < 2; i++ ) {

		world::entity made = world::world_create ( game );

		if ( shared != 0 ) {

			lathe::net_entity id;

			id.id = shared + static_cast < uint32_t > ( i );
			world::cells_put ( game, made, game.types.net_entity, id );

		}

		streams_now.who [ i ] = world::cells_entity ( made );

	}

	step.number = tick;
	settings.seed = seed;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &step, sizeof ( step ) );
	stock::bytes_copy ( world::resource_add ( game, game.types.random_settings ), &settings, sizeof ( settings ) );
	world::schedule_tick ( plan, game, on );

	return streams_now;

}

void tests::systems_draw_from_streams_of_their_own ( check& report ) {

	streams_stage got = streams_run ( 10, 1, 0, 0, nullptr );

	report.expect ( got.left.own != got.right.own && got.left.each [ 0 ] != got.right.each [ 0 ], "two systems draw different numbers on the same tick" );
	report.expect ( got.left.each [ 0 ] != got.left.each [ 1 ] && got.left.each [ 0 ] != got.left.own, "and so do two entities in one system" );
	report.expect ( !( streams_run ( 11, 1, 0, 0, nullptr ).left == got.left ), "the next tick draws others" );
	report.expect ( !( streams_run ( 10, 2, 0, 0, nullptr ).left == got.left ), "and so does another seed" );

}

void tests::random_streams_come_back_with_the_tick ( check& report ) {

	jobs::pool workers;
	streams_stage first = streams_run ( 500, 7, 0, 0, nullptr );

	streams_run ( 501, 7, 0, 0, nullptr );

	streams_stage again = streams_run ( 500, 7, 0, 0, nullptr );

	report.expect ( again.left == first.left && again.right == first.right, "going back to a tick draws its numbers again, with nothing kept" );
	workers.start ( 4 );

	streams_stage shared = streams_run ( 500, 7, 0, 0, &workers );

	workers.stop ( );
	report.expect ( shared.left == first.left && shared.right == first.right, "and so do systems running on several cores" );

}

void tests::networked_entities_draw_alike_on_every_machine ( check& report ) {

	streams_stage server = streams_run ( 90, 3, 0, 40, nullptr );
	streams_stage client = streams_run ( 90, 3, 5, 40, nullptr );

	report.expect ( server.who [ 0 ].index != client.who [ 0 ].index, "a client keeps the server's entities in other places" );
	report.expect ( server.left == client.left && server.right == client.right, "yet draws the server's numbers for them, so what it predicts holds" );

}

void tests::game_code_draws_the_engine_numbers ( check& report ) {

	stock::random_state engine = stock::random_seeded ( 2026, 9 );
	lathe::random_stream game;
	bool same = true;
	bool inside = true;
	double across = 0.0;
	double up = 0.0;

	game.state = engine.state;
	game.increment = engine.increment;

	for ( int32_t i = 0; i < 2000; i++ ) {

		uint32_t bound = static_cast < uint32_t > ( i ) * 2147483u;

		same = same && game.next ( ) == stock::random_next ( engine );
		same = same && game.below ( bound ) == stock::random_below ( engine, bound );
		same = same && game.range ( -i, i ) == stock::random_range ( engine, -i, i );
		same = same && game.unit ( ) == stock::random_unit ( engine );
		same = same && game.between ( -2.0f, 6.0f ) == stock::random_between ( engine, -2.0f, 6.0f );
		same = same && game.chance ( 0.3f ) == stock::random_chance ( engine, 0.3f );

	}

	report.expect ( same, "a stream in game code gives the engine's numbers, bit for bit" );

	for ( int32_t i = 0; i < 20000; i++ ) {

		lathe::vector2 at = game.in_circle ( 3.0f );

		inside = inside && at.x * at.x + at.y * at.y <= 9.001f;
		across += at.x;
		up += at.y;

	}

	report.expect ( inside, "points in a circle stay in it" );
	report.close ( across / 20000.0, 0.0, 0.05, "and spread evenly from side to side" );
	report.close ( up / 20000.0, 0.0, 0.05, "and up and down" );

}

void tests::streams_tests ( suite& into ) {

	into.add ( "systems_draw_from_streams_of_their_own", systems_draw_from_streams_of_their_own );
	into.add ( "random_streams_come_back_with_the_tick", random_streams_come_back_with_the_tick );
	into.add ( "networked_entities_draw_alike_on_every_machine", networked_entities_draw_alike_on_every_machine );
	into.add ( "game_code_draws_the_engine_numbers", game_code_draws_the_engine_numbers );

}