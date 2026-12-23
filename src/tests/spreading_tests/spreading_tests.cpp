#include "tests/spreading_tests/spreading_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

float tests::spreading_light ( const stock::list < uint8_t >& pixels, int32_t x, int32_t channel ) {

	return gpu::format_srgb_decode ( static_cast < float > ( pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4 + channel ] ) / 255.0f );

}

float tests::spreading_share ( float pixels, float deviation ) {

	float before = 0.0f;
	float whole = 0.0f;

	for ( int32_t i = -4000; i <= 4000; i++ ) {

		float at = static_cast < float > ( i ) * 0.001f;
		float weight = stock::exp ( -0.5f * at * at );

		whole += weight;
		before += at * deviation < pixels ? weight : 0.0f;

	}

	return before / whole;

}

bool tests::spreading_begin ( check& report, spreading_case& one, const char* words ) {

	const uint8_t open [ 4 ] = { 255, 255, 255, 255 };
	const uint8_t shut [ 4 ] = { 0, 0, 0, 255 };

	if ( !materials_begin ( report, one.scene ) )
		return false;

	one.scene.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.scene.light.sun_color [ c ] = 0.0f;
		one.scene.light.ambient [ c ] = 0.8f;

	}

	return report.expect ( materials_write ( one.scene, "one.material", words ) && materials_picture ( one.scene, "half.tga", "bbaa", open, shut ) && materials_picture ( one.scene, "shut.tga", "bbbb", open, shut ), "the soft material and its pictures are written" );

}

bool tests::spreading_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	spreading_case& one = *static_cast < spreading_case* > ( given );
	bool drawn = materials_fill ( paint, list, &one.scene );

	if ( drawn )
		one.wide = paint.targets [ paint.scenes [ 0 ].target ].spread.width;

	return drawn;

}

bool tests::spreading_draw ( check& report, gpu::device on, spreading_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;

	one.scene.frame = 0;

	bool drawn = graphics::offscreen_draw ( on, MATERIALS_TEST_SIZE, MATERIALS_TEST_SIZE, nullptr, spreading_fill, &one, pixels, why, 2 );

	return report.expect ( drawn && pixels.count ( ) == MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE * 4, why.empty ( ) ? "the soft thing is drawn" : why.get ( ) );

}

void tests::spreading_softens_an_edge_of_light ( check& report ) {

	spreading_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && spreading_begin ( report, one, "lathe material 1\nrough 1\nshade \"half.tga\"\ntiling 16 1\noffset -7.5 0\nedges clamp\nsoft 1 0.735357 0 1\nsoft_spread 0.125\n" ) ) {

		one.scene.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );

		if ( spreading_draw ( report, on, one, pixels ) ) {

			float full = spreading_light ( pixels, 60, 0 );
			float worst [ 3 ] = { };

			for ( int32_t x = 2; x < 62; x++ ) {

				float away = static_cast < float > ( x ) + 0.5f - MATERIALS_TEST_SIZE / 2;
				float sharp = away > 0.0f ? 1.0f : 0.0f;
				float wide = spreading_share ( away, 4.0f );
				const float wanted [ 3 ] = { wide, ( sharp + wide ) * 0.5f, sharp };

				for ( int32_t c = 0; c < 3; c++ )
					worst [ c ] = stock::max ( worst [ c ], stock::abs ( spreading_light ( pixels, x, c ) / full - wanted [ c ] ) );

			}

			stock::writer said;

			said.add ( "light spreads 4 pixels in red, half of it in green and none in blue, off by at most " ).fixed ( worst [ 0 ], 3 ).letter ( ' ' ).fixed ( worst [ 1 ], 3 ).letter ( ' ' ).fixed ( worst [ 2 ], 3 );
			report.expect ( full > 0.3f && worst [ 0 ] < 0.03f && worst [ 1 ] < 0.03f && worst [ 2 ] < 0.03f, said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.scene.root );

}

void tests::spreading_stays_on_its_own_body ( check& report ) {

	spreading_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && spreading_begin ( report, one, "lathe material 1\nrough 1\nsoft 1 1 1 1\nsoft_spread 0.125\n" ) && report.expect ( materials_write ( one.scene, "dark.material", "lathe material 1\nfrom \"one.material\"\nshade \"shut.tga\"\n" ), "the dark one is written" ) ) {

		one.scene.items.push ( materials_pane ( "dark.material", 4.0f, -1.0f ) );
		one.scene.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );

		if ( spreading_draw ( report, on, one, pixels ) ) {

			int32_t brightest = 0;
			int32_t least = 255;
			int32_t most = 0;

			for ( int32_t x = 0; x < MATERIALS_TEST_SIZE; x++ ) {

				int32_t shown = pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + x ) * 4 ];

				if ( x < 15 || x > 48 )
					brightest = stock::max ( brightest, shown );

				if ( x > 16 && x < 47 ) {

					least = stock::min ( least, shown );
					most = stock::max ( most, shown );

				}

			}

			report.expect ( brightest <= 1 && most > 150 && most - least <= 1, stock::writer ( ).add ( "a dark wall a meter behind a lit pane shows " ).number ( brightest ).add ( " of 255, and the pane stays even from " ).number ( least ).add ( " to " ).number ( most ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.scene.root );

}

void tests::spreading_costs_nothing_unused ( check& report ) {

	const char* words [ 3 ] = { "lathe material 1\nsoft 1 1 1 1\nsoft_spread 0.1\n", "lathe material 1\nsoft 1 1 1 1\n", "lathe material 1\nsoft 1 1 1 1\nsoft_spread 0.1\nblend see_through\n" };
	gpu::device on = reference_device_open ( report );

	for ( int32_t i = 0; gpu::device_valid ( on ) && i < 3; i++ ) {

		spreading_case one;
		stock::list < uint8_t > pixels;

		if ( spreading_begin ( report, one, words [ i ] ) ) {

			one.scene.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );

			if ( spreading_draw ( report, on, one, pixels ) )
				report.same ( one.wide, i == 0 ? MATERIALS_TEST_SIZE : 0, i == 0 ? "a solid material that spreads light keeps pictures of it" : "one that does not keeps none" );

		}

		os::folder_remove_tree ( one.scene.root );

	}

	gpu::device_close ( on );

}

void tests::spreading_matches_on_the_graphics_card ( check& report ) {

	spreading_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && spreading_begin ( report, one, "lathe material 1\ncolor 0.9 0.7 0.6 1\nrough 0.4\nsoft 0.8 0.3 0.2 1\nsoft_spread 0.1\n" );

	if ( drawn ) {

		one.scene.light.sun [ 0 ] = -0.8f;
		one.scene.light.sun [ 1 ] = -0.6f;
		one.scene.light.sun [ 2 ] = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.scene.light.sun_color [ c ] = 0.8f;
			one.scene.light.ambient [ c ] = 0.05f;

		}

		one.scene.items.push ( materials_pane ( "one.material", 1.6f, 0.0f ) );
		one.scene.items [ 0 ].shape = graphics::solid::SPHERE;
		one.scene.items [ 0 ].model [ 10 ] = 1.6f;
		drawn = spreading_draw ( report, on, one, plain );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "spreading_matches_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = spreading_draw ( report, session.device, one, pixels );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "light spreads over a ball the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.scene.root );

}

void tests::spreading_tests ( suite& into ) {

	into.add ( "spreading_softens_an_edge_of_light", spreading_softens_an_edge_of_light );
	into.add ( "spreading_stays_on_its_own_body", spreading_stays_on_its_own_body );
	into.add ( "spreading_costs_nothing_unused", spreading_costs_nothing_unused );
	into.add ( "spreading_matches_on_the_graphics_card", spreading_matches_on_the_graphics_card );

}