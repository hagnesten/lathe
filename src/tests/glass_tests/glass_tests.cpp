#include "tests/glass_tests/glass_tests.h"
#include "gpu/formats/formats.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::glass_scene ( materials_case& one ) {

	one.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	one.items.push ( materials_pane ( "red.material", 6.0f, -3.0f ) );
	one.items.push ( materials_pane ( "green.material", 2.0f, -2.98f ) );
	one.items.push ( materials_pane ( "glass.material", 4.0f, 0.0f ) );

}

void tests::glass_bends_what_is_behind ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "red.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 0 0 1\n" ) && materials_write ( one, "green.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0 1 0 1\n" ) && materials_write ( one, "glass.material", "lathe material 1\nrough 0\nglass 1\nbend 1\nthick 3\n" ) && materials_write ( one, "strong.material", "lathe material 1\nfrom \"glass.material\"\nbend 3\n" ) && materials_write ( one, "tinted.material", "lathe material 1\nfrom \"glass.material\"\ncolor 1 0.5 1 1\n" ) && materials_write ( one, "frosted.material", "lathe material 1\nfrom \"glass.material\"\nrough 0.5\n" );
	int32_t once = static_cast < int32_t > ( gpu::format_srgb_encode ( 0.96f ) * 255.0f + 0.5f );
	int32_t twice = static_cast < int32_t > ( gpu::format_srgb_encode ( 0.96f * 0.96f * 0.2140411f ) * 255.0f + 0.5f );

	glass_scene ( one );

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "glass that bends nothing shows the green square to 16 pixels from the middle and red beyond, less the 4 of 100 it mirrors:" );
		materials_say_a_pixel ( pixels, 44, said );
		materials_say_a_pixel ( pixels, 51, said );
		report.expect ( materials_near ( pixels, 44, 0, once, 0, 2 ) && materials_near ( pixels, 51, once, 0, 0, 2 ), said.get ( ) );

	}

	one.items [ 2 ].material = stock::name ( "strong.material" );

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "bent three times, what lies 12.9 pixels from the middle shows at 19.5 and what lies 20.1 at 30.5:" );
		materials_say_a_pixel ( pixels, 51, said );
		materials_say_a_pixel ( pixels, 62, said );
		report.expect ( materials_near ( pixels, 51, 0, once, 0, 3 ) && materials_near ( pixels, 62, once, 0, 0, 3 ), said.get ( ) );

	}

	one.items.push ( materials_pane ( "tinted.material", 4.0f, 0.5f ) );

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		stock::writer said;

		said.add ( "a tinted pane in front shows the bent light of the one behind it, worked out as 0 " ).number ( twice ).add ( " 0:" );
		materials_say_a_pixel ( pixels, 51, said );
		report.expect ( materials_near ( pixels, 51, 0, twice, 0, 3 ), said.get ( ) );

	}

	one.items.resize ( 3 );
	one.items [ 2 ].material = stock::name ( "frosted.material" );

	if ( written && materials_draw ( report, on, one, pixels ) ) {

		const uint8_t* at = pixels.data ( ) + ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 48 ) * 4;
		stock::writer said;

		said.add ( "frosted glass mixes both colors where they meet:" );
		materials_say_a_pixel ( pixels, 48, said );
		report.expect ( at [ 0 ] > 100 && at [ 1 ] > 100, said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::glass_matches_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "red.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 0 0 1\n" ) && materials_write ( one, "green.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0 1 0 1\n" ) && materials_write ( one, "glass.material", "lathe material 1\ncolor 0.8 0.9 1 1\nrough 0.3\nglass 0.9\nthick 0.5\n" );

	glass_scene ( one );
	one.items [ 2 ] = materials_pane ( "glass.material", 1.6f, 0.0f );
	one.items [ 2 ].shape = graphics::solid::SPHERE;
	one.items [ 2 ].model [ 10 ] = 1.6f;

	gpu::device on = reference_device_open ( report );
	bool drawn = written && gpu::device_valid ( on ) && materials_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "glass_matches_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = materials_draw ( report, session.device, one, pixels );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "a frosted ball of glass looks the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::glass_tests ( suite& into ) {

	into.add ( "glass_bends_what_is_behind", glass_bends_what_is_behind );
	into.add ( "glass_matches_on_the_graphics_card", glass_matches_on_the_graphics_card );

}