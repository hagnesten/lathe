#include "tests/films_tests/films_tests.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "sound/formats/wav/wav.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::films_bench::~films_bench ( ) {

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::films_bench_start ( films_bench& bench, check& report ) {

	return report.expect ( os::folder_temp_make ( "lathe-films", bench.root ) == os::file_error::NONE, "a folder is made" );

}

void tests::films_paint ( int32_t width, int32_t height, int32_t which, bool alpha, stock::list < uint8_t >& rgba ) {

	rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* at = rgba.data ( ) + ( y * width + x ) * 4;
			int32_t across = x - width / 2 - which * 3;
			int32_t down = y - height / 2;
			bool inside = across * across + down * down < height * height / 9;

			at [ 0 ] = inside ? 230 : static_cast < uint8_t > ( 40 + x * 150 / width );
			at [ 1 ] = inside ? 60 : static_cast < uint8_t > ( 60 + y * 120 / height );
			at [ 2 ] = inside ? 40 : static_cast < uint8_t > ( 160 - x * 90 / width );
			at [ 3 ] = alpha ? static_cast < uint8_t > ( inside ? 255 : x * 200 / width ) : 255;

		}

	}

}

double tests::films_error ( const uint8_t* a, const uint8_t* b, int64_t count ) {

	double sum = 0.0;

	for ( int64_t i = 0; i < count; i++ )
		sum += static_cast < double > ( ( a [ i ] - b [ i ] ) * ( a [ i ] - b [ i ] ) );

	return stock::sqrt ( sum / static_cast < double > ( count ) );

}

void tests::films_plain ( const stock::text& path, int32_t width, int32_t height, int32_t frames, const char* colors ) {

	stock::writer head;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > rgba;
	films::frame one;
	films::frame_shape shape;

	shape.width = width;
	shape.height = height;
	shape.matrix = films::frame_matrix::BT601;
	shape.chroma = stock::equal ( colors, "444" ) ? films::frame_chroma::FULL : stock::equal ( colors, "422" ) ? films::frame_chroma::HALF_WIDE : films::frame_chroma::HALF;
	films::frame_make ( one, shape );
	head.add ( "YUV4MPEG2 W" ).number ( width ).add ( " H" ).number ( height ).add ( " F30000:1001 Ip A1:1 C" ).add ( colors ).letter ( '\n' );
	bytes.add ( reinterpret_cast < const uint8_t* > ( head.get ( ) ), head.size ( ) );

	for ( int32_t f = 0; f < frames; f++ ) {

		films_paint ( width, height, f, false, rgba );
		films::frame_from_rgba ( rgba.data ( ), one );
		bytes.add ( reinterpret_cast < const uint8_t* > ( "FRAME\n" ), 6 );

		for ( const films::frame_plane& plane : one.planes )
			bytes.add ( plane.bytes.data ( ), plane.bytes.count ( ) );

	}

	os::file_save ( path, bytes );

}

void tests::films_colors_follow_the_standards ( check& report ) {

	const films::frame_matrix matrices [ 3 ] = { films::frame_matrix::BT601, films::frame_matrix::BT709, films::frame_matrix::BT2020 };
	const double reds [ 3 ] = { 0.299, 0.2126, 0.2627 };
	const double blues [ 3 ] = { 0.114, 0.0722, 0.0593 };
	double worst = 0.0;
	double back = 0.0;

	for ( int32_t m = 0; m < 6; m++ ) {

		stock::random_state dice = stock::random_seeded ( 90ull + static_cast < uint64_t > ( m ) );
		films::frame one;
		films::frame_shape shape;
		uint8_t rgba [ 256 * 4 ];
		uint8_t made [ 256 * 4 ];
		bool wide = m >= 3;
		double red = reds [ m % 3 ];
		double blue = blues [ m % 3 ];

		shape.width = 256;
		shape.height = 1;
		shape.chroma = films::frame_chroma::FULL;
		shape.matrix = matrices [ m % 3 ];
		shape.wide = wide;
		films::frame_make ( one, shape );

		for ( uint8_t& each : rgba )
			each = static_cast < uint8_t > ( stock::random_below ( dice, 256 ) );

		films::frame_from_rgba ( rgba, one );
		films::frame_to_rgba ( one, made, 0, 1 );

		for ( int32_t i = 0; i < 256; i++ ) {

			double light = ( one.planes [ 0 ].bytes [ i ] - ( wide ? 0.0 : 16.0 ) ) * ( wide ? 1.0 : 255.0 / 219.0 );
			double b = ( one.planes [ 1 ].bytes [ i ] - 128.0 ) * ( wide ? 1.0 : 255.0 / 224.0 );
			double r = ( one.planes [ 2 ].bytes [ i ] - 128.0 ) * ( wide ? 1.0 : 255.0 / 224.0 );
			const double wanted [ 3 ] = { light + 2.0 * ( 1.0 - red ) * r, light - 2.0 * ( 1.0 - blue ) * blue / ( 1.0 - red - blue ) * b - 2.0 * ( 1.0 - red ) * red / ( 1.0 - red - blue ) * r, light + 2.0 * ( 1.0 - blue ) * b };

			for ( int32_t c = 0; c < 3; c++ ) {

				worst = stock::max ( worst, stock::abs ( stock::clamp ( wanted [ c ], 0.0, 255.0 ) - made [ i * 4 + c ] ) );
				back = stock::max ( back, static_cast < double > ( stock::abs ( rgba [ i * 4 + c ] - made [ i * 4 + c ] ) ) );

			}

		}

	}

	report.expect ( worst < 0.56, stock::writer ( ).add ( "colors follow BT.601, BT.709 and BT.2020, off by " ).fixed ( worst, 3 ).take ( ).get ( ) );
	report.expect ( back <= 2.0, stock::writer ( ).add ( "and there and back changes a color by at most " ).fixed ( back, 0 ).take ( ).get ( ) );

}

void tests::films_waves_come_back ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 7ull );
	int32_t worst = 0;
	double flat = 0.0;

	for ( int32_t round = 0; round < 2000; round++ ) {

		uint8_t block [ WAVES_BLOCK ];
		uint8_t made [ WAVES_BLOCK ];
		int32_t values [ WAVES_BLOCK ];

		for ( uint8_t& one : block )
			one = static_cast < uint8_t > ( round % 3 == 0 ? stock::random_below ( dice, 2 ) * 255 : stock::random_below ( dice, 256 ) );

		films::waves_apart ( block, WAVES_SIDE, values );

		double sum = 0.0;

		for ( uint8_t one : block )
			sum += one - 128.0;

		flat = stock::max ( flat, stock::abs ( sum / 8.0 - values [ 0 ] ) );
		films::waves_together ( values, made, WAVES_SIDE );

		for ( int32_t i = 0; i < WAVES_BLOCK; i++ )
			worst = stock::max ( worst, stock::abs ( block [ i ] - made [ i ] ) );

	}

	report.expect ( worst <= 1 && flat < 1.0, stock::writer ( ).add ( "blocks of any pixels come back within " ).number ( worst ).add ( ", and the first number is their middle within " ).fixed ( flat, 3 ).take ( ).get ( ) );

}

void tests::films_frames_come_back ( check& report ) {

	const int32_t sizes [ 4 ] [ 2 ] = { { 640, 360 }, { 257, 259 }, { 9, 5 }, { 1, 1 } };
	const films::frame_chroma chromas [ 3 ] = { films::frame_chroma::HALF, films::frame_chroma::HALF_WIDE, films::frame_chroma::FULL };
	jobs::pool on;
	double worst = 0.0;
	double alphas = 0.0;
	bool fine = on.start ( 4 );
	bool steady = true;
	int64_t bytes_at [ 3 ] = { };

	for ( int32_t s = 0; s < 4; s++ ) {

		for ( int32_t c = 0; c < 6; c++ ) {

			films::frame from;
			films::frame back;
			films::frame_shape shape;
			films::press_scratch scratch;
			stock::list < uint8_t > rgba;
			stock::list < uint8_t > packed;
			stock::list < uint8_t > again;
			stock::text why;

			shape.width = sizes [ s ] [ 0 ];
			shape.height = sizes [ s ] [ 1 ];
			shape.chroma = chromas [ c % 3 ];
			shape.alpha = c >= 3;
			films_paint ( shape.width, shape.height, 2, shape.alpha, rgba );
			fine = fine && films::frame_make ( from, shape ) && films::frame_make ( back, shape );
			films::frame_from_rgba ( rgba.data ( ), from );
			films::press_frame ( from, 90, on, packed );
			films::press_frame ( from, 90, on, again );
			steady = steady && packed.count ( ) == again.count ( ) && stock::bytes_equal ( packed.data ( ), again.data ( ), packed.count ( ) );
			fine = fine && films::unpress_frame ( packed.data ( ), packed.count ( ), scratch, on, back, why );

			for ( int32_t p = 0; p < 3; p++ )
				worst = stock::max ( worst, films_error ( from.planes [ p ].bytes.data ( ), back.planes [ p ].bytes.data ( ), from.planes [ p ].bytes.count ( ) ) );

			if ( shape.alpha )
				alphas = stock::max ( alphas, films_error ( from.planes [ FRAME_ALPHA ].bytes.data ( ), back.planes [ FRAME_ALPHA ].bytes.data ( ), from.planes [ FRAME_ALPHA ].bytes.count ( ) ) );

			if ( s == 0 && c == 0 ) {

				const int32_t kept [ 3 ] = { 30, 60, 100 };

				for ( int32_t q = 0; q < 3; q++ ) {

					packed.clear ( );
					films::press_frame ( from, kept [ q ], on, packed );
					bytes_at [ q ] = packed.count ( );

				}

			}

		}

	}

	on.stop ( );
	report.expect ( fine && steady, "frames of any size and color form are packed the same way each time and read back" );
	report.expect ( worst < 2.5 && alphas < 0.5, stock::writer ( ).add ( "at quality 90 they are off by " ).fixed ( worst, 3 ).add ( " of 255, and what is clear by " ).fixed ( alphas, 3 ).take ( ).get ( ) );
	report.expect ( bytes_at [ 0 ] * 3 < bytes_at [ 2 ] && bytes_at [ 0 ] < bytes_at [ 1 ] && bytes_at [ 1 ] < 640 * 360 / 10, stock::writer ( ).add ( "a frame of 640 by 360 takes " ).number ( bytes_at [ 0 ] ).add ( ", " ).number ( bytes_at [ 1 ] ).add ( " and " ).number ( bytes_at [ 2 ] ).add ( " bytes at quality 30, 60 and 100" ).take ( ).get ( ) );

}

void tests::films_are_kept_in_a_file ( check& report ) {

	films_bench bench;
	films::reel_writer to;
	films::reader from;
	films::frame one;
	films::frame back;
	films::frame_shape shape;
	jobs::pool on;
	stock::list < uint8_t > rgba;
	stock::text why;
	bool fine = on.start ( 2 );
	const int32_t order [ 3 ] = { 5, 0, 3 };
	double worst = 0.0;

	if ( !films_bench_start ( bench, report ) )
		return;

	stock::text path = stock::path_join ( bench.root, "ball.film" );

	shape.width = 300;
	shape.height = 170;
	fine = fine && films::frame_make ( one, shape ) && films::reel_start ( to, path, shape, 30000, 1001, false, why );

	for ( int32_t i = 0; i < 6; i++ ) {

		films_paint ( 300, 170, i / 2 * 2, false, rgba );
		films::frame_from_rgba ( rgba.data ( ), one );
		fine = fine && films::reel_add ( to, one, 85, on, why );

	}

	report.expect ( fine && to.places [ 0 ].at == to.places [ 1 ].at && to.places [ 1 ].at < to.places [ 2 ].at, "a frame that does not change is kept once" );
	report.expect ( !os::file_exists ( path ), "nothing stands under the film's name before it is whole" );
	fine = fine && films::reel_finish ( to, stock::list < uint8_t > ( ), why );

	if ( !report.expect ( fine && films::reader_open ( from, path, 0.0, why ), why.empty ( ) ? "a film is written and opened" : why.get ( ) ) )
		return;

	report.expect ( from.frames == 6 && stock::abs ( from.length - 6.0 * 1001.0 / 30000.0 ) < 1.0e-9 && films::reader_at ( from, films::reader_time ( from, 4 ) ) == 4 && films::reader_at ( from, 99.0 ) == 5 && films::reader_at ( from, -1.0 ) == 0, "it knows its frames and their times" );

	for ( int32_t which : order ) {

		films_paint ( 300, 170, which / 2 * 2, false, rgba );
		films::frame_from_rgba ( rgba.data ( ), one );
		fine = fine && films::reader_read ( from, which, on, back, why );
		worst = stock::max ( worst, films_error ( one.planes [ 0 ].bytes.data ( ), back.planes [ 0 ].bytes.data ( ), one.planes [ 0 ].bytes.count ( ) ) );

	}

	on.stop ( );
	report.expect ( fine && worst < 2.0, stock::writer ( ).add ( "any frame is read by itself, off by " ).fixed ( worst, 3 ).take ( ).get ( ) );

	int32_t width = 0;
	int32_t height = 0;

	report.expect ( films::reader_poster ( path, width, height, rgba ) && width == 300 && height == 170 && rgba.count ( ) == 300 * 170 * 4, "and the first one stands for it where a picture is wanted" );

}

void tests::films_are_made_of_pictures_and_sound ( check& report ) {

	films_bench bench;
	films::making_order order;
	films::making_state state;
	films::making_facts facts;
	films::reader from;
	sound::clip tone;
	stock::list < uint8_t > bytes;
	stock::text why;

	if ( !films_bench_start ( bench, report ) || !report.expect ( tone.make ( 2, 24000, 12000 ), "a sound is made" ) )
		return;

	for ( int32_t c = 0; c < 2; c++ )
		for ( int32_t i = 0; i < tone.frames; i++ )
			tone.plane ( c ) [ i ] = stock::sin ( static_cast < float > ( i ) * ( c == 0 ? 0.05f : 0.09f ) ) * 0.5f;

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::list < uint8_t > rgba;
		image::picture one;

		films_paint ( 64, 48, i, true, rgba );
		one.create ( 64, 48, image::layout::RGBA8 );
		stock::bytes_copy ( one.pixels, rgba.data ( ), rgba.count ( ) );
		bytes.clear ( );
		image::png_write ( one, bytes );
		os::file_save ( stock::path_join ( bench.root, stock::writer ( ).add ( "shot_00" ).number ( i + 8 < 10 ? 0 : 1 ).number ( ( i + 8 ) % 10 ).add ( ".png" ).take ( ) ), bytes );

	}

	bytes.clear ( );
	sound::wav_write ( tone, sound::wav_kind::FLOAT_32, bytes );
	os::file_save ( stock::path_join ( bench.root, "tone.wav" ), bytes );
	order.from = stock::path_join ( bench.root, "shot_0008.png" );
	order.to = stock::path_join ( bench.root, "shot.film" );
	order.sound = stock::path_join ( bench.root, "tone.wav" );
	order.rate = 10.0;
	order.sharp = true;

	bool made = films::making_run ( order, state, facts, why );

	if ( !report.expect ( made && facts.frames == 5 && facts.shape.alpha && facts.channels == 2 && state.done.load ( ) == 5, why.empty ( ) ? "a numbered row of pictures and a sound become a film" : why.get ( ) ) )
		return;

	made = films::reader_open ( from, order.to, 0.0, why );

	if ( !report.expect ( made && from.channels == 2 && from.sample_rate == 24000 && from.samples == 12000, why.empty ( ) ? "its sound is in it" : why.get ( ) ) )
		return;

	stock::list < float > left;
	stock::list < float > right;

	left.fill ( 500, 0.0f );
	right.fill ( 500, 0.0f );

	float* planes [ 2 ] = { left.data ( ), right.data ( ) };
	int32_t got = films::reader_sound ( from, 7000, planes, 500 );
	float worst = 0.0f;

	for ( int32_t i = 0; i < 500; i++ )
		worst = stock::max ( worst, stock::max ( stock::abs ( left [ i ] - tone.plane ( 0 ) [ 7000 + i ] ), stock::abs ( right [ i ] - tone.plane ( 1 ) [ 7000 + i ] ) ) );

	report.expect ( got == 500 && worst < 0.03f && films::reader_sound ( from, 11900, planes, 500 ) == 100, stock::writer ( ).add ( "and is read from any place, off by " ).fixed ( worst, 4 ).take ( ).get ( ) );
	order.from = stock::path_join ( bench.root, "tone.wav" );
	report.expect ( !films::making_run ( order, state, facts, why ) && why == "tone.wav: it is no film Lathe reads", why.get ( ) );
	report.expect ( os::file_exists ( order.to ), "and what stood there before stays" );

}

void tests::films_are_made_of_other_films ( check& report ) {

	const char* const colors [ 3 ] = { "420jpeg", "422", "444" };
	films_bench bench;
	double worst = 0.0;
	bool fine = true;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	for ( const char* one : colors ) {

		films::making_order order;
		films::making_state state;
		films::making_facts facts;
		films::reader from;
		films::frame read;
		jobs::pool on;
		stock::list < uint8_t > rgba;
		stock::list < uint8_t > wanted;

		order.from = stock::path_join ( bench.root, "ball.y4m" );
		order.to = stock::path_join ( bench.root, "ball.film" );
		order.quality = 95;
		films_plain ( order.from, 128, 96, 4, one );
		fine = fine && on.start ( 1 ) && films::making_run ( order, state, facts, why ) && facts.frames == 4 && films::reader_open ( from, order.to, 0.0, why ) && stock::abs ( from.rate - 30000.0 / 1001.0 ) < 1.0e-9 && films::reader_read ( from, 3, on, read, why );
		on.stop ( );

		if ( !fine )
			break;

		films_paint ( 128, 96, 3, false, wanted );
		rgba.resize ( 128 * 96 * 4 );
		films::frame_to_rgba ( read, rgba.data ( ), 0, 96 );
		worst = stock::max ( worst, films_error ( rgba.data ( ), wanted.data ( ), rgba.count ( ) ) );

	}

	report.expect ( fine && worst < 9.0, fine ? stock::writer ( ).add ( "a Y4M film becomes one of Lathe's in each color form, off by " ).fixed ( worst, 3 ).take ( ).get ( ) : why.get ( ) );

	films::making_order order;
	films::making_state state;
	films::making_facts facts;

	order.from = stock::path_join ( bench.root, "ball.y4m" );
	order.to = stock::path_join ( bench.root, "small.film" );
	order.width = 64;
	order.rate = 10.0;
	report.expect ( films::making_run ( order, state, facts, why ) && facts.shape.width == 64 && facts.shape.height == 48 && facts.frames == 1, "at another size and speed when asked" );
	state.stop.store ( 1 );
	order.to = stock::path_join ( bench.root, "never.film" );
	report.expect ( !films::making_run ( order, state, facts, why ) && why == "it was stopped" && !os::file_exists ( order.to ) && !os::file_exists ( stock::path_join ( bench.root, "never.film.unfinished" ) ), "and stopping leaves nothing behind" );

}

void tests::films_survive_damage ( check& report ) {

	films_bench bench;
	stock::random_state dice = stock::random_seeded ( 0xF11Full );
	stock::list < uint8_t > whole [ 2 ];
	int32_t refused = 0;
	bool told = true;
	stock::text why;

	if ( !films_bench_start ( bench, report ) )
		return;

	films::making_order order;
	films::making_state state;
	films::making_facts facts;

	order.from = stock::path_join ( bench.root, "ball.y4m" );
	order.to = stock::path_join ( bench.root, "ball.film" );
	films_plain ( order.from, 40, 24, 3, "420" );

	if ( !report.expect ( films::making_run ( order, state, facts, why ), why.get ( ) ) )
		return;

	os::file_load ( order.from, whole [ 0 ] );
	os::file_load ( order.to, whole [ 1 ] );

	for ( int32_t round = 0; round < FILMS_TESTS_DAMAGED; round++ ) {

		stock::list < uint8_t > bytes = whole [ round % 8 == 0 ? 0 : 1 ];
		stock::text path = stock::path_join ( bench.root, "damaged.film" );
		films::reader from;
		films::frame one;
		jobs::pool on;
		uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );
		uint32_t near = round % 2 == 0 ? stock::min ( size, 120u ) : size;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 4 ); k < count; k++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( dice, near ) ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		if ( round % 7 == 0 )
			bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

		os::file_save ( path, bytes );
		why = stock::text ( );

		bool fine = on.start ( 1 ) && films::reader_open ( from, path, 0.0, why );

		for ( int32_t i = 0; fine && i < stock::min ( from.frames, 3 ); i++ )
			fine = films::reader_read ( from, i, on, one, why );

		on.stop ( );
		refused += fine ? 0 : 1;
		told = told && ( fine || !why.empty ( ) );

	}

	report.expect ( told && refused > FILMS_TESTS_DAMAGED / 4, stock::writer ( ).add ( "damaged films are refused with a reason or read, " ).number ( refused ).add ( " refused" ).take ( ).get ( ) );

}

void tests::films_tests ( suite& into ) {

	into.add ( "films_colors_follow_the_standards", films_colors_follow_the_standards );
	into.add ( "films_waves_come_back", films_waves_come_back );
	into.add ( "films_frames_come_back", films_frames_come_back );
	into.add ( "films_are_kept_in_a_file", films_are_kept_in_a_file );
	into.add ( "films_are_made_of_pictures_and_sound", films_are_made_of_pictures_and_sound );
	into.add ( "films_are_made_of_other_films", films_are_made_of_other_films );
	into.add ( "films_survive_damage", films_survive_damage );

}