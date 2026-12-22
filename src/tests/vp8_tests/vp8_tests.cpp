#include "tests/vp8_tests/vp8_tests.h"
#include "tests/vp8_tools/vp8_tools.h"
#include "tests/webp_tools/webp_tools.h"
#include "image/webp/reading/reading.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/vectors/vectors.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "video/vp8_writing/vp8_writing.h"

void tests::vp8_scene ( int32_t width, int32_t height, float moment, stock::list < uint8_t >& rgba ) {

	rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* pixel = rgba.data ( ) + ( y * width + x ) * 4;
			float along = static_cast < float > ( x ) + moment * 5.25f;
			float wave = stock::sin ( along * 0.21f ) * stock::cos ( static_cast < float > ( y ) * 0.17f );
			bool ball = stock::length ( stock::vector2 { static_cast < float > ( x ) - 60.0f - moment * 2.0f, static_cast < float > ( y ) - 50.0f + moment * 3.0f } ) < 18.0f;

			pixel [ 0 ] = ball ? 230 : static_cast < uint8_t > ( 110.0f + wave * 60.0f );
			pixel [ 1 ] = ball ? 120 : static_cast < uint8_t > ( 100.0f + wave * 40.0f );
			pixel [ 2 ] = ball ? 40 : static_cast < uint8_t > ( 90.0f - wave * 50.0f );
			pixel [ 3 ] = 255;

		}

	}

}

bool tests::vp8_planes_match ( const image::webp_plane* read, const video::plane* written ) {

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t y = 0; y < written [ i ].height; y++ )
			if ( !stock::bytes_equal ( read [ i ].place ( 0, y ), written [ i ].place ( 0, y ), written [ i ].width ) )
				return false;

	return true;

}

double tests::vp8_off ( const image::webp_plane& read, const video::plane& wanted, int32_t width, int32_t height ) {

	double sum = 0.0;

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			double off = static_cast < double > ( *read.place ( x, y ) ) - static_cast < double > ( *wanted.place ( x, y ) );

			sum += off * off;

		}

	}

	return stock::sqrt ( sum / ( static_cast < double > ( width ) * height ) );

}

void tests::coins_come_back_at_every_odds ( check& report ) {

	video::coin_writer out;
	stock::random_state dice = stock::random_seeded ( 7, 1 );
	stock::list < uint8_t > odds;
	stock::list < uint8_t > sides;
	image::webp_odds in;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 200000; i++ ) {

		uint32_t drawn = stock::random_next ( dice );

		odds.push ( static_cast < uint8_t > ( 1 + drawn % 255 ) );
		sides.push ( i % 1000 < 400 ? 1 : ( drawn >> 8 ) % 256 >= odds [ i ] ? 1 : 0 );
		out.put ( sides [ i ] != 0, odds [ i ] );

	}

	out.finish ( );
	in.begin ( out.bytes.data ( ), out.bytes.count ( ) );

	for ( int32_t i = 0; i < odds.count ( ); i++ )
		wrong += in.flag ( odds [ i ] ) != ( sides [ i ] != 0 ) ? 1 : 0;

	report.same ( wrong, 0, "every coin reads back, through long runs of carried ones too" );

	video::coin_writer rare;

	for ( int32_t i = 0; i < 8000; i++ )
		rare.put ( false, 255 );

	rare.finish ( );
	report.same ( rare.bytes.count ( ), 9, "eight thousand coins that each take one off a range of 128 to 255 are 62 bits and the last 8" );

}

void tests::a_whole_video_picture_is_a_webp_picture ( check& report ) {

	jobs::pool workers;
	video::vp8_writer writer;
	stock::list < uint8_t > rgba;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > chunks;
	stock::list < uint8_t > file;
	image::picture read;
	double sum = 0.0;

	if ( !report.expect ( workers.start ( ) && video::vp8_begin ( writer, VP8_TEST_WIDTH, VP8_TEST_HEIGHT ), "the writer starts" ) )
		return;

	vp8_scene ( VP8_TEST_WIDTH, VP8_TEST_HEIGHT, 0.0f, rgba );
	report.expect ( video::vp8_write ( writer, rgba.data ( ), 10, true, workers, bytes ), "a picture is written" );
	webp_chunk_put ( chunks, "VP8 ", bytes );
	webp_file ( chunks, file );

	if ( !report.expect ( image::webp_read ( file.data ( ), file.count ( ), read ) == image::status::OK && read.width == VP8_TEST_WIDTH && read.height == VP8_TEST_HEIGHT, "the WebP reader opens it at its size" ) )
		return;

	for ( int32_t i = 0; i < rgba.count ( ); i++ ) {

		double off = static_cast < double > ( read.row ( i / 4 / VP8_TEST_WIDTH ) [ i % ( VP8_TEST_WIDTH * 4 ) ] ) - rgba [ i ];

		sum += off * off;

	}

	report.expect ( stock::sqrt ( sum / rgba.count ( ) ) < 6.0, "with colors close to the ones given" );
	workers.stop ( );

}

void tests::a_video_reads_back_as_the_writer_saw_it ( check& report ) {

	const int32_t steps [ 4 ] = { 0, 24, 70, 127 };
	jobs::pool workers;
	stock::list < uint8_t > rgba;
	stock::list < uint8_t > bytes;
	double before = 0.0;

	if ( !report.expect ( workers.start ( ), "workers start" ) )
		return;

	for ( int32_t step : steps ) {

		video::vp8_writer writer;
		vp8_reader reader;
		bool same = video::vp8_begin ( writer, VP8_TEST_WIDTH, VP8_TEST_HEIGHT );
		int32_t whole_size = 0;
		int32_t change_size = 0;
		double off = 0.0;

		for ( int32_t i = 0; i < 12; i++ ) {

			vp8_scene ( VP8_TEST_WIDTH, VP8_TEST_HEIGHT, static_cast < float > ( i ), rgba );
			same = video::vp8_write ( writer, rgba.data ( ), step, i == 0 || i == 8, workers, bytes ) && reader.read ( bytes ) && vp8_planes_match ( reader.frame.planes, writer.before ) && same;
			( i == 0 ? whole_size : change_size ) += i == 8 ? 0 : bytes.count ( );
			off = stock::max ( off, vp8_off ( reader.frame.planes [ 0 ], writer.wanted [ 0 ], VP8_TEST_WIDTH, VP8_TEST_HEIGHT ) );

		}

		report.expect ( same, "a reader that follows the format ends every picture with the writer's own pixels" );
		report.expect ( off > before, "and coarser steps are further off" );
		report.expect ( step < 24 || change_size / 10 < whole_size, "changes are smaller than whole pictures" );
		before = off;

		if ( step == 0 )
			report.expect ( off < 1.5, "the finest step is within a level and a half" );

	}

	workers.stop ( );

}

void tests::a_still_video_costs_next_to_nothing ( check& report ) {

	jobs::pool workers;
	video::vp8_writer writer;
	vp8_reader reader;
	stock::list < uint8_t > rgba;
	stock::list < uint8_t > bytes;

	if ( !report.expect ( workers.start ( ) && video::vp8_begin ( writer, VP8_TEST_WIDTH, VP8_TEST_HEIGHT ), "the writer starts" ) )
		return;

	vp8_scene ( VP8_TEST_WIDTH, VP8_TEST_HEIGHT, 0.0f, rgba );

	for ( int32_t i = 0; i < 4; i++ )
		report.expect ( video::vp8_write ( writer, rgba.data ( ), 24, false, workers, bytes ) && reader.read ( bytes ), "each picture is written and read" );

	report.expect ( bytes.count ( ) < 100, "the fourth of four equal pictures takes under a hundred bytes" );
	report.same ( reader.moved_squares, 13 * 8, "all of its squares are taken from the picture before" );
	workers.stop ( );

}

void tests::a_video_follows_what_moves ( check& report ) {

	jobs::pool workers;
	video::vp8_writer writer;
	vp8_reader reader;
	stock::list < uint8_t > rgba;
	stock::list < uint8_t > bytes;
	stock::random_state dice = stock::random_seeded ( 3, 1 );
	stock::list < uint8_t > wall;
	int32_t followed = 0;

	if ( !report.expect ( workers.start ( ) && video::vp8_begin ( writer, 192, 128 ), "the writer starts" ) )
		return;

	int32_t posts [ 11 * 17 ];

	for ( int32_t& one : posts )
		one = 40 + static_cast < int32_t > ( stock::random_next ( dice ) % 160 );

	wall.resize ( 256 * 160 );

	for ( int32_t i = 0; i < wall.count ( ); i++ ) {

		int32_t across = i % 16;
		int32_t down = i / 256 % 16;
		const int32_t* post = posts + i / 4096 * 17 + i % 256 / 16;

		wall [ i ] = static_cast < uint8_t > ( ( ( post [ 0 ] * ( 16 - across ) + post [ 1 ] * across ) * ( 16 - down ) + ( post [ 17 ] * ( 16 - across ) + post [ 18 ] * across ) * down ) / 256 );

	}

	rgba.resize ( 192 * 128 * 4 );

	for ( int32_t i = 0; i < 3; i++ ) {

		for ( int32_t p = 0; p < 192 * 128; p++ )
			stock::bytes_fill ( rgba.data ( ) + p * 4, wall [ ( p / 192 + i * 5 ) * 256 + p % 192 + i * 11 ], 4 );

		report.expect ( video::vp8_write ( writer, rgba.data ( ), 20, false, workers, bytes ) && reader.read ( bytes ), "each picture is written and read" );

	}

	for ( int32_t y = 0; y < 7; y++ )
		for ( int32_t x = 0; x < 11; x++ )
			followed += stock::abs ( reader.moves [ y * 12 + x ].column - 11 * 8 ) <= 4 && stock::abs ( reader.moves [ y * 12 + x ].row - 5 * 8 ) <= 4 ? 1 : 0;

	report.same ( followed, 77, "when the view moves 11 right and 5 down, every square that was in sight is taken from there, within half a pixel" );
	workers.stop ( );

}

void tests::a_video_takes_pictures_of_any_size ( check& report ) {

	const int32_t sizes [ 5 ] [ 2 ] = { { 1, 1 }, { 17, 33 }, { 640, 1 }, { 15, 200 }, { 64, 64 } };
	jobs::pool workers;
	stock::list < uint8_t > rgba;
	stock::list < uint8_t > bytes;
	video::vp8_writer writer;

	if ( !report.expect ( workers.start ( ), "workers start" ) )
		return;

	report.expect ( !video::vp8_write ( writer, nullptr, 20, true, workers, bytes ) && bytes.empty ( ), "a writer that has not begun writes nothing" );

	for ( const int32_t ( &size ) [ 2 ] : sizes ) {

		vp8_reader reader;
		bool same = video::vp8_begin ( writer, size [ 0 ], size [ 1 ] );

		for ( int32_t i = 0; i < 3; i++ ) {

			vp8_scene ( size [ 0 ], size [ 1 ], static_cast < float > ( i ), rgba );
			same = video::vp8_write ( writer, rgba.data ( ), 30, false, workers, bytes ) && reader.read ( bytes ) && vp8_planes_match ( reader.frame.planes, writer.before ) && same;

		}

		report.expect ( same && reader.frame.width == size [ 0 ] && reader.frame.height == size [ 1 ], "it reads back at its size" );

	}

	report.expect ( !video::vp8_begin ( writer, 0, 10 ) && !video::vp8_begin ( writer, 10, 16384 ), "no side and a side past what the format holds are refused" );
	workers.stop ( );

}

void tests::vp8_tests ( suite& into ) {

	into.add ( "coins_come_back_at_every_odds", coins_come_back_at_every_odds );
	into.add ( "a_whole_video_picture_is_a_webp_picture", a_whole_video_picture_is_a_webp_picture );
	into.add ( "a_video_reads_back_as_the_writer_saw_it", a_video_reads_back_as_the_writer_saw_it );
	into.add ( "a_still_video_costs_next_to_nothing", a_still_video_costs_next_to_nothing );
	into.add ( "a_video_follows_what_moves", a_video_follows_what_moves );
	into.add ( "a_video_takes_pictures_of_any_size", a_video_takes_pictures_of_any_size );

}