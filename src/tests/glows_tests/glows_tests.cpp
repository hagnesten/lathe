#include "tests/glows_tests/glows_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "image/tga/tga.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::glows_begin ( check& report, lens_case& one ) {

	image::picture shape;
	stock::list < uint8_t > file;

	shape.create ( 16, 16, image::layout::RGBA8 );

	for ( int32_t i = 0; i < 256; i++ ) {

		uint8_t* texel = shape.row ( i / 16 ) + i % 16 * 4;

		texel [ 0 ] = i % 16 < 8 ? 255 : 0;
		texel [ 1 ] = i % 16 < 8 ? 0 : 255;
		texel [ 2 ] = 0;
		texel [ 3 ] = 255;

	}

	one.light = 0.0f;
	one.post.exposure = -1.0f;
	one.post.bloom_threshold = 0.0f;
	one.post.bloom_shape = stock::name ( "shape.tga" );

	return report.expect ( image::tga_write ( shape, file ) && os::folder_temp_make ( "lathe-glows", one.root ) == os::file_error::NONE && os::file_replace ( stock::path_join ( one.root, "shape.tga" ), file.data ( ), file.count ( ) ) == os::file_error::NONE, "a shape, red on its left and green on its right, is written" );

}

void tests::glows_measure ( check& report, gpu::device on, lens_case& one, stock::list < uint8_t >& pixels ) {

	double light = 0.0;
	int32_t row = one.size / 2 * one.size;

	one.post.bloom = 0.0f;

	if ( !lens_draw ( report, on, one, pixels ) )
		return;

	for ( int32_t i = 0; i < one.size * one.size; i++ )
		light += static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( pixels [ i * 4 ] ) / 255.0f ) );

	one.post.bloom = GLOWS_TEST_BLOOM;

	if ( !lens_draw ( report, on, one, pixels ) )
		return;

	double area = static_cast < double > ( one.size ) * static_cast < double > ( one.size );
	int32_t wanted = static_cast < int32_t > ( gpu::format_srgb_encode ( static_cast < float > ( light * static_cast < double > ( GLOWS_TEST_BLOOM ) / ( area * 0.4639 ) ) ) * 255.0f + 0.5f );
	const uint8_t* left = pixels.data ( ) + ( row + one.size / 4 ) * 4;
	const uint8_t* right = pixels.data ( ) + ( row + one.size * 3 / 4 ) * 4;

	report.expect ( stock::abs ( left [ 0 ] - wanted ) <= 3 && stock::abs ( right [ 1 ] - wanted ) <= 3, stock::writer ( ).add ( "a small light spreads evenly over a shape as wide as the picture, " ).number ( wanted ).add ( ": " ).number ( left [ 0 ] ).add ( " on the left and " ).number ( right [ 1 ] ).add ( " on the right" ).get ( ) );
	report.expect ( left [ 1 ] <= 2 && left [ 2 ] <= 2 && right [ 0 ] <= 2 && right [ 2 ] <= 2, "red only on its left and green only on its right" );

}

void tests::glows_take_the_shape_of_a_picture ( check& report ) {

	lens_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && glows_begin ( report, one ) ) {

		glows_measure ( report, on, one, pixels );
		one.post.bloom_shape_size = 0.5f;

		if ( lens_draw ( report, on, one, pixels ) ) {

			const uint8_t* row = pixels.data ( ) + one.size / 2 * one.size * 4;

			report.expect ( row [ 20 * 4 ] > 100 && row [ 12 * 4 ] <= 2 && row [ 44 * 4 + 1 ] > 100 && row [ 52 * 4 + 1 ] <= 2, "at half the height it ends 16 pixels from the light" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::glows_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	lens_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && glows_begin ( report, one );

	one.post.bloom = GLOWS_TEST_BLOOM;
	drawn = drawn && lens_draw ( report, on, one, pixels [ 0 ] );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "glows_match_on_the_graphics_card", report, session ) ) {

		int32_t worst = 0;

		if ( lens_draw ( report, session.device, one, pixels [ 1 ] ) )
			for ( int32_t i = 0; i < pixels [ 0 ].count ( ); i++ )
				worst = stock::max ( worst, stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) );

		report.expect ( !pixels [ 1 ].empty ( ) && worst <= 2, stock::writer ( ).add ( "the graphics card gives the same glow, the worst " ).number ( worst ).add ( " apart" ).get ( ) );
		one.size = 256;
		glows_measure ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::glows_tests ( suite& into ) {

	into.add ( "glows_take_the_shape_of_a_picture", glows_take_the_shape_of_a_picture );
	into.add ( "glows_match_on_the_graphics_card", glows_match_on_the_graphics_card );

}