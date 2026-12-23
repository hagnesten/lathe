#include "tests/coarse_tests/coarse_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/stencil_tests/stencil_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"

void tests::coarse_look ( lineup_bench& bench, double x, bool coarse ) {

	const double at [ 3 ] = { x, 0.0, 0.0 };

	bench.lens.pixels = 4.0f;
	bench.lens.coarse = coarse;
	lineup_put ( bench.game, bench.eye, bench.game.types.position, at, 24 );
	lineup_put ( bench.game, bench.eye, bench.game.types.camera_2d, &bench.lens, sizeof ( lathe::camera_2d ) );
	bench.game.tick++;

}

bool tests::coarse_draw ( lineup_bench& bench, gpu::device on, stock::list < uint8_t >& pixels ) {

	stock::text why;

	return graphics::offscreen_draw ( on, LINEUP_TEST_WIDTH, LINEUP_TEST_HEIGHT, nullptr, lineup_fill, &bench, pixels, why ) && pixels.count ( ) == LINEUP_TEST_WIDTH * LINEUP_TEST_HEIGHT * 4;

}

int32_t tests::coarse_uneven ( const stock::list < uint8_t >& pixels, int32_t shift ) {

	int32_t uneven = 0;

	for ( int32_t y = LINEUP_TEST_HEIGHT / 2 % COARSE_TEST_STEP; y + 1 < LINEUP_TEST_HEIGHT; y += COARSE_TEST_STEP ) {

		for ( int32_t x = shift; x + 1 < LINEUP_TEST_WIDTH; x += COARSE_TEST_STEP ) {

			const uint8_t* one = pixels.data ( ) + ( y * LINEUP_TEST_WIDTH + x ) * 4;
			const uint8_t* under = one + LINEUP_TEST_WIDTH * 4;

			uneven += stock::bytes_equal ( one, one + 4, 4 ) && stock::bytes_equal ( one, under, 8 ) ? 0 : 1;

		}

	}

	return uneven;

}

int32_t tests::coarse_moved ( const stock::list < uint8_t >& before, const stock::list < uint8_t >& after ) {

	int32_t differs = 0;

	for ( int32_t y = 0; y < LINEUP_TEST_HEIGHT; y++ )
		for ( int32_t x = COARSE_TEST_MARGIN; x < LINEUP_TEST_WIDTH - COARSE_TEST_MARGIN; x++ )
			differs += stock::bytes_equal ( before.data ( ) + ( y * LINEUP_TEST_WIDTH + x + 1 ) * 4, after.data ( ) + ( y * LINEUP_TEST_WIDTH + x ) * 4, 4 ) ? 0 : 1;

	return differs;

}

void tests::coarse_turned_art_keeps_to_the_pixels ( check& report ) {

	lineup_bench bench;
	stock::list < uint8_t > pixels;
	const float turn = 0.6f;
	const float size [ 2 ] = { 3.0f, 3.0f };

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		for ( int32_t i = 0; i < 5; i++ ) {

			world::entity one = lineup_sprite ( bench, i * 3.3 - 6.6, 0.3, 0.0, i % 2 == 0 ? "leaf.png" : "coin.png" );

			lineup_put ( bench.game, one, bench.game.types.rotation_2d, &turn, 4 );
			lineup_put ( bench.game, one, bench.game.types.scale_2d, size, 8 );

		}

		coarse_look ( bench, 0.0, false );
		report.expect ( coarse_draw ( bench, on, pixels ) && coarse_uneven ( pixels, 0 ) > 50, "drawn at the screen's resolution, turned sprites have edges finer than the art" );
		coarse_look ( bench, 0.0, true );
		report.expect ( coarse_draw ( bench, on, pixels ), "the view draws at the art's" );
		report.same ( coarse_uneven ( pixels, 0 ), 0, "where every pixel of the art is one square of the screen" );

		int32_t painted = 0;

		for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
			painted += pixels [ i ] != 0 ? 1 : 0;

		report.expect ( painted > 1000, "with the sprites in it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coarse_scrolls_by_whole_screen_pixels ( check& report ) {

	lineup_bench bench;
	stock::list < uint8_t > before;
	stock::list < uint8_t > after;
	const float turn = 0.6f;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		lineup_field ( bench, 200, 2 );

		for ( int32_t i = 0; i < bench.sprites.count ( ); i += 3 )
			lineup_put ( bench.game, bench.sprites [ i ], bench.game.types.rotation_2d, &turn, 4 );

		coarse_look ( bench, 0.0, true );
		report.expect ( coarse_draw ( bench, on, before ), "the view draws" );

		for ( int32_t i = 1; i <= 3; i++ ) {

			coarse_look ( bench, i / COARSE_TEST_SCALE, true );
			report.expect ( coarse_draw ( bench, on, after ), "and draws moved" );
			report.same ( coarse_moved ( before, after ), 0, "a camera one screen pixel farther shows the same picture one screen pixel over" );
			report.same ( coarse_uneven ( after, i % COARSE_TEST_STEP ), 0, "still in squares, which start one pixel over" );
			before = after;

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coarse_sheaves_and_pictures_look_alike ( check& report ) {

	lineup_bench bench;
	const float turn = 0.6f;

	if ( !lineup_start ( report, bench ) )
		return;

	lineup_field ( bench, 200, 2 );

	for ( int32_t i = 0; i < bench.sprites.count ( ); i += 3 )
		lineup_put ( bench.game, bench.sprites [ i ], bench.game.types.rotation_2d, &turn, 4 );

	coarse_look ( bench, 0.125, true );

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) )
		report.same ( lineup_differs ( bench, on ), 0, "sprites drawn together land on the same pixels as one by one" );

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coarse_clear_views_blend_once ( check& report ) {

	lineup_bench bench;
	stock::list < uint8_t > pixels;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		stencil_box ( bench, 0.0, 0.0, 6.0f, 6.0f, { 1.0f, 0.0f, 0.0f, 0.5f } );
		coarse_look ( bench, 0.0, true );
		report.expect ( coarse_draw ( bench, on, pixels ), "a view with no background draws" );

		int32_t red = stencil_red ( bench, on, 80, 45 );

		report.expect ( red >= 126 && red <= 129, "what is half clear in it is half clear over what is behind, not a quarter" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coarse_stencils_still_cut ( check& report ) {

	lineup_bench bench;
	lathe::stencil_2d look;

	if ( !lineup_start ( report, bench ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) ) {

		world::entity cover = stencil_box ( bench, 0.0, 0.0, 8.0f, 8.0f, { 1.0f, 0.0f, 0.0f, 1.0f } );
		world::entity hole = stencil_box ( bench, 2.0, 1.0, 2.0f, 4.0f, { 0.0f, 0.0f, 0.0f, 1.0f } );

		stencil_cut ( bench, cover, hole, false );
		lineup_put ( bench.game, hole, bench.game.types.stencil_2d, &look, sizeof ( look ) );
		coarse_look ( bench, 0.0, true );
		report.same ( stencil_red ( bench, on, 96, 45 ), 255, "the stencil shows what it covers" );
		report.same ( stencil_red ( bench, on, 84, 45 ), 0, "nothing to its left" );
		report.same ( stencil_red ( bench, on, 108, 45 ), 0, "nor to its right" );
		stencil_cut ( bench, cover, hole, true );
		report.same ( stencil_red ( bench, on, 96, 45 ), 0, "turned round, it is a hole" );
		report.same ( stencil_red ( bench, on, 84, 45 ), 255, "in what is around it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( bench.root );

}

void tests::coarse_tests ( suite& into ) {

	into.add ( "coarse_turned_art_keeps_to_the_pixels", coarse_turned_art_keeps_to_the_pixels );
	into.add ( "coarse_scrolls_by_whole_screen_pixels", coarse_scrolls_by_whole_screen_pixels );
	into.add ( "coarse_sheaves_and_pictures_look_alike", coarse_sheaves_and_pictures_look_alike );
	into.add ( "coarse_clear_views_blend_once", coarse_clear_views_blend_once );
	into.add ( "coarse_stencils_still_cut", coarse_stencils_still_cut );

}