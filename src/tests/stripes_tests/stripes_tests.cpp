#include "tests/stripes_tests/stripes_tests.h"

image::stripe_look tests::stripes_drawn ( int32_t across, int32_t down, int32_t period, uint8_t dark, uint8_t light, int32_t wide ) {

	stock::list < uint8_t > pixels;
	image::stripe_look look;

	pixels.resize ( STRIPES_TESTS_WIDTH * STRIPES_TESTS_HEIGHT * 4 );

	for ( int32_t i = 0; i < STRIPES_TESTS_WIDTH * STRIPES_TESTS_HEIGHT; i++ ) {

		int32_t x = i % STRIPES_TESTS_WIDTH;
		int32_t y = i / STRIPES_TESTS_WIDTH;
		int32_t place = x * across + y * down + STRIPES_TESTS_WIDTH * period;
		uint8_t value = x < wide && place % period >= period / 2 ? light : dark;

		for ( int32_t c = 0; c < 4; c++ )
			pixels [ i * 4 + c ] = c == 3 ? 255 : value;

	}

	image::stripes_find ( pixels.data ( ), STRIPES_TESTS_WIDTH, STRIPES_TESTS_HEIGHT, look );

	return look;

}

void tests::stripes_are_found_each_way ( check& report ) {

	image::stripe_look standing = stripes_drawn ( 1, 0, 32, 0, 255, STRIPES_TESTS_WIDTH );
	image::stripe_look lying = stripes_drawn ( 0, 1, 32, 0, 255, STRIPES_TESTS_WIDTH );
	image::stripe_look rising = stripes_drawn ( 1, 1, 32, 0, 255, STRIPES_TESTS_WIDTH );
	image::stripe_look falling = stripes_drawn ( 1, -1, 32, 0, 255, STRIPES_TESTS_WIDTH );

	report.expect ( image::stripes_harmful ( standing ) && standing.share > 0.9f, "standing stripes over the screen are found" );
	report.expect ( image::stripes_harmful ( lying ) && lying.share > 0.85f, "and lying ones" );
	report.expect ( image::stripes_harmful ( rising ) && image::stripes_harmful ( falling ), "and slanted ones both ways" );

}

void tests::stripes_that_are_few_faint_or_small_pass ( check& report ) {

	report.expect ( !image::stripes_harmful ( stripes_drawn ( 1, 0, 320, 0, 255, STRIPES_TESTS_WIDTH ) ), "two broad bands are no pattern" );
	report.expect ( !image::stripes_harmful ( stripes_drawn ( 1, 0, 32, 64, 80, STRIPES_TESTS_WIDTH ) ), "faint stripes pass" );
	report.expect ( !image::stripes_harmful ( stripes_drawn ( 1, 0, 16, 0, 255, 120 ) ), "and strong ones on a small part of the screen" );
	report.expect ( !image::stripes_harmful ( stripes_drawn ( 1, 0, 32, 90, 90, STRIPES_TESTS_WIDTH ) ), "and an even gray" );

	image::stripe_look look;

	report.expect ( !image::stripes_find ( nullptr, 640, 360, look ), "no pixels are refused" );

}

void tests::stripes_tests ( suite& into ) {

	into.add ( "stripes_are_found_each_way", stripes_are_found_each_way );
	into.add ( "stripes_that_are_few_faint_or_small_pass", stripes_that_are_few_faint_or_small_pass );

}