#include "tests/tiled_films_tests/tiled_films_tests.h"
#include "gpu/device/device.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::tiled_paint ( int32_t width, int32_t height, int32_t which, stock::list < uint8_t >& rgba ) {

	rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* at = rgba.data ( ) + ( y * width + x ) * 4;

			at [ 0 ] = static_cast < uint8_t > ( 30 + x * 180 / width );
			at [ 1 ] = static_cast < uint8_t > ( 30 + y * 180 / height );
			at [ 2 ] = static_cast < uint8_t > ( 60 + which * 40 );
			at [ 3 ] = 255;

		}

	}

}

bool tests::tiled_film ( const stock::text& path, int32_t width, int32_t height, int32_t frames, bool tiled, check& report ) {

	films::reel_writer to;
	films::frame one;
	films::frame_shape shape;
	jobs::pool on;
	stock::list < uint8_t > rgba;
	stock::text why;

	shape.width = width;
	shape.height = height;

	bool fine = on.start ( 2 ) && films::frame_make ( one, shape ) && films::reel_start ( to, path, shape, 10, 1, tiled, why );

	for ( int32_t i = 0; i < frames && fine; i++ ) {

		tiled_paint ( width, height, i, rgba );
		films::frame_from_rgba ( rgba.data ( ), one );
		fine = films::reel_add ( to, one, 90, on, why );

	}

	on.stop ( );
	fine = fine && films::reel_finish ( to, stock::list < uint8_t > ( ), why );

	return report.expect ( fine, fine ? "a film is written" : why.get ( ) );

}

os::file_error tests::tiled_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	tiled_supply& from = *static_cast < tiled_supply* > ( given );

	got = stock::clamp < int64_t > ( from.bytes.count ( ) - offset, 0, size );
	stock::bytes_copy ( into, from.bytes.data ( ) + stock::min < int64_t > ( offset, from.bytes.count ( ) ), got );
	from.read += got;

	return os::file_error::NONE;

}

void tests::tiled_films_keep_every_size ( check& report ) {

	films_bench bench;
	films::reader plain;
	films::reader tiled;
	films::frame whole;
	films::frame same;
	films::frame part;
	films::frame small;
	jobs::pool on;
	stock::text why;

	if ( !films_bench_start ( bench, report ) || !tiled_film ( stock::path_join ( bench.root, "plain.film" ), 1100, 603, 2, false, report ) || !tiled_film ( stock::path_join ( bench.root, "tiled.film" ), 1100, 603, 2, true, report ) )
		return;

	bool fine = on.start ( 2 ) && films::reader_open ( plain, stock::path_join ( bench.root, "plain.film" ), 0.0, why ) && films::reader_open ( tiled, stock::path_join ( bench.root, "tiled.film" ), 0.0, why );

	report.expect ( fine && !films::reader_tiled ( plain ) && films::reader_tiled ( tiled ) && tiled.reel.head.levels == 4, why.empty ( ) ? "1100 pixels wide has sizes of 1100, 550, 275 and 137" : why.get ( ) );
	fine = fine && films::reader_read ( plain, 1, on, whole, why ) && films::reader_read ( tiled, 1, on, same, why );
	report.expect ( fine && whole.planes [ 0 ].bytes.count ( ) == same.planes [ 0 ].bytes.count ( ) && stock::bytes_equal ( whole.planes [ 0 ].bytes.data ( ), same.planes [ 0 ].bytes.data ( ), whole.planes [ 0 ].bytes.count ( ) ) && stock::bytes_equal ( whole.planes [ 1 ].bytes.data ( ), same.planes [ 1 ].bytes.data ( ), whole.planes [ 1 ].bytes.count ( ) ), "its full size is the same as without them" );
	fine = fine && films::reader_read_part ( tiled, 1, films::reel_part { 0, 2, 1, 3, 2 }, on, part, why );

	bool right = fine && part.shape.width == 588 && part.shape.height == 347;

	for ( int32_t p = 0; right && p < 3; p++ )
		for ( int32_t y = 0; y < part.planes [ p ].height; y++ )
			right = right && stock::bytes_equal ( part.planes [ p ].bytes.data ( ) + y * part.planes [ p ].width, whole.planes [ p ].bytes.data ( ) + ( y + ( p == 0 ? 256 : 128 ) ) * whole.planes [ p ].width + ( p == 0 ? 512 : 256 ), part.planes [ p ].width );

	report.expect ( right, why.empty ( ) ? "a part of it is that part of the whole" : why.get ( ) );
	fine = fine && films::reader_read_part ( tiled, 1, films::reel_whole ( tiled.shape, 1 ), on, part, why ) && films::frame_halve ( whole, small );

	double off = fine && part.planes [ 0 ].bytes.count ( ) == small.planes [ 0 ].bytes.count ( ) ? films_error ( part.planes [ 0 ].bytes.data ( ), small.planes [ 0 ].bytes.data ( ), small.planes [ 0 ].bytes.count ( ) ) : 255.0;

	on.stop ( );
	report.expect ( off < 1.5, stock::writer ( ).add ( "half the size is the average of the full one, off by " ).fixed ( off, 3 ).take ( ).get ( ) );

}

void tests::tiled_films_read_only_what_is_seen ( check& report ) {

	films_bench bench;
	tiled_supply from;
	films::reel_reader reel;
	films::frame part;
	jobs::pool on;
	stock::text why;

	if ( !films_bench_start ( bench, report ) || !tiled_film ( stock::path_join ( bench.root, "tiled.film" ), TILED_FILMS_TESTS_WIDTH, TILED_FILMS_TESTS_HEIGHT, 1, true, report ) )
		return;

	os::file_load ( stock::path_join ( bench.root, "tiled.film" ), from.bytes );

	sound::supply through;

	through.owner = &from;
	through.reads = tiled_supply_read;
	through.length = from.bytes.count ( );

	bool fine = on.start ( 1 ) && films::reel_open ( reel, through, why ) && films::reel_open_frame ( reel, through, 0, why );
	int64_t before = from.read;

	fine = fine && films::reel_read_part ( reel, through, 0, films::reel_part { 0, 5, 1, 1, 1 }, on, part, why );
	on.stop ( );
	report.expect ( fine && part.shape.width == 256 && ( from.read - before ) * 16 < from.bytes.count ( ), stock::writer ( ).add ( "one tile of 32 reads " ).number ( from.read - before ).add ( " of " ).number ( from.bytes.count ( ) ).add ( " bytes" ).take ( ).get ( ) );

}

void tests::tiled_films_follow_the_view ( check& report ) {

	films_bench bench;
	films::roll roll;
	films::roll_view view;
	stock::list < films::roll_piece > filled;
	stock::text why;

	if ( !films_bench_start ( bench, report ) || !tiled_film ( stock::path_join ( bench.root, "tiled.film" ), TILED_FILMS_TESTS_WIDTH, TILED_FILMS_TESTS_HEIGHT, 2, true, report ) )
		return;

	if ( !report.expect ( films::rolling_start ( roll, stock::path_join ( bench.root, "tiled.film" ), 0.0, why ), why.empty ( ) ? "it plays" : why.get ( ) ) )
		return;

	const films::roll_frame* shown = films::rolling_show ( roll, 0.0, false, ROLLING_PATIENCE );

	report.expect ( shown && shown->part.level == 1 && shown->width == 1024 && shown->small.empty ( ), "before it is seen the whole of it is read at a small size" );
	view = films::roll_view { 0.01, 0.01, 0.1, 0.1, 2000.0 };
	films::rolling_look ( roll, view );
	shown = films::rolling_show ( roll, 0.0, false, ROLLING_PATIENCE );
	report.expect ( shown && shown->part.level == 0 && shown->part.left == 0 && shown->part.across == 2 && shown->part.down == 2 && films::rolling_fill ( roll, *shown, filled ) && filled.empty ( ), "a near look at its corner reads the tiles there and those beside them" );
	view = films::roll_view { 0.8, 0.8, 0.95, 0.95, 2000.0 };
	films::rolling_look ( roll, view );

	if ( !shown )
		return;

	bool sharp = films::rolling_fill ( roll, *shown, filled );
	double off = 255.0;

	if ( !filled.empty ( ) && !filled [ 0 ].levels.empty ( ) ) {

		const films::roll_piece& one = filled [ 0 ];
		const uint8_t* at = one.levels [ 0 ].data ( ) + ( 100 * one.width + 100 ) * 4;

		off = stock::max ( stock::abs ( at [ 0 ] - ( 30.0 + ( one.x + 100 ) * 180.0 / TILED_FILMS_TESTS_WIDTH ) ), stock::abs ( at [ 1 ] - ( 30.0 + ( one.y + 100 ) * 180.0 / TILED_FILMS_TESTS_HEIGHT ) ) );

	}

	report.expect ( sharp && !filled.empty ( ) && off < 4.0, stock::writer ( ).add ( "until the tiles of another place are read a smaller size stands there, off by " ).fixed ( off, 2 ).take ( ).get ( ) );
	shown = films::rolling_show ( roll, 0.0, false, ROLLING_PATIENCE );
	report.expect ( shown && shown->part.left + shown->part.across == 8 && films::rolling_fill ( roll, *shown, filled ) && filled.empty ( ), "then they are there" );
	view = films::roll_view { 0.0, 0.0, 1.0, 1.0, 300.0 };
	films::rolling_look ( roll, view );
	shown = films::rolling_show ( roll, 0.0, false, ROLLING_PATIENCE );
	report.expect ( shown && shown->part.level == 2 && shown->width == 512, "and far away a small size is enough" );

}

void tests::tiled_films_survive_damage ( check& report ) {

	films_bench bench;
	stock::random_state dice = stock::random_seeded ( 0x7113Dull );
	stock::list < uint8_t > whole;
	int32_t refused = 0;
	bool told = true;

	if ( !films_bench_start ( bench, report ) || !tiled_film ( stock::path_join ( bench.root, "tiled.film" ), 520, 260, 2, true, report ) )
		return;

	os::file_load ( stock::path_join ( bench.root, "tiled.film" ), whole );

	for ( int32_t round = 0; round < TILED_FILMS_TESTS_DAMAGED; round++ ) {

		tiled_supply from;
		films::reel_reader reel;
		films::frame one;
		jobs::pool on;
		stock::text why;
		uint32_t size = static_cast < uint32_t > ( whole.count ( ) );

		from.bytes = whole;

		for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 4 ); k < count; k++ ) {

			uint32_t near = stock::random_below ( dice, 3 );
			uint32_t at = near == 0 ? stock::random_below ( dice, 64 ) : near == 1 ? size - 1 - stock::random_below ( dice, 32 ) : stock::random_below ( dice, size );

			from.bytes [ static_cast < int32_t > ( at ) ] = static_cast < uint8_t > ( stock::random_next ( dice ) );

		}

		if ( round % 7 == 0 )
			from.bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

		sound::supply through;

		through.owner = &from;
		through.reads = tiled_supply_read;
		through.length = from.bytes.count ( );

		bool fine = on.start ( 1 ) && films::reel_open ( reel, through, why );

		for ( int32_t i = 0; fine && i < stock::min ( reel.head.frames, 2 ); i++ )
			fine = reel.head.levels > 0 ? films::reel_read_part ( reel, through, i, films::reel_whole ( reel.head.shape, i % reel.head.levels ), on, one, why ) : films::reel_read ( reel, through, i, on, one, why );

		on.stop ( );
		refused += fine ? 0 : 1;
		told = told && ( fine || !why.empty ( ) );

	}

	report.expect ( told && refused > TILED_FILMS_TESTS_DAMAGED / 4, stock::writer ( ).add ( "damaged films are refused with a reason or read, " ).number ( refused ).add ( " refused" ).take ( ).get ( ) );

}

void tests::sights_know_what_is_on_screen ( check& report ) {

	graphics::picture_sight sight;
	graphics::sprite one;
	const float window [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const int32_t clip [ 4 ] = { 0, 0, 100, 50 };

	one.position [ 0 ] = 0.0f;
	one.position [ 1 ] = 25.0f;
	one.size [ 0 ] = 400.0f;
	one.size [ 1 ] = 100.0f;
	graphics::sights_sprite ( sight, one, window, clip );
	report.expect ( stock::abs ( sight.left - 0.5f ) < 0.001f && stock::abs ( sight.right - 0.75f ) < 0.001f && stock::abs ( sight.top - 0.25f ) < 0.001f && stock::abs ( sight.bottom - 0.75f ) < 0.001f && stock::abs ( sight.across - 400.0f ) < 0.5f && stock::abs ( sight.down - 100.0f ) < 0.5f, "a sprite that reaches past the picture is seen in part" );
	sight = graphics::picture_sight ( );
	one.flip_x = true;
	graphics::sights_sprite ( sight, one, window, clip );
	report.expect ( stock::abs ( sight.left - 0.25f ) < 0.001f && stock::abs ( sight.right - 0.5f ) < 0.001f, "and the other part when it is turned over" );
	sight = graphics::picture_sight ( );
	one.position [ 0 ] = -500.0f;
	graphics::sights_sprite ( sight, one, window, clip );
	report.expect ( !graphics::sights_seen ( sight ), "outside it nothing is" );

	float model [ 16 ] = { 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f };
	const float lens [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.1f, 0.0f };

	sight = graphics::picture_sight ( );
	graphics::sights_card ( sight, model, lens, 200.0f, 200.0f );
	report.expect ( stock::abs ( sight.left ) < 0.001f && stock::abs ( sight.right - 1.0f ) < 0.001f && stock::abs ( sight.across - 200.0f ) < 0.5f, "a card that fills the picture is seen whole" );
	model [ 12 ] = 1.0f;
	model [ 13 ] = 1.0f;
	sight = graphics::picture_sight ( );
	graphics::sights_card ( sight, model, lens, 200.0f, 200.0f );
	report.expect ( stock::abs ( sight.right - 0.5f ) < 0.001f && stock::abs ( sight.top - 0.5f ) < 0.001f && stock::abs ( sight.bottom - 1.0f ) < 0.001f, "one up and to the right shows its lower left" );
	model [ 14 ] = 1.0f;
	sight = graphics::picture_sight ( );
	graphics::sights_card ( sight, model, lens, 200.0f, 200.0f );
	report.expect ( !graphics::sights_seen ( sight ), "and one behind the eye is not seen" );

}

bool tests::tiled_shot_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	tiled_shot& shot = *static_cast < tiled_shot* > ( given );
	const float center [ 2 ] = { static_cast < float > ( TILED_FILMS_TESTS_SHOT * 0.5 + ( 0.5 - shot.u ) * TILED_FILMS_TESTS_WIDTH ), static_cast < float > ( TILED_FILMS_TESTS_SHOT * 0.5 + ( 0.5 - shot.v ) * TILED_FILMS_TESTS_HEIGHT ) };
	const float size [ 2 ] = { TILED_FILMS_TESTS_WIDTH, TILED_FILMS_TESTS_HEIGHT };
	const float window [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	paint.content_root = shot.root;
	paint.pictures.patient = true;
	play::screening_show_begin ( shot.films, paint );
	play::screening_show_one ( shot.films, stock::text ( "tiled.film" ), stock::text ( "tiled.film" ), shot.cell, paint );
	play::screening_show_end ( shot.films, paint );

	bool fine = graphics::canvas_game_picture ( paint, stock::text ( "tiled.film" ), center, size, 0.0f, window, tint, false, false, true );

	shot.sight = graphics::canvas_sight ( paint, play::screening_key ( paint, stock::text ( "tiled.film" ) ), stock::text ( "tiled.film" ) );

	return fine;

}

void tests::tiled_films_are_drawn_in_parts ( check& report ) {

	films_bench bench;
	tiled_shot shot;
	gpu::device_options options;
	stock::list < uint8_t > pixels;
	stock::text why;
	const float clear [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const double places [ 3 ] [ 2 ] = { { 0.2, 0.3 }, { 0.9, 0.8 }, { 0.5, 0.5 } };

	if ( !films_bench_start ( bench, report ) || !tiled_film ( stock::path_join ( bench.root, "tiled.film" ), TILED_FILMS_TESTS_WIDTH, TILED_FILMS_TESTS_HEIGHT, 1, true, report ) )
		return;

	options.overlays_off = true;
	options.backend = gpu::backend_kind::REFERENCE;
	shot.root = bench.root;

	gpu::device on = gpu::device_open ( options, why );

	if ( !report.expect ( gpu::device_valid ( on ), why.get ( ) ) )
		return;

	for ( const double ( &place ) [ 2 ] : places ) {

		shot.u = place [ 0 ];
		shot.v = place [ 1 ];

		bool drawn = graphics::offscreen_draw ( on, TILED_FILMS_TESTS_SHOT, TILED_FILMS_TESTS_SHOT, clear, tiled_shot_fill, &shot, pixels, why );
		const uint8_t* at = pixels.data ( ) + ( TILED_FILMS_TESTS_SHOT / 2 * TILED_FILMS_TESTS_SHOT + TILED_FILMS_TESTS_SHOT / 2 ) * 4;
		double off = drawn ? stock::max ( stock::abs ( at [ 0 ] - ( 30.0 + shot.u * 180.0 ) ), stock::abs ( at [ 1 ] - ( 30.0 + shot.v * 180.0 ) ) ) : 255.0;
		films::roll roll;
		films::roll_view view { shot.sight.left, shot.sight.top, shot.sight.right, shot.sight.bottom, shot.sight.across };

		report.expect ( off < 4.0, stock::writer ( ).add ( drawn ? "the picture is right there, off by " : why.get ( ) ).fixed ( off, 2 ).take ( ).get ( ) );

		bool opened = films::rolling_start ( roll, stock::path_join ( bench.root, "tiled.film" ), 0.0, why );

		if ( !report.expect ( opened, why.empty ( ) ? "the film opens" : why.get ( ) ) )
			continue;

		films::rolling_look ( roll, view );

		const films::roll_frame* shown = films::rolling_show ( roll, 0.0, false, ROLLING_PATIENCE );

		report.expect ( shown && shown->part.level == 0 && shown->part.across <= 4 && shown->part.down <= 4, stock::writer ( ).add ( "what is seen needs " ).number ( shown ? shown->part.across * shown->part.down : 0 ).add ( " of 32 tiles" ).take ( ).get ( ) );

	}

	play::screening_stop ( shot.films );
	gpu::device_close ( on );

}

void tests::tiled_films_tests ( suite& into ) {

	into.add ( "tiled_films_keep_every_size", tiled_films_keep_every_size );
	into.add ( "tiled_films_read_only_what_is_seen", tiled_films_read_only_what_is_seen );
	into.add ( "tiled_films_follow_the_view", tiled_films_follow_the_view );
	into.add ( "tiled_films_survive_damage", tiled_films_survive_damage );
	into.add ( "sights_know_what_is_on_screen", sights_know_what_is_on_screen );
	into.add ( "tiled_films_are_drawn_in_parts", tiled_films_are_drawn_in_parts );

}