#include "tests/graining_tests/graining_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/graining/graining.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::graining_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "gray.material", 8.0f, 0.0f ) );
	one.grain = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	return report.expect ( materials_write ( one, "gray.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0.5 0.5 0.5 1\nglow_strength 1\n" ), "a gray wall is written" );

}

void tests::graining_measure ( const stock::list < uint8_t >& pixels, double& mean, double& deviation, double& beside ) {

	const int32_t count = MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE;
	double sum = 0.0;
	double squares = 0.0;
	double pairs = 0.0;

	for ( int32_t i = 0; i < count; i++ )
		sum += pixels [ i * 4 ];

	mean = sum / count;

	for ( int32_t i = 0; i < count; i++ ) {

		double off = pixels [ i * 4 ] - mean;

		squares += off * off;
		pairs += off * ( pixels [ ( i % MATERIALS_TEST_SIZE == 0 ? i : i - 1 ) * 4 ] - mean );

	}

	deviation = stock::sqrt ( squares / count );
	beside = squares > 0.0 ? pairs / squares : 0.0;

}

void tests::graining_lies_over_the_middle_tones ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && graining_begin ( report, one ) && materials_draw ( report, on, one, pixels ) ) {

		double mean = 0.0;
		double deviation = 0.0;
		double fine = 0.0;
		double coarse = 0.0;

		graining_measure ( pixels, mean, deviation, fine );
		report.expect ( stock::abs ( mean - 127.5 ) < 1.5, stock::writer ( ).add ( "full grain leaves a gray wall as bright on average: " ).fixed ( mean, 2 ).get ( ) );
		report.expect ( stock::abs ( deviation - 20.4 ) < 1.0, stock::writer ( ).add ( "and moves its pixels by 8% of white, 20.4 of 255: " ).fixed ( deviation, 2 ).get ( ) );
		one.grain_size = 68.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			graining_measure ( pixels, mean, deviation, coarse );

		report.expect ( coarse > 0.85 && coarse > fine + 0.2, stock::writer ( ).add ( "specks four pixels wide join their neighbors: " ).fixed ( coarse, 2 ).add ( " alike against " ).fixed ( fine, 2 ).get ( ) );

		bool whole = true;

		for ( int32_t turn = 0; turn < 2; turn++ ) {

			materials_write ( one, "gray.material", turn == 0 ? "lathe material 1\ncolor 0 0 0 1\nrough 1\n" : "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 2\n" );

			if ( materials_draw ( report, on, one, pixels ) )
				for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
					whole = whole && pixels [ i ] == ( turn == 0 ? 0 : 255 );

		}

		report.expect ( whole, "black and white stay clean" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::graining_changes_24_times_a_second ( check& report ) {

	graphics::post_settings settings;
	float first [ 3 ];
	float same [ 3 ];
	float next [ 3 ];

	settings.grain = 0.5f;
	settings.grain_size = 2.0f;
	graphics::graining_knobs ( settings, 2160, 10.001, first );
	graphics::graining_knobs ( settings, 2160, 10.040, same );
	graphics::graining_knobs ( settings, 2160, 10.042, next );
	report.expect ( first [ 2 ] == 240.0f && same [ 2 ] == 240.0f && next [ 2 ] == 241.0f, "the grain is new 24 times a second, however fast frames come" );
	report.expect ( first [ 1 ] == 0.25f && first [ 0 ] == 0.04f, "a speck 2 wide covers 4 pixels of a picture 2160 high" );

}

void tests::graining_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && graining_begin ( report, one );

	one.grain_size = 40.0f;
	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ] );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "graining_matches_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		int32_t off = drawn ? materials_apart ( pixels [ 0 ], pixels [ 1 ] ) : 255;

		report.expect ( off <= 1, stock::writer ( ).add ( "grain on the graphics card is within 1 of 255 of the processor's, found " ).number ( off ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::graining_tests ( suite& into ) {

	into.add ( "graining_lies_over_the_middle_tones", graining_lies_over_the_middle_tones );
	into.add ( "graining_changes_24_times_a_second", graining_changes_24_times_a_second );
	into.add ( "graining_matches_on_the_graphics_card", graining_matches_on_the_graphics_card );

}