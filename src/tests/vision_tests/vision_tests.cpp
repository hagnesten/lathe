#include "tests/vision_tests/vision_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/showing/showing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const float tests::vision_patches [ VISION_TESTS_PATCHES ] [ 4 ] = {
	{ 0.8f, 0.2f, 0.2f, 1.0f },
	{ 0.2f, 0.6f, 0.2f, 1.0f },
	{ 0.2f, 0.4f, 1.0f, 1.0f },
	{ 0.6f, 0.6f, 0.6f, 1.0f }
};

float tests::vision_apart ( const graphics::vision_filter& seen, const float* one, const float* other ) {

	float first [ 3 ] = { };
	float second [ 3 ] = { };
	float sum = 0.0f;

	graphics::vision_apply ( seen, one, first );
	graphics::vision_apply ( seen, other, second );

	for ( int32_t c = 0; c < 3; c++ )
		sum += ( first [ c ] - second [ c ] ) * ( first [ c ] - second [ c ] );

	return stock::sqrt ( sum );

}

void tests::vision_filters_keep_grays_and_part_confused_colors ( check& report ) {

	const char* names [ VISION_KINDS ] = { "full color vision", "weak red", "weak green", "weak blue" };
	const float pairs [ VISION_KINDS ] [ 2 ] [ 3 ] = {
		{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
		{ { 0.65f, 0.30f, 0.25f }, { 0.36f, 0.40f, 0.25f } },
		{ { 0.70f, 0.40f, 0.30f }, { 0.48f, 0.52f, 0.30f } },
		{ { 0.30f, 0.60f, 0.40f }, { 0.30f, 0.58f, 0.62f } }
	};

	for ( int32_t kind = 1; kind < VISION_KINDS; kind++ ) {

		graphics::vision_filter seen;
		graphics::vision_filter helped;
		float gray = 0.0f;

		seen.kind = static_cast < graphics::vision_kind > ( kind );
		seen.seen = true;
		helped.kind = seen.kind;

		for ( int32_t i = 0; i <= 10; i++ ) {

			const float level [ 3 ] = { static_cast < float > ( i ) * 0.1f, static_cast < float > ( i ) * 0.1f, static_cast < float > ( i ) * 0.1f };
			float out [ 2 ] [ 3 ] = { };

			graphics::vision_apply ( seen, level, out [ 0 ] );
			graphics::vision_apply ( helped, level, out [ 1 ] );

			for ( int32_t c = 0; c < 3; c++ )
				gray = stock::max ( gray, stock::max ( stock::abs ( out [ 0 ] [ c ] - level [ c ] ), stock::abs ( out [ 1 ] [ c ] - level [ c ] ) ) );

		}

		float first [ 3 ] = { };
		float second [ 3 ] = { };

		graphics::vision_apply ( helped, pairs [ kind ] [ 0 ], first );
		graphics::vision_apply ( helped, pairs [ kind ] [ 1 ], second );

		float before = vision_apart ( seen, pairs [ kind ] [ 0 ], pairs [ kind ] [ 1 ] );
		float after = vision_apart ( seen, first, second );

		report.expect ( gray < 0.001f, stock::writer ( ).add ( names [ kind ] ).add ( ": grays stay as they are" ).take ( ).get ( ) );
		report.expect ( after > before * 1.3f, stock::writer ( ).add ( names [ kind ] ).add ( ": two colors that look " ).fixed ( static_cast < double > ( before ), 3 ).add ( " apart look " ).fixed ( static_cast < double > ( after ), 3 ).add ( " apart with the filter" ).take ( ).get ( ) );

	}

	graphics::vision_filter none;
	graphics::vision_filter half;
	float whole [ 9 ] = { };
	float part [ 9 ] = { };
	bool between = true;

	half.kind = graphics::vision_kind::GREEN_WEAK;
	graphics::vision_matrix ( half, whole );
	half.strength = 0.5f;
	graphics::vision_matrix ( half, part );

	for ( int32_t i = 0; i < 9; i++ )
		between = between && stock::abs ( part [ i ] - ( ( i % 4 == 0 ? 1.0f : 0.0f ) + whole [ i ] ) * 0.5f ) < 0.0001f;

	report.expect ( between, "half the strength is halfway to the whole filter" );
	half.strength = 0.0f;
	report.expect ( !graphics::vision_wanted ( none ) && !graphics::vision_wanted ( half ), "full color vision and no strength ask for no filter" );

}

bool tests::vision_fill ( graphics::canvas& paint, gpu::commands, void* given ) {

	const graphics::vision_filter& filter = *static_cast < const graphics::vision_filter* > ( given );
	const float side = static_cast < float > ( VISION_TESTS_WIDTH / VISION_TESTS_PATCHES );

	for ( int32_t i = 0; i < VISION_TESTS_PATCHES; i++ )
		graphics::canvas_rectangle ( paint, static_cast < float > ( i ) * side, 0.0f, side, static_cast < float > ( VISION_TESTS_HEIGHT ), vision_patches [ i ] );

	graphics::showing_filter ( paint, filter, 0.0f, static_cast < float > ( VISION_TESTS_HEIGHT / 2 ), static_cast < float > ( VISION_TESTS_WIDTH ), static_cast < float > ( VISION_TESTS_HEIGHT / 2 ) );

	return true;

}

void tests::vision_look ( check& report, gpu::device on ) {

	const int32_t side = VISION_TESTS_WIDTH / VISION_TESTS_PATCHES;
	graphics::vision_filter none;
	stock::list < uint8_t > plain;
	stock::text why;
	bool fine = graphics::offscreen_draw ( on, VISION_TESTS_WIDTH, VISION_TESTS_HEIGHT, nullptr, vision_fill, &none, plain, why );

	if ( !report.expect ( fine, why.get ( ) ) )
		return;

	for ( int32_t kind = 1; kind < VISION_KINDS; kind++ ) {

		graphics::vision_filter filter;
		stock::list < uint8_t > pixels;
		int32_t above = 0;
		int32_t below = 0;

		filter.kind = static_cast < graphics::vision_kind > ( kind );
		filter.seen = kind == 2;
		fine = graphics::offscreen_draw ( on, VISION_TESTS_WIDTH, VISION_TESTS_HEIGHT, nullptr, vision_fill, &filter, pixels, why );

		if ( !report.expect ( fine, why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < VISION_TESTS_WIDTH * VISION_TESTS_HEIGHT / 2 * 4; i++ )
			above += pixels [ i ] != plain [ i ] ? 1 : 0;

		for ( int32_t i = 0; i < VISION_TESTS_PATCHES; i++ ) {

			int32_t at = ( VISION_TESTS_HEIGHT * 3 / 4 * VISION_TESTS_WIDTH + i * side + side / 2 ) * 4;
			float stored [ 3 ] = { };
			float wanted [ 3 ] = { };

			for ( int32_t c = 0; c < 3; c++ )
				stored [ c ] = static_cast < float > ( plain [ at + c ] ) / 255.0f;

			graphics::vision_apply ( filter, stored, wanted );

			for ( int32_t c = 0; c < 3; c++ )
				below = stock::max ( below, stock::abs ( static_cast < int32_t > ( pixels [ at + c ] ) - static_cast < int32_t > ( stock::round ( wanted [ c ] * 255.0f ) ) ) );

		}

		report.same ( above, 0, "what lies outside the filtered part stays the same to the last bit" );
		report.expect ( below <= 1, stock::writer ( ).add ( "inside it every color is the one worked out by hand, off by " ).number ( below ).add ( " of 255 at most" ).take ( ).get ( ) );

	}

}

void tests::vision_filters_one_part_of_the_picture ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	vision_look ( report, on );
	gpu::device_close ( on );

}

void tests::vision_filters_match_on_the_graphics_card ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "vision_filters_match_on_the_graphics_card", report, session ) )
		return;

	vision_look ( report, session.device );
	gpu_end ( session );

}

void tests::vision_tests ( suite& into ) {

	into.add ( "vision_filters_keep_grays_and_part_confused_colors", vision_filters_keep_grays_and_part_confused_colors );
	into.add ( "vision_filters_one_part_of_the_picture", vision_filters_one_part_of_the_picture );
	into.add ( "vision_filters_match_on_the_graphics_card", vision_filters_match_on_the_graphics_card );

}