#include "tests/lending_tests/lending_tests.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

bool tests::lending_bench::open ( check& report ) {

	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.02f;
	rough.seed = 77;

	if ( !report.expect ( prediction_open ( match, &rough, 2.0 ), "a player connects through 40 ms each way with 2% loss" ) )
		return false;

	world::type_registry& types = match.server.types;
	const int32_t parts [ 5 ] = { types.position, types.rotation, types.rigid_body_3d, types.net_entity, types.net_lent };

	crate = world::world_create_with ( match.server, parts, 5 );
	reinterpret_cast < lathe::net_lent* > ( world::world_write ( match.server, crate, types.net_lent ) )->slot = match.player.slot;
	steps ( PREDICTION_RATE );
	net = net::ids_net ( match.authority.replicas.ids, crate );
	seen = net::ids_local ( match.player.replicas.ids, net );

	return report.expect ( net::lending_slot ( match.client, seen ) == match.player.slot, "and is told that a crate is lent to it" );

}

void tests::lending_bench::move ( double by ) {

	reinterpret_cast < lathe::position* > ( world::world_write ( match.client, seen, match.client.types.position ) )->value.x += by;

}

void tests::lending_bench::steps ( int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		prediction_step ( match, lathe::input ( ) );

}

double tests::lending_bench::server_x ( ) const {

	double place [ 3 ] = { };

	prediction_place ( match.server, crate, place );

	return place [ 0 ];

}

double tests::lending_bench::client_x ( ) const {

	double place [ 3 ] = { };

	prediction_place ( match.client, seen, place );

	return place [ 0 ];

}

void tests::lending_bench::send ( const net::lent_state& given ) {

	stock::pack_writer out;

	net::lending_write ( out, given );
	net::server_side_message ( match.authority, match.player.slot, out.bytes, match.now );

}

void tests::a_lent_crate_goes_where_its_player_moves_it ( check& report ) {

	lending_bench bench;

	if ( !bench.open ( report ) )
		return;

	double apart = 0.0;

	for ( int32_t t = 0; t < PREDICTION_RATE * 2; t++ ) {

		bench.move ( 5.0 / PREDICTION_RATE );
		bench.steps ( 1 );
		apart = stock::max ( apart, bench.client_x ( ) - bench.server_x ( ) );

	}

	report.expect ( stock::abs ( bench.client_x ( ) - 10.0 ) < 1.0e-9, "two seconds at 5 m a second take it 10 m on the player's computer, untouched by the server's older answers" );
	report.expect ( apart > 0.0 && apart < 5.0 * 0.2, "the server has it less than 0.2 s behind all the way" );
	reinterpret_cast < lathe::rigid_body_3d* > ( world::world_write ( bench.match.client, bench.seen, bench.match.client.types.rigid_body_3d ) )->velocity.y = 3.0f;
	bench.steps ( PREDICTION_RATE / 2 );
	report.expect ( stock::abs ( bench.server_x ( ) - 10.0 ) < 1.0e-9, "and the same place once it rests" );
	report.same ( reinterpret_cast < const lathe::rigid_body_3d* > ( world::world_read ( bench.match.server, bench.crate, bench.match.server.types.rigid_body_3d ) )->velocity.y, 3.0f, "with its body's velocity" );
	net::lending_end ( bench.match.server, bench.crate );
	bench.steps ( PREDICTION_RATE / 2 );
	bench.move ( 1.0 );
	reinterpret_cast < lathe::position* > ( world::world_write ( bench.match.server, bench.crate, bench.match.server.types.position ) )->value.x = 4.0;
	bench.steps ( PREDICTION_RATE / 2 );
	report.expect ( net::lending_slot ( bench.match.client, bench.seen ) == LENDING_NOBODY && bench.server_x ( ) == 4.0 && stock::abs ( bench.client_x ( ) - 4.0 ) < 0.01, "after the loan the server alone moves it" );

}

void tests::a_loan_ends_when_its_player_goes_too_fast ( check& report ) {

	lending_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.move ( 60.0 );
	bench.steps ( PREDICTION_RATE / 2 );
	report.expect ( bench.server_x ( ) == 0.0 && net::lending_slot ( bench.match.server, bench.crate ) == LENDING_NOBODY, "60 m in a tick, at 20 m a second allowed, leaves the crate where it was and ends the loan" );
	report.expect ( stock::abs ( bench.client_x ( ) ) < 0.01, "and the player's computer puts it back" );

}

void tests::nobody_moves_what_is_not_lent_to_them ( check& report ) {

	lending_bench bench;

	if ( !bench.open ( report ) )
		return;

	net::lent_state given;

	net::lending_get ( bench.match.server, bench.crate, given );
	given.net = bench.net;
	given.values [ 0 ] = 0.5;
	given.tick = bench.match.authority.tick - PREDICTION_RATE;
	bench.send ( given );
	report.expect ( bench.server_x ( ) == 0.0, "a state older than one already taken changes nothing" );
	given.tick = bench.match.authority.tick + INPUTS_RING;
	bench.send ( given );
	report.expect ( bench.server_x ( ) == 0.0, "nor one from a tick far ahead" );
	given.tick = bench.match.authority.tick + INPUTS_RING / 2;
	given.net = net::ids_net ( bench.match.authority.replicas.ids, bench.match.avatar );
	bench.send ( given );
	report.expect ( bench.server_x ( ) == 0.0, "nor one for an entity that is not lent" );
	given.net = bench.net;
	reinterpret_cast < lathe::net_lent* > ( world::world_write ( bench.match.server, bench.crate, bench.match.server.types.net_lent ) )->slot = bench.match.player.slot + 1;
	bench.send ( given );
	report.expect ( bench.server_x ( ) == 0.0, "nor one for what is lent to somebody else" );
	reinterpret_cast < lathe::net_lent* > ( world::world_write ( bench.match.server, bench.crate, bench.match.server.types.net_lent ) )->slot = bench.match.player.slot;
	given.has [ 1 ] = true;
	bench.send ( given );
	report.expect ( bench.server_x ( ) == 0.0 && net::lending_slot ( bench.match.server, bench.crate ) == LENDING_NOBODY, "and one with a component the crate does not have ends the loan" );

}

void tests::a_loan_ends_with_its_players_connection ( check& report ) {

	lending_bench bench;

	if ( !bench.open ( report ) )
		return;

	net::client_side_close ( bench.match.player, bench.match.now );

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ ) {

		net::server_side_tick ( bench.match.authority, bench.match.now );
		bench.match.now += bench.match.step;

	}

	report.expect ( net::server_side_clients ( bench.match.authority ) == 0 && net::lending_slot ( bench.match.server, bench.crate ) == LENDING_NOBODY, "when the player leaves, the crate is the server's again" );

}

void tests::damaged_loans_are_refused ( check& report ) {

	net::lent_state given;
	stock::pack_writer out;
	stock::random_state dice = stock::random_seeded ( 811 );

	given.net = 7;
	given.tick = 900;
	given.has [ 0 ] = true;
	given.has [ 2 ] = true;
	given.values [ 0 ] = 12.5;
	given.values [ 8 ] = 1.0;
	net::lending_write ( out, given );

	net::lent_state back;
	stock::pack_reader whole ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( net::lending_read ( whole, back ) && back.net == 7 && back.tick == 900 && back.values [ 0 ] == 12.5 && back.has [ 2 ] && !back.has [ 4 ], "a state reads back as it was written" );
	given.values [ 8 ] = 1.1;
	out.clear ( );
	net::lending_write ( out, given );

	stock::pack_reader longer ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( !net::lending_read ( longer, back ), "a rotation that is not one is refused" );
	given.values [ 8 ] = 1.0;
	given.values [ 1 ] = stock::double_infinity;
	out.clear ( );
	net::lending_write ( out, given );

	stock::pack_reader endless ( out.bytes.data ( ), out.bytes.count ( ) );

	report.expect ( !net::lending_read ( endless, back ), "so is a place without an end" );
	given.values [ 1 ] = 0.0;
	out.clear ( );
	net::lending_write ( out, given );

	bool finite = true;

	for ( int32_t cut = 0; cut < out.bytes.count ( ); cut++ ) {

		stock::pack_reader part ( out.bytes.data ( ), cut );

		finite = finite && !net::lending_read ( part, back );

	}

	report.expect ( finite, "so is one cut short anywhere" );

	for ( int32_t round = 0; round < 20000; round++ ) {

		stock::list < uint8_t > torn = out.bytes;

		for ( int32_t i = 0; i < 4; i++ )
			torn [ stock::random_range ( dice, 0, torn.count ( ) - 1 ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		stock::pack_reader in ( torn.data ( ), torn.count ( ) );
		net::lent_state made;

		if ( !net::lending_read ( in, made ) )
			continue;

		for ( double value : made.values )
			finite = finite && stock::is_finite ( value );

	}

	report.expect ( finite, "and 20,000 torn ones never give a number that is not finite" );

}

void tests::lending_tests ( suite& into ) {

	into.add ( "a_lent_crate_goes_where_its_player_moves_it", a_lent_crate_goes_where_its_player_moves_it );
	into.add ( "a_loan_ends_when_its_player_goes_too_fast", a_loan_ends_when_its_player_goes_too_fast );
	into.add ( "nobody_moves_what_is_not_lent_to_them", nobody_moves_what_is_not_lent_to_them );
	into.add ( "a_loan_ends_with_its_players_connection", a_loan_ends_with_its_players_connection );
	into.add ( "damaged_loans_are_refused", damaged_loans_are_refused );

}