#include "tests/distant_tests/distant_tests.h"
#include "tests/fetching_tests/fetching_tests.h"
#include "tests/filming_tests/filming_tests.h"
#include "content/cooking/noting/noting.h"
#include "content/fetching/distant/distant.h"
#include "films/rolling/rolling.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "play/picture/picture.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::distant_long_film ( stock::list < uint8_t >& out ) {

	stock::list < stock::list < uint8_t > > once;
	coded_film film;

	coded_stream ( coded_looks [ 0 ], once );

	for ( int32_t i = 0; i < DISTANT_TESTS_FRAMES; i++ )
		film.pictures.push ( once [ i % PACKED_FILMS_TESTS_FRAMES ] );

	film.length = DISTANT_TESTS_FRAMES / 10.0;
	coded_webm ( coded_looks [ 0 ], film, false, out );

}

void tests::distant_files_are_read_from_any_place ( check& report ) {

	const web_habit habits [ 5 ] = { web_habit::PLAIN, web_habit::BREAKS, web_habit::NO_RANGES, web_habit::MOVES, web_habit::CHUNKED };
	const char* const names [ 5 ] = { "a plain server", "one that breaks off", "one that cannot send parts", "one that moved", "one that does not say how long its files are" };

	for ( int32_t k = 0; k < 5; k++ ) {

		web_bench bench;
		stock::random_state dice = stock::random_seeded ( 7 );
		stock::list < uint8_t > got;
		stock::text why;
		int64_t size = 0;
		int32_t right = 0;

		for ( int32_t i = 0; i < DISTANT_TESTS_SIZE; i++ )
			bench.bytes.push ( static_cast < uint8_t > ( i * 13 + ( i >> 7 ) ) );

		bench.habit.store ( static_cast < int32_t > ( habits [ k ] ) );

		if ( !web_bench_start ( bench, report ) )
			return;

		content::distant_hold* from = content::distant_open ( web_bench_address ( bench, "/film" ), nullptr, size, why );

		if ( !report.expect ( from && size == DISTANT_TESTS_SIZE, why.empty ( ) ? "a file on the web tells its size" : why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < DISTANT_TESTS_READS && right == i; i++ ) {

			int32_t want = 1 + static_cast < int32_t > ( stock::random_below ( dice, 400000 ) );
			int64_t at = i == 0 ? DISTANT_TESTS_SIZE - 10 : static_cast < int64_t > ( stock::random_below ( dice, DISTANT_TESTS_SIZE ) );
			int64_t there = stock::min < int64_t > ( want, DISTANT_TESTS_SIZE - at );
			int64_t count = 0;

			got.resize ( want );
			right += content::distant_read ( from, at, got.data ( ), want, count ) == os::file_error::NONE && count == there && stock::bytes_equal ( got.data ( ), bench.bytes.data ( ) + at, there ) ? 1 : 0;

		}

		report.same ( right, DISTANT_TESTS_READS, names [ k ] );
		content::distant_drop ( from );
		bench.stop.store ( 1 );
		content::distant_clear ( );

	}

}

void tests::distant_files_say_why_they_cannot_be_read ( check& report ) {

	web_bench bench;
	stock::text why;
	int64_t size = 0;

	bench.bytes.resize ( DISTANT_BLOCK * DISTANT_BLOCKS_MOST + 1 );

	if ( !web_bench_start ( bench, report ) )
		return;

	bench.habit.store ( static_cast < int32_t > ( web_habit::LOSES ) );
	report.expect ( !content::distant_open ( web_bench_address ( bench, "/lost" ), nullptr, size, why ) && why.find ( "answered 404" ) > 0, why.get ( ) );
	bench.habit.store ( static_cast < int32_t > ( web_habit::CHUNKED ) );
	report.expect ( !content::distant_open ( web_bench_address ( bench, "/endless" ), nullptr, size, why ) && why == "the server does not say how long it is, and it is larger than 64 MB", why.get ( ) );
	report.expect ( !content::distant_open ( stock::text ( "http://a b" ), nullptr, size, why ) && why.find ( "is no web address" ) > 0, why.get ( ) );
	content::distant_clear ( );

}

void tests::distant_reads_can_be_left ( check& report ) {

	web_bench bench;
	stock::text why;
	uint8_t bytes [ 16 ];
	int64_t size = 0;
	int64_t got = 0;

	if ( !web_bench_start ( bench, report ) )
		return;

	content::distant_hold* from = content::distant_open ( web_bench_address ( bench, "/film" ), nullptr, size, why );

	if ( !report.expect ( from != nullptr, why.get ( ) ) )
		return;

	content::distant_leave ( *from );

	{

		os::lock_hold hold ( from->of->lock );

		from->of->blocks.clear ( );
		from->of->coming.which = -1;

	}

	int64_t began = os::clock_now ( );

	report.expect ( content::distant_read ( from, 0, bytes, 16, got ) != os::file_error::NONE && os::clock_now ( ) - began < DISTANT_PATIENCE / 2, "a read that nobody waits for any more ends" );
	content::distant_drop ( from );
	content::distant_clear ( );

}

void tests::long_films_start_before_they_are_read ( check& report ) {

	films_bench bench;
	stock::list < uint8_t > bytes;
	films::reader whole;
	films::reader early;
	films::roll roll;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	stock::text path = stock::path_join ( bench.root, "long.webm" );

	distant_long_film ( bytes );
	os::file_save ( path, bytes );
	report.expect ( films::reader_open ( whole, path, 0.0, why ) && whole.frames == DISTANT_TESTS_FRAMES && !films::reader_grows ( whole ), why.empty ( ) ? "a film can be read to its end" : why.get ( ) );
	report.expect ( films::reader_open ( early, path, 0.0, why, true ) && films::reader_grows ( early ) && early.frames > 1 && early.frames < DISTANT_TESTS_FRAMES / 2 && early.length == whole.length, stock::writer ( ).add ( "or opened after " ).number ( early.frames ).add ( " of its " ).number ( whole.frames ).add ( " frames" ).get ( ) );

	if ( !report.expect ( films::rolling_start ( roll, path, 0.0, why ), why.empty ( ) ? "it plays" : why.get ( ) ) )
		return;

	const double times [ 4 ] = { 0.0, 1.05, DISTANT_TESTS_FRAMES / 10.0 - 0.05, 40.0 };

	for ( double time : times ) {

		const films::roll_frame* shown = films::rolling_show ( roll, time, false, ROLLING_PATIENCE );

		report.expect ( shown && shown->which == films::reader_at ( whole, time ), stock::writer ( ).add ( "the frame at " ).fixed ( time, 2 ).add ( " s is number " ).number ( shown ? shown->which : -1 ).get ( ) );

	}

	report.expect ( roll.from.frames == DISTANT_TESTS_FRAMES, "going to its end reads the rest" );

}

void tests::films_play_from_the_web ( check& report ) {

	web_bench server;
	filming_bench bench;
	coded_film film;
	lathe::film cell;

	coded_stream ( coded_looks [ 0 ], film.pictures );
	coded_plain_sound ( film );
	coded_mp4 ( coded_looks [ 0 ], film, false, server.bytes );

	if ( !films_bench_start ( bench.folder, report ) || !web_bench_start ( server, report ) )
		return;

	stock::text address = web_bench_address ( server, "/shot.mp4" );
	stock::text scene = stock::writer ( ).add ( "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 sprite_2d.picture \"wall\"\n@1 sprite_2d.size 40 30\n@1 film.file \"" ).add ( address ).add ( "\"\n@1 film.screen \"wall\"\n" ).take ( );

	if ( !filming_start ( bench, scene.get ( ), report ) )
		return;

	play::play_tick ( bench.play, nullptr );
	report.expect ( filming_cell ( bench, "screen", cell ) && cell.length == 0.0 && cell.time == 0.0 && !cell.ended, "the game goes on while the film is found, and the film's time waits" );

	int64_t end = os::clock_now ( ) + FETCHING_TESTS_PATIENCE;

	while ( cell.length == 0.0 && bench.play.films.problem.empty ( ) && os::clock_now ( ) < end ) {

		os::clock_rest ( 5000000 );
		play::play_tick ( bench.play, nullptr );
		filming_cell ( bench, "screen", cell );

	}

	report.expect ( stock::abs ( cell.length - 0.6 ) < 0.001 && cell.playing, bench.play.films.problem.empty ( ) ? "then it plays" : bench.play.films.problem.get ( ) );

	stock::list < uint8_t > pixels;
	stock::text why;

	report.expect ( play::play_picture ( bench.play, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, pixels, why ) && bench.play.films.shown > 0 && bench.play.films.problem.empty ( ), why.empty ( ) ? bench.play.films.problem.empty ( ) ? "its picture is shown" : bench.play.films.problem.get ( ) : why.get ( ) );
	play::play_stop ( bench.play );
	report.expect ( !play::screening_look ( bench.play.films, stock::text ( "none.webm" ) ).fine && bench.play.films.problem.find ( "none.webm" ) > 0, bench.play.films.problem.get ( ) );
	server.stop.store ( 1 );
	content::distant_clear ( );
	content::noting_clear ( );
	report.expect ( !content::distant_now.list, "and nothing on the web is held once the game stops" );

}

void tests::stills_wait_for_films_from_the_web ( check& report ) {

	web_bench server;
	filming_bench bench;
	coded_film film;
	stock::list < uint8_t > pixels;
	stock::text why;

	coded_stream ( coded_looks [ 0 ], film.pictures );
	coded_mp4 ( coded_looks [ 0 ], film, false, server.bytes );

	if ( !films_bench_start ( bench.folder, report ) || !web_bench_start ( server, report ) )
		return;

	stock::text scene = stock::writer ( ).add ( "lathe scene 1\n@1 entity\n@1 name.value \"screen\"\n@1 position.value 0 0 0\n@1 sprite_2d.picture \"wall\"\n@1 sprite_2d.size 40 30\n@1 film.file \"" ).add ( web_bench_address ( server, "/shot.mp4" ) ).add ( "\"\n@1 film.screen \"wall\"\n" ).take ( );

	if ( !filming_start ( bench, scene.get ( ), report ) )
		return;

	report.expect ( play::play_picture ( bench.play, FILMING_TESTS_WIDTH, FILMING_TESTS_HEIGHT, pixels, why ) && bench.play.films.shown == 1 && bench.play.films.problem.empty ( ), why.empty ( ) ? "the first still shows a film from the web" : why.get ( ) );
	play::play_stop ( bench.play );
	server.stop.store ( 1 );
	content::distant_clear ( );
	content::noting_clear ( );

}

void tests::distant_tests ( suite& into ) {

	into.add ( "distant_files_are_read_from_any_place", distant_files_are_read_from_any_place );
	into.add ( "distant_files_say_why_they_cannot_be_read", distant_files_say_why_they_cannot_be_read );
	into.add ( "distant_reads_can_be_left", distant_reads_can_be_left );
	into.add ( "long_films_start_before_they_are_read", long_films_start_before_they_are_read );
	into.add ( "films_play_from_the_web", films_play_from_the_web );
	into.add ( "stills_wait_for_films_from_the_web", stills_wait_for_films_from_the_web );

}