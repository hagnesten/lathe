#include "tests/flashes_tests/flashes_tests.h"

void tests::flashes_run ( image::flash_watch& watch, uint32_t first, uint32_t second, double flashes, double seconds, float wide, float high ) {

	stock::list < uint8_t > pixels;

	pixels.resize ( FLASHES_TESTS_WIDTH * FLASHES_TESTS_HEIGHT * 4 );

	for ( int32_t frame = 0; frame < static_cast < int32_t > ( seconds * 60.0 ); frame++ ) {

		double time = frame / 60.0;
		bool lit = static_cast < int32_t > ( time * flashes * 2.0 + 0.001 ) % 2 == 1;

		for ( int32_t i = 0; i < FLASHES_TESTS_WIDTH * FLASHES_TESTS_HEIGHT; i++ ) {

			bool inside = i % FLASHES_TESTS_WIDTH < wide * FLASHES_TESTS_WIDTH && i / FLASHES_TESTS_WIDTH < high * FLASHES_TESTS_HEIGHT;
			uint32_t color = lit && inside ? second : first;

			pixels [ i * 4 ] = static_cast < uint8_t > ( color >> 16 );
			pixels [ i * 4 + 1 ] = static_cast < uint8_t > ( color >> 8 );
			pixels [ i * 4 + 2 ] = static_cast < uint8_t > ( color );
			pixels [ i * 4 + 3 ] = 255;

		}

		image::flashes_add ( watch, pixels.data ( ), FLASHES_TESTS_WIDTH, FLASHES_TESTS_HEIGHT, time );

	}

}

void tests::flashes_more_than_three_a_second_are_found ( check& report ) {

	image::flash_watch fast;
	image::flash_watch slow;
	image::flash_watch still;

	flashes_run ( fast, 0x000000, 0xffffff, 5.0, 3.0, 1.0f, 1.0f );
	flashes_run ( slow, 0x000000, 0xffffff, 2.5, 3.0, 1.0f, 1.0f );
	flashes_run ( still, 0x808080, 0x808080, 5.0, 2.0, 1.0f, 1.0f );

	if ( report.expect ( fast.found.count ( ) == 1, "five flashes a second over the whole screen are one finding" ) ) {

		report.expect ( fast.found [ 0 ].kind == image::flash_kind::LIGHT && fast.found [ 0 ].share == 1.0f, "of light, everywhere" );
		report.expect ( fast.found [ 0 ].from < 0.1 && fast.found [ 0 ].to > 2.9, "that lasts from the start to the end" );

	}

	report.expect ( slow.found.empty ( ), "two and a half a second are not too many" );
	report.expect ( still.found.empty ( ) && still.frames == 120, "a picture that stands still has none" );
	report.expect ( !image::flashes_add ( still, nullptr, 192, 108, 0.0 ), "no pixels are refused" );

}

void tests::flashes_that_are_small_or_faint_pass ( check& report ) {

	image::flash_watch small;
	image::flash_watch corner;
	image::flash_watch faint;
	image::flash_watch bright;

	flashes_run ( small, 0x000000, 0xffffff, 6.0, 2.0, 0.12f, 0.12f );
	flashes_run ( corner, 0x000000, 0xffffff, 6.0, 2.0, 0.25f, 0.25f );
	flashes_run ( faint, 0x404040, 0x505050, 6.0, 2.0, 1.0f, 1.0f );
	flashes_run ( bright, 0xf0f0f0, 0xffffff, 6.0, 2.0, 1.0f, 1.0f );
	report.expect ( small.found.empty ( ), "a lamp in the corner may blink" );
	report.expect ( corner.found.count ( ) == 1 && corner.found [ 0 ].column == 0 && corner.found [ 0 ].row == 0, "a quarter of the screen each way may not, and the finding says where" );
	report.expect ( faint.found.empty ( ), "a small change of light is no flash" );
	report.expect ( bright.found.empty ( ), "nor is one between two bright pictures" );

}

void tests::flashes_of_red_are_found_apart ( check& report ) {

	image::flash_watch red;
	image::flash_watch blue;

	flashes_run ( red, 0x000000, 0xa00000, 6.0, 2.0, 1.0f, 1.0f );
	flashes_run ( blue, 0x000000, 0x0000ff, 6.0, 2.0, 1.0f, 1.0f );
	report.expect ( red.found.count ( ) == 1 && red.found [ 0 ].kind == image::flash_kind::RED, "a dark saturated red that is too dim to count as light still counts as red" );
	report.expect ( blue.found.empty ( ), "a blue as dim does not" );

}

void tests::flashes_tests ( suite& into ) {

	into.add ( "flashes_more_than_three_a_second_are_found", flashes_more_than_three_a_second_are_found );
	into.add ( "flashes_that_are_small_or_faint_pass", flashes_that_are_small_or_faint_pass );
	into.add ( "flashes_of_red_are_found_apart", flashes_of_red_are_found_apart );

}