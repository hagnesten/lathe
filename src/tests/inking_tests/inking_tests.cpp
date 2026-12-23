#include "tests/inking_tests/inking_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/inking/inking.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/threading/threads/threads.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::inking_file ( const inking_stage& stage, const char* color ) {

	stock::text file = stock::writer ( ).add ( "<svg viewBox='0 0 16 16'><circle cx='8' cy='8' r='8' fill='" ).add ( color ).add ( "'/></svg>" ).take ( );

	return os::file_replace ( stock::path_join ( stage.bench.root, stock::text ( "disk.svg" ) ), reinterpret_cast < const uint8_t* > ( file.get ( ) ), file.size ( ) ) == os::file_error::NONE;

}

bool tests::inking_start ( check& report, inking_stage& stage ) {

	const float size [ 2 ] = { 6.0f, 6.0f };

	if ( !lineup_start ( report, stage.bench ) || !report.expect ( inking_file ( stage, "red" ), "a drawing is written" ) )
		return false;

	world::entity one = lineup_sprite ( stage.bench, 0.0, 0.0, 0.0, "disk.svg" );

	lineup_put ( stage.bench.game, one, stage.bench.game.types.scale_2d, size, 8 );

	return true;

}

bool tests::inking_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	inking_stage& stage = *static_cast < inking_stage* > ( given );

	paint.pictures.at_once = !stage.threaded;

	while ( stage.threaded && paint.pictures.desk && paint.pictures.desk->busy && paint.pictures.desk->finished.load ( ) == 0 )
		os::thread_yield ( );

	if ( stage.frame == stage.change_at ) {

		inking_file ( stage, "blue" );
		graphics::canvas_reload ( paint, stock::path_join ( stage.bench.root, stock::text ( "disk.svg" ) ) );

	}

	stage.frame++;

	bool fine = lineup_fill ( paint, list, &stage.bench );

	for ( const graphics::picture_slot& slot : paint.pictures.slots ) {

		if ( !slot.inked )
			continue;

		stage.plain = slot.plain_width;
		stage.drawn = slot.drawn;

	}

	return fine;

}

bool tests::inking_shot ( check& report, inking_stage& stage, gpu::device on, bool together, int32_t frames, stock::list < uint8_t >& pixels ) {

	stock::text why;

	stage.frame = 0;
	stage.bench.output.sheaf = together ? code::screen_sheaf : nullptr;

	return report.expect ( graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, inking_fill, &stage, pixels, why, frames ), stock::writer ( ).add ( "the drawing is shown " ).add ( why ).get ( ) );

}

void tests::inking_count ( const stock::list < uint8_t >& pixels, int32_t& full, int32_t& partly ) {

	full = 0;
	partly = 0;

	for ( int32_t i = 0; i < pixels.count ( ); i += 4 ) {

		int32_t most = stock::max < int32_t > ( pixels [ i ], pixels [ i + 2 ] );

		full += most > 245 ? 1 : 0;
		partly += most > 10 && most <= 245 ? 1 : 0;

	}

}

void tests::inking_sizes_go_by_steps ( check& report ) {

	int32_t before = 0;
	bool fine = true;

	for ( int32_t asked = 1; asked < 5000; asked++ ) {

		int32_t side = graphics::inking_side ( static_cast < float > ( asked ), 0 );

		fine = fine && side >= before && ( side >= asked || side == INKING_MOST ) && ( side == INKING_LEAST || side * 2 <= asked * 3 + 2 );
		before = side;

	}

	report.expect ( fine, "a drawing is made at least as large as it is shown and at most half as large again" );
	report.expect ( graphics::inking_side ( 200.0f, 384 ) == 384 && graphics::inking_side ( 100.0f, 384 ) == 384 && graphics::inking_side ( 60.0f, 384 ) == 64, "shown smaller, it is made again only when it is far too large" );

}

void tests::inking_sprites_are_drawn_as_large_as_shown ( check& report ) {

	inking_stage stage;
	stock::list < uint8_t > pixels [ 2 ];

	if ( !inking_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	for ( int32_t i = 0; i < 2 && gpu::device_valid ( on ); i++ ) {

		int32_t full = 0;
		int32_t partly = 0;

		if ( !inking_shot ( report, stage, on, i == 0, 1, pixels [ i ] ) )
			break;

		inking_count ( pixels [ i ], full, partly );

		double radius = stock::sqrt ( ( full + partly * 0.5 ) / stock::pi );

		report.expect ( stage.plain == 16 && stage.drawn >= radius * 2.0 && stage.drawn <= radius * 3.0 + 4.0, stock::writer ( ).add ( "a drawing 16 wide shown " ).number ( stock::round_to_int32 ( radius * 2.0 ) ).add ( " pixels wide is made " ).number ( stage.drawn ).add ( " wide" ).get ( ) );
		report.expect ( radius > 20.0 && partly < radius * stock::pi * 2.0 * 2.0, stock::writer ( ).add ( "so its edge is sharp: " ).number ( partly ).add ( " pixels between full and clear around a radius of " ).number ( stock::round_to_int32 ( radius ) ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::inking_works_beside_the_frames ( check& report ) {

	inking_stage stage;
	stock::list < uint8_t > pixels;
	int32_t full = 0;
	int32_t partly = 0;

	if ( !inking_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	stage.threaded = true;

	if ( gpu::device_valid ( on ) && inking_shot ( report, stage, on, true, 4, pixels ) ) {

		inking_count ( pixels, full, partly );
		report.expect ( stage.drawn >= 64 && partly < 340, "a drawing made on a thread of its own is taken into a later frame" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::inking_follows_changed_files ( check& report ) {

	inking_stage stage;
	stock::list < uint8_t > pixels;

	if ( !inking_start ( report, stage ) )
		return;

	gpu::device on = reference_device_open ( report );

	stage.change_at = 3;

	if ( gpu::device_valid ( on ) && inking_shot ( report, stage, on, true, 6, pixels ) ) {

		int32_t at = ( LINEUP_TEST_HEIGHT / 2 * LINEUP_TEST_WIDTH + LINEUP_TEST_WIDTH / 2 ) * 4;

		report.expect ( pixels [ at ] < 10 && pixels [ at + 2 ] > 245 && stage.drawn >= 64, "a drawing that changes on disk is made again, as large as it was" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( stage.bench.root );

}

void tests::inking_tests ( suite& into ) {

	into.add ( "inking_sizes_go_by_steps", inking_sizes_go_by_steps );
	into.add ( "inking_sprites_are_drawn_as_large_as_shown", inking_sprites_are_drawn_as_large_as_shown );
	into.add ( "inking_works_beside_the_frames", inking_works_beside_the_frames );
	into.add ( "inking_follows_changed_files", inking_follows_changed_files );

}