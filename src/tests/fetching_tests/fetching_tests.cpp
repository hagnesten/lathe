#include "tests/fetching_tests/fetching_tests.h"
#include "tests/tailing_tests/tailing_tests.h"
#include "content/packs/mounting/mounting.h"
#include "os/files/folders/folders.h"
#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "ship/player/player.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::web_bench::~web_bench ( ) {

	stop.store ( 1 );

	if ( thread.started ( ) )
		thread.join ( );

	os::tcp_close ( listener );

}

bool tests::web_bench_start ( web_bench& bench, check& report ) {

	if ( bench.bytes.empty ( ) )
		for ( int32_t i = 0; i < FETCHING_TESTS_SIZE; i++ )
			bench.bytes.push ( static_cast < uint8_t > ( i * 13 + ( i >> 7 ) ) );

	return report.expect ( os::tcp_listen ( bench.listener, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE && os::tcp_local ( bench.listener, bench.place ) == os::socket_error::NONE && bench.thread.start ( web_bench_work, &bench ), "a small web server runs on this PC" );

}

void tests::web_bench_work ( void* given ) {

	web_bench& bench = *static_cast < web_bench* > ( given );

	while ( bench.stop.load ( ) == 0 ) {

		os::socket_watch watch = os::tcp_watch ( bench.listener, true, false );
		os::tcp_socket to;
		os::net_address from;
		stock::list < char > held;

		os::sockets_wait ( &watch, 1, 20000000 );

		if ( os::tcp_accept ( bench.listener, to, from ) != os::socket_error::NONE )
			continue;

		for ( ;; ) {

			char letter = 0;
			int32_t got = 0;

			if ( os::steady_receive ( to, &letter, 1, got, FETCHING_TESTS_PATIENCE, &bench.stop ) != os::socket_error::NONE )
				break;

			if ( held.empty ( ) && letter == 22 )
				break;

			held.push ( letter );

			if ( stock::text ( held.data ( ), held.count ( ) ).ends ( "\r\n\r\n" ) ) {

				web_bench_answer ( bench, to, stock::text ( held.data ( ), held.count ( ) ) );

				break;

			}

		}

		os::tcp_finish ( to );

		for ( int32_t got = 1; got > 0; ) {

			char rest [ 64 ];

			if ( os::steady_receive ( to, rest, 64, got, 200000000, &bench.stop ) != os::socket_error::NONE )
				break;

		}

		os::tcp_close ( to );

	}

}

void tests::web_bench_answer ( web_bench& bench, const os::tcp_socket& to, const stock::text& asked ) {

	web_habit habit = static_cast < web_habit > ( bench.habit.load ( ) );
	int32_t range = asked.find ( "Range: bytes=" );
	uint32_t from = 0;
	stock::writer head;
	int32_t size = bench.bytes.count ( );

	bench.asked.add ( 1 );

	if ( range >= 0 && habit != web_habit::NO_RANGES && habit != web_habit::FLICKERS ) {

		stock::scan_natural ( asked.get ( ) + range + 13, asked.size ( ) - range - 13, from );
		bench.resumed.add ( 1 );

	}

	if ( habit == web_habit::LOSES || asked.starts ( "GET /nothing" ) )
		head.add ( "HTTP/1.1 404 Not Found\r\nContent-Length: 4\r\n\r\ngone" );
	else if ( habit == web_habit::MOVES && !asked.starts ( "GET /moved" ) )
		head.add ( "HTTP/1.1 302 Found\r\nLocation: /moved/here\r\nContent-Length: 0\r\n\r\n" );
	else if ( habit == web_habit::CHUNKED )
		head.add ( "HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n" );
	else if ( from > 0 )
		head.add ( "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes " ).number ( from ).letter ( '-' ).number ( size - 1 ).letter ( '/' ).number ( size ).add ( "\r\nContent-Length: " ).number ( size - static_cast < int32_t > ( from ) ).add ( "\r\n\r\n" );
	else
		head.add ( "HTTP/1.1 200 OK\r\ncontent-length: " ).number ( size ).add ( "\r\n\r\n" );

	bool sends = !stock::text ( head.get ( ), head.size ( ) ).ends ( "gone" ) && head.size ( ) > 0 && !( habit == web_habit::MOVES && !asked.starts ( "GET /moved" ) );

	os::steady_send ( to, head.get ( ), head.size ( ), FETCHING_TESTS_PATIENCE, &bench.stop );

	if ( !sends )
		return;

	if ( habit != web_habit::CHUNKED ) {

		int32_t end = habit == web_habit::BREAKS ? stock::min ( size, static_cast < int32_t > ( from ) + 100000 ) : habit == web_habit::FLICKERS ? 50000 + bench.asked.load ( ) % 2 * 50000 : size;

		os::steady_send ( to, bench.bytes.data ( ) + from, end - static_cast < int32_t > ( from ), FETCHING_TESTS_PATIENCE, &bench.stop );

		return;

	}

	for ( int32_t at = 0; at < size; at += 70001 ) {

		int32_t part = stock::min ( 70001, size - at );
		stock::text line = stock::writer ( ).hex ( static_cast < uint32_t > ( part ), 5 ).add ( ";name=value\r\n" ).take ( );

		os::steady_send ( to, line.get ( ), line.size ( ), FETCHING_TESTS_PATIENCE, &bench.stop );
		os::steady_send ( to, bench.bytes.data ( ) + at, part, FETCHING_TESTS_PATIENCE, &bench.stop );
		os::steady_send ( to, "\r\n", 2, FETCHING_TESTS_PATIENCE, &bench.stop );

	}

	os::steady_send ( to, "0\r\nTrailer: x\r\n\r\n", 17, FETCHING_TESTS_PATIENCE, &bench.stop );

}

stock::text tests::web_bench_address ( const web_bench& bench, const char* path ) {

	return stock::writer ( ).add ( WEB_START ).add ( os::address_print ( bench.place ) ).add ( path ).take ( );

}

bool tests::web_bench_sink_start ( void* given, int64_t, int64_t ) {

	static_cast < stock::list < uint8_t >* > ( given )->clear ( );

	return true;

}

bool tests::web_bench_sink_take ( void* given, const uint8_t* bytes, int32_t size ) {

	static_cast < stock::list < uint8_t >* > ( given )->add ( bytes, size );

	return true;

}

void tests::web_addresses_are_read ( check& report ) {

	const char* const bad [ 5 ] = { "ftp://files.example.com", "ws://files.example.com", "http://a b", "http://x/\r\nHost: y", "files.example.com" };
	net::place at;
	stock::text why;

	report.expect ( content::web_read ( stock::text ( "http://files.example.com:8080/a/b.billet" ), at, why ) && at.host == "files.example.com" && at.port == 8080 && at.path == "/a/b.billet", "a web address comes apart" );
	report.expect ( content::web_read ( stock::text ( "https://files.example.com" ), at, why ) && at.secure && at.port == 443, "one that is kept secret too" );

	for ( const char* one : bad )
		report.expect ( !content::web_read ( stock::text ( one ), at, why ) && why.find ( "is no web address" ) > 0, one );

	report.expect ( content::web_join ( stock::text ( "http://a/b" ), stock::text ( "big wood.billet" ) ) == "http://a/b/big%20wood.billet", "a name with a space is written the web's way" );

}

void tests::a_plain_server_is_no_secret_one ( check& report ) {

	web_bench bench;
	stock::list < uint8_t > got;
	stock::text why;
	content::web_sink sink { &got, web_bench_sink_start, web_bench_sink_take };

	if ( !web_bench_start ( bench, report ) )
		return;

	stock::text address = stock::writer ( ).add ( "https://" ).add ( os::address_print ( bench.place ) ).add ( "/wood" ).take ( );
	content::web_said said = content::web_get ( address, 0, sink, nullptr, why );

	report.expect ( said != content::web_said::FINE && got.empty ( ) && !why.empty ( ), "nothing is taken from a server that cannot prove who it is" );

}
void tests::downloads_come_whole_whatever_the_server_does ( check& report ) {

	web_bench bench;
	stock::text root;
	const char* const names [ 5 ] = { "a plain server", "one that sends chunks", "one that breaks off", "one that cannot send parts", "one that moved" };

	if ( !web_bench_start ( bench, report ) || !report.expect ( os::folder_temp_make ( "fetching", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	for ( int32_t i = 0; i < 5; i++ ) {

		content::download one;
		content::wanted_file wanted;
		stock::list < uint8_t > got;

		bench.habit.store ( i );
		one.rest = 1000000;
		wanted.address = web_bench_address ( bench, "/parts/wood.billet" );
		wanted.path = stock::path_join ( root, stock::writer ( ).add ( "deep/" ).number ( i ).take ( ) );
		wanted.size = bench.bytes.count ( );
		stock::sha256_of ( bench.bytes.data ( ), bench.bytes.count ( ), wanted.sum );
		content::download_begin ( one, wanted );
		one.thread.join ( );
		report.expect ( one.stage.load ( ) == static_cast < int32_t > ( content::download_stage::READY ) && os::file_load ( wanted.path, got ) == os::file_error::NONE && got.count ( ) == bench.bytes.count ( ) && stock::bytes_equal ( got.data ( ), bench.bytes.data ( ), got.count ( ) ), one.why.empty ( ) ? names [ i ] : one.why.get ( ) );
		report.expect ( !os::file_exists ( stock::writer ( ).add ( wanted.path ).add ( DOWNLOADS_ENDING ).take ( ) ), "nothing half done stays" );

	}

	report.expect ( bench.resumed.load ( ) >= 2, stock::writer ( ).add ( "a download that breaks off goes on from there, " ).number ( bench.resumed.load ( ) ).add ( " times" ).take ( ).get ( ) );
	os::folder_remove_tree ( root );

}

void tests::downloads_go_on_where_they_stopped ( check& report ) {

	web_bench bench;
	stock::text root;

	if ( !web_bench_start ( bench, report ) || !report.expect ( os::folder_temp_make ( "fetching", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	for ( int32_t round = 0; round < 2; round++ ) {

		content::download one;
		content::wanted_file wanted;
		stock::list < uint8_t > half;
		int32_t before = bench.resumed.load ( );

		wanted.address = web_bench_address ( bench, "/wood" );
		wanted.path = stock::path_join ( root, "wood" );
		wanted.size = bench.bytes.count ( );
		stock::sha256_of ( bench.bytes.data ( ), bench.bytes.count ( ), wanted.sum );
		half.add ( bench.bytes.data ( ), 200000 );
		half [ 1000 ] ^= round == 1 ? 1 : 0;
		os::file_save ( stock::path_join ( root, "wood" DOWNLOADS_ENDING ), half );
		content::download_begin ( one, wanted );
		one.thread.join ( );

		report.expect ( one.stage.load ( ) == static_cast < int32_t > ( content::download_stage::READY ) && bench.resumed.load ( ) - before == 1 && bench.asked.load ( ) == 1 + round * 2, one.why.empty ( ) ? round == 0 ? "a half file from an earlier run is finished" : "a damaged half file is found out, and the whole comes again" : one.why.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::downloads_refuse_what_is_not_theirs ( check& report ) {

	web_bench bench;
	stock::text root;
	const char* const paths [ 3 ] = { "/wood", "/nothing", "/wood" };
	const char* const said [ 3 ] = { "is not the file the game was shipped with", "answered 404, not found, for /nothing", "bytes where the game expects" };

	if ( !web_bench_start ( bench, report ) || !report.expect ( os::folder_temp_make ( "fetching", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	for ( int32_t i = 0; i < 3; i++ ) {

		content::download one;
		content::wanted_file wanted;

		one.rest = 1000000;
		wanted.address = web_bench_address ( bench, paths [ i ] );
		wanted.path = stock::path_join ( root, "wood" );
		wanted.size = bench.bytes.count ( ) - ( i == 2 ? 1 : 0 );
		content::download_begin ( one, wanted );
		one.thread.join ( );
		report.expect ( one.stage.load ( ) == static_cast < int32_t > ( content::download_stage::FAILED ) && one.why.find ( said [ i ] ) >= 0 && !os::file_exists ( wanted.path ), one.why.get ( ) );

	}

	os::folder_remove_tree ( root );

}

void tests::downloads_give_up_on_a_server_that_gets_nowhere ( check& report ) {

	web_bench bench;
	stock::text root;

	if ( !web_bench_start ( bench, report ) || !report.expect ( os::folder_temp_make ( "fetching", root ) == os::file_error::NONE, "a folder is made" ) )
		return;

	content::download one;
	content::wanted_file wanted;

	bench.habit.store ( static_cast < int32_t > ( web_habit::FLICKERS ) );
	one.rest = 1000000;
	wanted.address = web_bench_address ( bench, "/wood" );
	wanted.path = stock::path_join ( root, "wood" );
	wanted.size = bench.bytes.count ( );
	content::download_begin ( one, wanted );
	one.thread.join ( );
	report.expect ( one.stage.load ( ) == static_cast < int32_t > ( content::download_stage::FAILED ) && one.why.ends ( "broke off" ) && bench.asked.load ( ) <= DOWNLOADS_TRIES + 1, one.why.get ( ) );

	os::folder_remove_tree ( root );

}

void tests::parts_are_fetched_while_a_game_runs ( check& report ) {

	web_bench bench;
	stock::text root;
	ship::ship_result made;

	if ( !tailing_ship ( report, "parts_are_fetched_while_a_game_runs", root, made, "art" ) ) {

		if ( !root.empty ( ) )
			os::folder_remove_tree ( root );

		return;

	}

	ship::player_state played;
	ship::game_manifest game;
	ship::manifest_pack listed;
	stock::lines_writer written;
	stock::list < uint8_t > bytes;
	stock::list < stock::text > came;
	stock::text folder = stock::path_parent ( made.game );
	stock::text pack = stock::path_join ( folder, "parts/art.billet" );
	stock::text why;

	listed.part = stock::text ( "art" );
	report.expect ( content::download_sum ( pack, listed.sum, listed.size ) && os::file_load ( pack, bench.bytes ) == os::file_error::NONE && os::file_remove ( pack ) == os::file_error::NONE, "the part leaves the game's folder for the web" );

	if ( !web_bench_start ( bench, report ) )
		return;

	os::file_load ( made.game, bytes );
	ship::manifest_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), game, why );
	game.host = web_bench_address ( bench, "/sign" );
	game.packs.push ( listed );
	ship::manifest_write ( game, written );
	os::file_replace ( made.game, written.out.get ( ), written.out.size ( ) );
	report.expect ( ship::player_open ( played, made.game, why ) && ship::player_ticks ( played, 1, nullptr ), why.empty ( ) ? "the game starts without it" : why.get ( ) );

	for ( int64_t end = os::clock_now ( ) + FETCHING_TESTS_PATIENCE; came.empty ( ) && why.empty ( ) && os::clock_now ( ) < end; ) {

		ship::player_ticks ( played, 1, nullptr );
		ship::player_parts ( played, os::clock_now ( ), came, why );
		os::clock_rest ( 1000000 );

	}

	report.expect ( came.count ( ) == 2 && came [ 0 ] == "art/hero.png" && came [ 1 ] == "art/post.pattern" && bench.asked.load ( ) == 1 && content::mounting_exists ( stock::path_join ( folder, "art/hero.png" ) ), why.empty ( ) ? "its own code asks for the part, and the files are there" : why.get ( ) );
	ship::player_close ( played );
	report.expect ( ship::player_open ( played, made.game, why ) && content::mounting_exists ( stock::path_join ( folder, "art/hero.png" ) ), "the next start has it from the first tick" );
	ship::player_close ( played );
	os::file_remove ( pack );
	bench.habit.store ( static_cast < int32_t > ( web_habit::LOSES ) );
	came.clear ( );
	ship::player_open ( played, made.game, why );

	for ( int64_t end = os::clock_now ( ) + FETCHING_TESTS_PATIENCE; why.empty ( ) && os::clock_now ( ) < end; ) {

		ship::player_ticks ( played, 1, nullptr );
		ship::player_parts ( played, os::clock_now ( ), came, why );
		os::clock_rest ( 1000000 );

	}

	report.expect ( came.empty ( ) && why.starts ( "the part art did not come: 127.0.0.1 answered 404" ), why.get ( ) );
	ship::player_close ( played );
	os::folder_remove_tree ( root );

}

void tests::fetching_tests ( suite& into ) {

	into.add ( "web_addresses_are_read", web_addresses_are_read );
	into.add ( "a_plain_server_is_no_secret_one", a_plain_server_is_no_secret_one );
	into.add ( "downloads_come_whole_whatever_the_server_does", downloads_come_whole_whatever_the_server_does );
	into.add ( "downloads_go_on_where_they_stopped", downloads_go_on_where_they_stopped );
	into.add ( "downloads_refuse_what_is_not_theirs", downloads_refuse_what_is_not_theirs );
	into.add ( "downloads_give_up_on_a_server_that_gets_nowhere", downloads_give_up_on_a_server_that_gets_nowhere );
	into.add ( "parts_are_fetched_while_a_game_runs", parts_are_fetched_while_a_game_runs );

}