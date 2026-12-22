#include "tests/depot_tests/depot_tests.h"
#include "tests/cooking_tests/cooking_tests.h"
#include "content/cooking/serving/serving.h"
#include "os/files/folders/folders.h"
#include "os/network/steady/steady.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::depot_bench::~depot_bench ( ) {

	depot_stop ( *this );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

void tests::depot_work ( void* given ) {

	depot_bench& bench = *static_cast < depot_bench* > ( given );

	while ( bench.stop.load ( ) == 0 )
		content::keeper_step ( bench.keeper, DEPOT_TESTS_STEP );

}

bool tests::depot_start ( depot_bench& bench, const char* word, check& report ) {

	stock::text why;

	if ( bench.root.empty ( ) && !report.expect ( os::folder_temp_make ( "depot", bench.root ) == os::file_error::NONE, "a folder is made" ) )
		return false;

	if ( !report.expect ( content::keeper_open ( bench.keeper, stock::path_join ( bench.root, "shared" ), bench.keeper.place.port ? bench.keeper.place : os::address_loopback ( os::address_family::V4, 0 ), stock::text ( word ), why ), why.empty ( ) ? "the server opens" : why.get ( ) ) )
		return false;

	bench.stop.store ( 0 );

	return report.expect ( bench.thread.start ( depot_work, &bench ), "and runs" );

}

void tests::depot_stop ( depot_bench& bench ) {

	bench.stop.store ( 1 );

	if ( bench.thread.started ( ) )
		bench.thread.join ( );

	content::keeper_close ( bench.keeper );

}

stock::text tests::depot_place ( const depot_bench& bench ) {

	return stock::writer ( ).add ( SPEAKING_START ).add ( os::address_print ( bench.keeper.place ) ).take ( );

}

void tests::depot_fill ( stock::list < uint8_t >& out, int32_t size, int32_t salt ) {

	out.resize ( size );

	for ( int32_t i = 0; i < size; i++ )
		out [ i ] = static_cast < uint8_t > ( i * 7 + ( i >> 9 ) + salt );

}

void tests::depot_gives_back_what_it_was_given ( check& report ) {

	depot_bench bench;
	stock::list < uint8_t > small;
	stock::list < uint8_t > big;
	stock::list < uint8_t > got;
	content::speaking_figures figures;
	content::cache_key first = { 0x1234u, 0x5678u };
	content::cache_key second = { 0xFFFFFFFFFFFFFFFFull, 1u };

	content::courier_close ( );

	if ( !depot_start ( bench, "", report ) )
		return;

	stock::text place = depot_place ( bench );
	int32_t opened = content::courier_now.opened.load ( );

	depot_fill ( small, 100, 1 );
	depot_fill ( big, DEPOT_TESTS_BIG, 2 );
	report.expect ( content::courier_take ( place, bench.root, first, got ) == content::courier_said::MISSING, "an empty server has nothing" );
	report.expect ( content::courier_put ( place, bench.root, first, small ) == content::courier_said::FINE && content::courier_put ( place, bench.root, second, big ) == content::courier_said::FINE, "it takes a small file and one of megabytes" );
	report.expect ( content::courier_take ( place, bench.root, first, got ) == content::courier_said::FINE && got.count ( ) == small.count ( ) && stock::bytes_equal ( got.data ( ), small.data ( ), small.count ( ) ), "the small one comes back" );
	report.expect ( content::courier_take ( place, bench.root, second, got ) == content::courier_said::FINE && got.count ( ) == big.count ( ) && stock::bytes_equal ( got.data ( ), big.data ( ), big.count ( ) ), "and so does the large one" );
	content::courier_said asked = content::courier_figures ( place, bench.root, figures );
	stock::text told = stock::writer ( ).add ( "its figures add up: answer " ).number ( static_cast < int32_t > ( asked ) ).add ( ", " ).number ( figures.files ).add ( " files, " ).number ( figures.bytes ).add ( " bytes, " ).number ( figures.given ).add ( " given, " ).number ( figures.taken ).add ( " taken" ).take ( );

	report.expect ( asked == content::courier_said::FINE && figures.files == 2 && figures.bytes == small.count ( ) + big.count ( ) + 2 * CACHE_HEAD && figures.given == 2 && figures.taken == 2, told.get ( ) );
	report.same ( content::courier_now.opened.load ( ) - opened, 1, "all over one connection" );
	report.expect ( content::cache_load ( bench.keeper.folder, first, got ) && got.count ( ) == small.count ( ), "its folder is a shared cache folder like any other" );
	depot_stop ( bench );

	if ( !depot_start ( bench, "", report ) )
		return;

	report.same ( static_cast < int32_t > ( content::courier_take ( place, bench.root, second, got ) ), static_cast < int32_t > ( content::courier_said::FINE ), "a server started again still answers, over a connection opened anew" );
	report.same ( got.count ( ), big.count ( ), "and still has what it was given" );
	content::courier_close ( );

}

void tests::depot_asks_for_its_word ( check& report ) {

	depot_bench bench;
	stock::list < uint8_t > got;
	content::speaking_figures figures;
	stock::text why;

	content::courier_close ( );

	if ( !depot_start ( bench, "open sesame", report ) )
		return;

	stock::text place = depot_place ( bench );

	report.expect ( content::courier_figures ( place, bench.root, figures ) == content::courier_said::REFUSED && content::courier_words ( place ).find ( "wants its word" ) >= 0, "without the word nothing is told" );
	content::speaking_word_keep ( bench.root, stock::text ( "open barley" ), why );
	report.expect ( content::courier_figures ( place, bench.root, figures ) == content::courier_said::REFUSED, "nor with a wrong one" );
	content::speaking_word_keep ( bench.root, stock::text ( "open sesame" ), why );
	report.expect ( content::courier_figures ( place, bench.root, figures ) == content::courier_said::FINE && content::courier_words ( place ).ends ( "answers" ), "with it everything is" );
	report.expect ( os::file_exists ( stock::path_join ( bench.root, ".lathe/.gitignore" ) ), "the word stays out of version control" );
	content::courier_close ( );

}

void tests::depot_keeps_to_its_room ( check& report ) {

	depot_bench bench;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > got;
	bool put = true;

	bench.keeper.room = 100000;
	content::courier_close ( );

	if ( !depot_start ( bench, "", report ) )
		return;

	stock::text place = depot_place ( bench );

	for ( int32_t i = 0; i < 9; i++ ) {

		depot_fill ( bytes, 10000, i );
		put = put && content::courier_put ( place, bench.root, content::cache_key { 1u, static_cast < uint64_t > ( i ) }, bytes ) == content::courier_said::FINE;
		os::clock_rest ( 2000000 );

	}

	report.expect ( put && content::courier_take ( place, bench.root, content::cache_key { 1u, 0u }, got ) == content::courier_said::FINE, "nine files fit" );
	os::clock_rest ( 2000000 );
	content::courier_put ( place, bench.root, content::cache_key { 1u, 9u }, bytes );
	report.expect ( content::courier_take ( place, bench.root, content::cache_key { 1u, 1u }, got ) == content::courier_said::MISSING && content::courier_take ( place, bench.root, content::cache_key { 1u, 0u }, got ) == content::courier_said::FINE, "one more drops the file unused the longest, not the oldest" );
	depot_fill ( bytes, 200000, 3 );
	report.expect ( content::courier_put ( place, bench.root, content::cache_key { 2u, 2u }, bytes ) == content::courier_said::FULL, "a file larger than the room is turned away" );
	depot_stop ( bench );
	report.expect ( bench.keeper.total <= bench.keeper.room - bench.keeper.room / 10 && bench.keeper.dropped == 2, "the room is kept to, with a tenth of it free again" );
	content::courier_close ( );

}

void tests::depot_survives_strangers ( check& report ) {

	depot_bench bench;
	stock::random_state dice = stock::random_seeded ( 0xDEB07ull );
	content::speaking_figures figures;

	content::courier_close ( );

	if ( !depot_start ( bench, "secret", report ) )
		return;

	for ( int32_t round = 0; round < DEPOT_TESTS_ROUNDS; round++ ) {

		content::courier_line line;
		uint8_t bytes [ SPEAKING_HEAD + SPEAKING_NONCE ] = { };
		content::speaking_head head;
		int32_t size = SPEAKING_HEAD + SPEAKING_NONCE;

		if ( os::steady_connect ( line.socket, bench.keeper.place, DEPOT_TESTS_PATIENCE ) != os::socket_error::NONE )
			continue;

		head.kind = static_cast < content::speaking_kind > ( stock::random_below ( dice, 6 ) );
		head.size = round % 4 == 0 ? 0x7FFFFFFFFFFFFFFFll : round % 4 == 1 ? SPEAKING_NONCE : stock::random_below ( dice, 100 );
		content::speaking_write ( head, bytes );

		if ( round % 3 == 0 )
			bytes [ stock::random_below ( dice, SPEAKING_HEAD ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 5 == 0 )
			size = static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( size ) ) );

		os::steady_send ( line.socket, bytes, size, DEPOT_TESTS_PATIENCE );
		os::steady_send ( line.socket, bytes, size, DEPOT_TESTS_PATIENCE );
		os::tcp_close ( line.socket );

	}

	stock::text why;

	content::speaking_word_keep ( bench.root, stock::text ( "secret" ), why );
	report.expect ( content::courier_figures ( depot_place ( bench ), bench.root, figures ) == content::courier_said::FINE && figures.files == 0, "after 200 strangers with nonsense the server still answers, and nothing got in" );
	depot_stop ( bench );
	report.expect ( bench.keeper.held == 0, "and holds nothing of theirs" );
	content::courier_close ( );

}

void tests::depot_away_costs_little ( check& report ) {

	depot_bench bench;
	content::speaking_figures figures;
	os::net_address at;
	stock::text name;
	stock::text why;

	content::courier_close ( );
	report.expect ( content::speaking_address ( stock::text ( "lathe://10.0.0.5" ), at, name, why ) && at.port == SPEAKING_PORT && content::speaking_address ( stock::text ( "lathe://10.0.0.5:99/" ), at, name, why ) && at.port == 99, "an address may leave out its port" );
	report.expect ( !content::speaking_address ( stock::text ( "lathe://" ), at, name, why ) && why.find ( "write it as lathe://10.0.0.5" ) >= 0, "a bad one is told apart, with how to write it" );

	report.expect ( content::speaking_address ( stock::text ( "lathe://build-pc:50" ), at, name, why ) && name == "build-pc" && at.port == 50, "and may be a PC's name" );

	if ( !depot_start ( bench, "", report ) )
		return;

	stock::text place = depot_place ( bench );
	stock::text named = stock::writer ( ).add ( SPEAKING_START "localhost:" ).number ( bench.keeper.place.port ).take ( );

	report.expect ( content::courier_figures ( named, bench.root, figures ) == content::courier_said::FINE, "a name is looked up" );
	content::courier_close ( );
	depot_stop ( bench );
	report.expect ( content::courier_figures ( place, bench.root, figures ) == content::courier_said::AWAY && content::courier_words ( place ).find ( "does not answer" ) >= 0, "a server that is not there is said to be away" );
	content::courier_close ( );

}

void tests::depot_shares_imports_between_two_games ( check& report ) {

	depot_bench bench;
	cooking_bench ours;
	cooking_bench theirs;
	image::picture made;

	if ( !depot_start ( bench, "", report ) || !cooking_make ( ours, report ) || !cooking_make ( theirs, report ) )
		return;

	stock::text place = depot_place ( bench );
	int32_t cooked = content::serving_now.cooked.load ( );
	int32_t fetched = content::serving_now.fetched.load ( );

	content::serving_share ( ours.game, place );
	content::serving_share ( theirs.game, place );
	cooking_set ( ours, "art/hero.png", "largest", "32" );
	cooking_set ( theirs, "art/hero.png", "largest", "32" );
	report.expect ( cooking_picture ( ours, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 1, "one PC makes the picture" );
	report.expect ( cooking_picture ( theirs, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 1 && content::serving_now.fetched.load ( ) - fetched == 1, "the other takes it from the server" );
	depot_stop ( bench );
	cooking_set ( ours, "art/hero.png", "edges", "yes" );
	report.expect ( cooking_picture ( ours, "art/hero.png", made ) && made.width == 32 && content::serving_now.cooked.load ( ) - cooked == 2 && content::serving_now.away.load ( ) == 1, "with the server gone it is made here" );
	content::serving_share ( ours.game, stock::text ( ) );

}

void tests::depot_tests ( suite& into ) {

	into.add ( "depot_gives_back_what_it_was_given", depot_gives_back_what_it_was_given );
	into.add ( "depot_asks_for_its_word", depot_asks_for_its_word );
	into.add ( "depot_keeps_to_its_room", depot_keeps_to_its_room );
	into.add ( "depot_survives_strangers", depot_survives_strangers );
	into.add ( "depot_away_costs_little", depot_away_costs_little );
	into.add ( "depot_shares_imports_between_two_games", depot_shares_imports_between_two_games );

}