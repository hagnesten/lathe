#include "tests/match_feed_tests/match_feed_tests.h"
#include "tests/keyed_tests/keyed_tests.h"
#include "world/resources/resources.h"
#include "os/time/clock/clock.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

int32_t tests::match_feed_type ( world::world& in, bool resource ) {

	world::type_record made;
	world::field_record team = world::field_make ( "team", world::field_kind::ENUM, 4 );
	stock::text why;
	int32_t type = -1;

	team.names.push ( stock::text ( "red" ) );
	team.names.push ( stock::text ( "blue" ) );
	made.name = stock::text ( resource ? "test::round" : "test::score" );
	made.role = resource ? world::type_role::RESOURCE : world::type_role::COMPONENT;
	made.size = 24;
	made.align = 8;
	made.fields.push ( world::field_make ( "kills", world::field_kind::INT16, 0 ) );
	made.fields.push ( team );
	made.fields.push ( world::field_make ( "seed", world::field_kind::UINT64, 8 ) );
	made.fields.push ( world::field_make ( "spread", world::field_kind::FLOAT32, 16, 2 ) );
	world::types_add ( in.types, made, type, why );

	return type;

}

stock::text tests::match_feed_take ( check& report, match::match_feed& from, world::world& in, os::tcp_socket& at, int64_t& now ) {

	os::tcp_socket caller;
	os::net_address who;
	stock::writer got;
	char piece [ 512 ];
	const char* answer = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
	int32_t count = 0;
	bool answered = false;
	int64_t until = os::clock_now ( ) + MATCH_FEED_TEST_WAIT;

	do {

		match::feeding_update ( from, in, now );
		now += 10000000;

		if ( caller.state == os::tcp_state::CLOSED && !answered )
			os::tcp_accept ( at, caller, who );

		while ( os::tcp_receive ( caller, piece, sizeof ( piece ), count ) == os::socket_error::NONE )
			got.add ( piece, count );

		stock::json_document read;
		stock::text all = got.take ( );
		int32_t body = all.find ( "\r\n\r\n" );

		if ( !answered && body > 0 && stock::json_read ( all.get ( ) + body + 4, all.size ( ) - body - 4, read ) ) {

			os::tcp_send ( caller, answer, stock::length ( answer ), count );
			os::tcp_close ( caller );
			answered = true;

		}

		os::clock_rest ( 200000 );

	} while ( ( !answered || from.link.state != os::tcp_state::CLOSED ) && os::clock_now ( ) < until );

	os::tcp_close ( caller );
	report.expect ( answered, "a whole request with JSON in it arrives" );

	return got.take ( );

}

void tests::a_match_feed_posts_the_chosen_components ( check& report ) {

	world::world game;
	match::match_feed feed;
	os::tcp_socket door;
	os::net_address at;
	stock::text why;
	int64_t now = 1000000000ll;

	world::world_start ( game );

	int32_t score = match_feed_type ( game, false );
	int32_t round = match_feed_type ( game, true );
	const int32_t types [ 2 ] = { score, game.types.net_entity };
	world::entity player = world::world_create_with ( game, types, 2 );
	const uint32_t net = 7;
	const int32_t owner = 3;
	const int16_t kills = -2;
	const int32_t team = 1;
	const uint64_t seed = 18446744073709551615ull;
	const float spread [ 2 ] = { 0.5f, 2.0f };

	stock::bytes_copy ( world::world_write ( game, player, game.types.net_entity ), &net, 4 );
	stock::bytes_copy ( world::world_write ( game, player, game.types.net_entity ) + 4, &owner, 4 );

	uint8_t* cell = world::world_write ( game, player, score );

	stock::bytes_copy ( cell, &kills, 2 );
	stock::bytes_copy ( cell + 4, &team, 4 );
	stock::bytes_copy ( cell + 8, &seed, 8 );
	stock::bytes_copy ( cell + 16, spread, 8 );
	world::resource_add ( game, round );
	os::tcp_listen ( door, os::address_loopback ( os::address_family::V4, 0 ) );
	os::tcp_local ( door, at );

	if ( !report.expect ( match::feeding_open ( feed, stock::text ( "test::score, test::gone,test::round" ), stock::writer ( ).number ( at.port ).get ( ), why ) && feed.names.count ( ) == 3, why.get ( ) ) )
		return;

	stock::text got = match_feed_take ( report, feed, game, door, now );
	stock::text wanted = stock::writer ( ).add ( "POST / HTTP/1.1\r\nHost: 127.0.0.1:" ).number ( at.port ).add ( "\r\nContent-Type: application/json\r\n" ).take ( );

	report.expect ( got.starts ( wanted.get ( ) ), "it is an ordinary web request" );
	report.expect ( got.find ( "\"test::score\":[{\"id\":7,\"owner\":3,\"value\":{\"kills\":-2,\"team\":\"blue\",\"seed\":\"18446744073709551615\",\"spread\":[0.5,2.0]}}]" ) > 0, got.get ( ) );
	report.expect ( got.find ( "\"test::round\":{\"kills\":0," ) > 0 && got.find ( "test::gone" ) < 0, "a resource is sent once, and a name the game does not have not at all" );

	os::tcp_socket caller;
	os::net_address who;

	for ( int32_t i = 0; i < 1000; i++, now += 1000000 )
		match::feeding_update ( feed, game, now );

	report.expect ( os::tcp_accept ( door, caller, who ) == os::socket_error::EMPTY, "nothing is sent while nothing chosen changes" );

	const int16_t more = 9;

	stock::bytes_copy ( world::world_write ( game, player, score ), &more, 2 );
	got = match_feed_take ( report, feed, game, door, now );
	report.expect ( got.find ( "\"kills\":9" ) > 0, "a change is sent" );
	os::tcp_close ( door );

}

void tests::a_match_feed_lives_with_a_program_that_is_not_there ( check& report ) {

	world::world game;
	match::match_feed feed;
	match::match_feed wrong;
	os::tcp_socket door;
	os::tcp_socket caller;
	os::net_address at;
	os::net_address who;
	stock::text why;
	int64_t now = 1000000000ll;
	const char* ports [ 4 ] = { "", "0", "65536", "80a" };

	world::world_start ( game );
	match_feed_type ( game, false );

	for ( const char* port : ports )
		report.expect ( !match::feeding_open ( wrong, stock::text ( "test::score" ), port, why ), "only a port is taken, so nothing can be sent to another computer" );

	report.expect ( !match::feeding_open ( wrong, stock::text ( " , " ), "3000", why ) && why == "the project's feed setting names no components to send", why.get ( ) );
	os::tcp_listen ( door, os::address_loopback ( os::address_family::V4, 0 ) );
	os::tcp_local ( door, at );
	match::feeding_open ( feed, stock::text ( "test::score" ), stock::writer ( ).number ( at.port ).get ( ), why );
	match::feeding_update ( feed, game, now );

	os::socket_watch waiting = os::tcp_watch ( door, true, false );

	os::sockets_wait ( &waiting, 1, MATCH_FEED_TEST_WAIT );
	report.expect ( os::tcp_accept ( door, caller, who ) == os::socket_error::NONE, "a program takes the connection" );

	for ( int32_t i = 0; i < 100; i++, now += 10000000 )
		match::feeding_update ( feed, game, now );

	report.expect ( feed.link.state == os::tcp_state::OPEN && feed.told == 0, "and never answers" );

	for ( int32_t i = 0; i < 101; i++, now += 10000000 )
		match::feeding_update ( feed, game, now );

	report.expect ( feed.link.state == os::tcp_state::CLOSED, "after two seconds it is given up" );
	os::tcp_close ( caller );
	os::tcp_close ( door );

}

void tests::a_match_feed_sends_lists_and_maps ( check& report ) {

	world::world game;
	world::type_record bag;
	match::match_feed feed;
	stock::json_writer said;
	stock::text why;
	int32_t held = TYPES_NONE;

	world::world_start ( game );
	keyed_type ( game );
	bag.name = stock::text ( "test::bag" );
	bag.size = 24;
	bag.align = 8;

	const char* names [ 3 ] = { "scores", "friends", "packed" };
	const world::field_kind kinds [ 3 ] = { world::field_kind::INT32, world::field_kind::ENTITY, world::field_kind::BUFFER };

	for ( int32_t i = 0; i < 3; i++ ) {

		world::field_record field = world::field_make ( names [ i ], world::field_kind::BUFFER, i * 8 );

		field.item = kinds [ i ];
		bag.fields.push ( stock::move ( field ) );

	}

	if ( !report.expect ( world::types_add ( game.types, stock::move ( bag ), held, why ), why.get ( ) ) )
		return;

	const int32_t types [ 3 ] = { world::types_find ( game.types, "game::shop" ), held, game.types.net_entity };
	world::entity owner = world::world_create_with ( game, types, 3 );
	const uint32_t net = 7;
	const int32_t scores [ 3 ] = { 4, -5, 6 };
	const world::entity friends [ 2 ] = { owner, world::entity ( ) };
	const uint8_t packed [ 2 ] = { 1, 2 };
	const int32_t offers [ 6 ] = { 3, 20, 0, 8, 70, 0 };
	const int64_t debt = 9;
	uint8_t debts [ 16 ];

	stock::bytes_copy ( world::world_write ( game, owner, game.types.net_entity ), &net, 4 );
	stock::bytes_copy ( debts, &owner, 8 );
	stock::bytes_copy ( debts + 8, &debt, 8 );

	world::store_handle lists [ 3 ] = { };
	world::store_handle maps [ 3 ] = { };

	world::store_put ( game.data, lists [ 0 ], scores, sizeof ( scores ) );
	world::store_put ( game.data, lists [ 1 ], friends, sizeof ( friends ) );
	world::store_put ( game.data, lists [ 2 ], packed, sizeof ( packed ) );
	world::store_put ( game.data, maps [ 1 ], offers, sizeof ( offers ) );
	world::store_put ( game.data, maps [ 2 ], debts, sizeof ( debts ) );
	stock::bytes_copy ( world::world_write ( game, owner, held ), lists, sizeof ( lists ) );
	stock::bytes_copy ( world::world_write ( game, owner, types [ 0 ] ), maps, sizeof ( maps ) );
	feed.names.push ( stock::text ( "test::bag" ) );
	feed.names.push ( stock::text ( "game::shop" ) );
	match::feeding_say ( feed, game, said );
	report.expect ( stock::text ( said.out.get ( ), said.out.size ( ) ) == "{\"test::bag\":[{\"id\":7,\"owner\":-1,\"value\":{\"scores\":[4,-5,6],\"friends\":[7,null]}}],\"game::shop\":[{\"id\":7,\"owner\":-1,\"value\":{\"reach\":[],\"offers\":[{\"key\":3,\"value\":{\"cost\":20,\"off\":0.0}},{\"key\":8,\"value\":{\"cost\":70,\"off\":0.0}}],\"debts\":[{\"key\":7,\"value\":\"9\"}]}}]}", said.out.get ( ) );

}

void tests::match_feed_tests ( suite& into ) {

	into.add ( "a_match_feed_posts_the_chosen_components", a_match_feed_posts_the_chosen_components );
	into.add ( "a_match_feed_sends_lists_and_maps", a_match_feed_sends_lists_and_maps );
	into.add ( "a_match_feed_lives_with_a_program_that_is_not_there", a_match_feed_lives_with_a_program_that_is_not_there );

}