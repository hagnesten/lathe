#include "tests/bumpy_tests/bumpy_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "image/tga/tga.h"
#include "image/transfer/transfer.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::bumpy_write ( materials_case& one, const char* tiling ) {

	return materials_write ( one, "pane.material", stock::writer ( ).add ( "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 0.3\nbumps \"bumps.tga\"\ntiling " ).add ( tiling ).add ( "\n" ).get ( ) );

}

double tests::bumpy_block ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < BUMPY_TEST_BLOCK * BUMPY_TEST_BLOCK; i++ )
		sum += image::srgb_to_linear ( pixels [ ( ( y * BUMPY_TEST_BLOCK + i / BUMPY_TEST_BLOCK ) * MATERIALS_TEST_SIZE + x * BUMPY_TEST_BLOCK + i % BUMPY_TEST_BLOCK ) * 4 ] / 255.0 );

	return sum / ( BUMPY_TEST_BLOCK * BUMPY_TEST_BLOCK );

}

bool tests::bumpy_picture ( materials_case& one, uint64_t seed, float steep ) {

	image::picture made;
	stock::list < uint8_t > file;
	stock::random_state from = stock::random_seeded ( seed );

	made.create ( BUMPY_TEST_TEXELS, BUMPY_TEST_TEXELS, image::layout::RGBA8 );

	for ( int32_t i = 0; i < BUMPY_TEST_TEXELS * BUMPY_TEST_TEXELS; i++ ) {

		stock::vector3 n = { 0.0f, 0.0f, 1.0f };
		uint8_t* to = made.row ( i / BUMPY_TEST_TEXELS ) + i % BUMPY_TEST_TEXELS * 4;

		for ( int32_t k = 0; k < 4; k++ ) {

			n.x += stock::random_between ( from, -steep, steep );
			n.y += stock::random_between ( from, -steep, steep );

		}

		n = stock::normalize ( n );
		to [ 0 ] = static_cast < uint8_t > ( ( n.x * 0.5f + 0.5f ) * 255.0f + 0.5f );
		to [ 1 ] = static_cast < uint8_t > ( ( n.y * 0.5f + 0.5f ) * 255.0f + 0.5f );
		to [ 2 ] = static_cast < uint8_t > ( ( n.z * 0.5f + 0.5f ) * 255.0f + 0.5f );
		to [ 3 ] = 255;

	}

	return image::tga_write ( made, file ) && os::file_replace ( stock::path_join ( one.root, "bumps.tga" ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

}

bool tests::bumpy_draw ( check& report, uint64_t seed, float steep, const char* tiling, double* rings ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one );

	if ( drawn ) {

		one.light.output = MESH_OUTPUT_LIT;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.sun_color [ c ] = 0.6f;

		graphics::mesh_item pane = materials_pane ( "pane.material", 2.0f, 0.0f );

		pane.metal = 1.0f;
		pane.rough = 1.0f;
		one.items.push ( pane );
		drawn = bumpy_picture ( one, seed, steep ) && bumpy_write ( one, tiling ) && materials_draw ( report, on, one, pixels );

	}

	for ( int32_t r = 0; drawn && r < BUMPY_TEST_RINGS; r++ )
		rings [ r ] = ( bumpy_block ( pixels, 4 + r, 4 ) + bumpy_block ( pixels, 3 - r, 3 ) + bumpy_block ( pixels, 3, 4 + r ) + bumpy_block ( pixels, 4, 3 - r ) ) * 0.25;

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	return report.expect ( drawn, "a dark pane with bumps is drawn" );

}

void tests::bumpy_shine_stays_the_same_far_away ( check& report ) {

	double near [ BUMPY_TEST_RINGS ] = { };
	double far [ BUMPY_TEST_RINGS ] = { };

	for ( uint64_t seed = 1; seed <= BUMPY_TEST_PICTURES; seed++ ) {

		double one [ BUMPY_TEST_RINGS ];

		if ( !bumpy_draw ( report, seed, 0.13f, "1 1", one ) )
			return;

		for ( int32_t r = 0; r < BUMPY_TEST_RINGS; r++ )
			near [ r ] += one [ r ] / BUMPY_TEST_PICTURES;

	}

	if ( bumpy_draw ( report, 1, 0.13f, "64 64", far ) )
		for ( int32_t r = 0; r < BUMPY_TEST_RINGS; r++ )
			report.expect ( stock::abs ( far [ r ] - near [ r ] ) < near [ 0 ] * 0.12, stock::writer ( ).add ( "ring " ).number ( r ).add ( " of a bumpy pane's shine gives back " ).fixed ( near [ r ], 4 ).add ( " near, texel by texel, and " ).fixed ( far [ r ], 4 ).add ( " where a pixel holds a whole picture" ).get ( ) );

}

void tests::bumpy_smooth_pictures_stay_as_sharp ( check& report ) {

	double near [ BUMPY_TEST_RINGS ];
	double far [ BUMPY_TEST_RINGS ];

	if ( bumpy_draw ( report, 1, 0.0f, "1 1", near ) && bumpy_draw ( report, 1, 0.0f, "64 64", far ) )
		for ( int32_t r = 0; r < BUMPY_TEST_RINGS; r++ )
			report.expect ( near [ 0 ] > 0.02 && stock::abs ( far [ r ] - near [ r ] ) < near [ 0 ] * 0.01, stock::writer ( ).add ( "ring " ).number ( r ).add ( " of a flat pane's shine gives back " ).fixed ( near [ r ], 4 ).add ( " near and " ).fixed ( far [ r ], 4 ).add ( " far" ).get ( ) );

}

void tests::bumpy_tests ( suite& into ) {

	into.add ( "bumpy_shine_stays_the_same_far_away", bumpy_shine_stays_the_same_far_away );
	into.add ( "bumpy_smooth_pictures_stay_as_sharp", bumpy_smooth_pictures_stay_as_sharp );

}