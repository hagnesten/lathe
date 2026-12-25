#include "tests/traced_tests/traced_tests.h"
#include "tests/creases_tests/creases_tests.h"
#include "tests/framing_tests/framing_tests.h"
#include "play/solids/solids.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "image/transfer/transfer.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::traced_begin ( check& report, materials_case& one ) {

	if ( !creases_begin ( report, one ) )
		return false;

	one.items [ 0 ].metal = 1.0f;
	one.items [ 0 ].rough = 1.0f;
	one.items.push ( materials_pane ( "sign.material", 1.2f, 4.0f ) );
	one.mirror.strength = 1.0f;
	one.mirror.reach = 8.0f;
	one.mirror.rays = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.0f;

	return report.expect ( traced_floor ( one, "0.0" ) && materials_write ( one, "sign.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\nglow 0.5 0.1 0.0 1.0\nglow_strength 1.0\n" ), "a mirror and a glowing sign behind the camera are written" );

}

bool tests::traced_floor ( const materials_case& one, const char* rough ) {

	return materials_write ( one, "ground.material", stock::writer ( ).add ( "lathe material 1\nmetal 1.0\nrough " ).add ( rough ).letter ( '\n' ).get ( ) );

}

const uint8_t* tests::traced_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels.data ( ) + ( y * MATERIALS_TEST_SIZE + x ) * 4;

}

double tests::traced_light ( const stock::list < uint8_t >& pixels ) {

	double sum = 0.0;

	for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
		sum += image::srgb_to_linear ( static_cast < double > ( pixels [ i ] ) / 255.0 );

	return sum;

}

void tests::traced_mirrors_show_what_is_behind_the_camera ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && materials_draw ( report, on, one, pixels, 1 ) ) {

		const uint8_t* seen = traced_at ( pixels, middle, middle );
		int32_t wide = 0;

		for ( int32_t x = 0; x < MATERIALS_TEST_SIZE; x++ )
			wide += traced_at ( pixels, x, middle ) [ 0 ] > 64 ? 1 : 0;

		report.expect ( stock::abs ( seen [ 0 ] - 128 ) <= 8 && stock::abs ( seen [ 1 ] - 26 ) <= 8 && seen [ 2 ] <= 4, stock::writer ( ).add ( "a sign that glows 128 26 0 behind the camera shows in the floor as " ).number ( seen [ 0 ] ).letter ( ' ' ).number ( seen [ 1 ] ).letter ( ' ' ).number ( seen [ 2 ] ).get ( ) );
		report.expect ( stock::abs ( wide - 16 ) <= 2, stock::writer ( ).add ( "1.2 m of it, 4 m above a floor seen from 3 m, take 3 / 7 of that on the floor, 16 pixels: " ).number ( wide ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_keep_to_their_limits ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) ) {

		one.mirror.rays = 0.5f;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( stock::abs ( traced_at ( pixels, middle, middle ) [ 0 ] - 128 ) <= 8 && traced_at ( pixels, middle + 14, middle ) [ 0 ] < 16, "rays from every other pixel find the sign too" );

		one.mirror.rays_reach = 0.25f;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( traced_at ( pixels, middle, middle ) [ 0 ] < 16, "a sign beyond the reach is left out" );

		one.mirror.rays_reach = 300.0f;
		one.mirror.rays = 0.0f;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( traced_at ( pixels, middle, middle ) [ 0 ] < 16, "without rays nothing behind the camera shows" );

		one.mirror.rays = 1.0f;
		one.mirror.rays_rough = 0.2f;

		if ( traced_floor ( one, "0.3" ) && materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( traced_at ( pixels, middle, middle ) [ 0 ] < 16, "a floor rougher than the limit sends none" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_follow_layers ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) ) {

		const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		world::world game;

		world::world_start ( game );
		framing_put ( game, materials_kept ( game, "sign.material", 4.0f, white ), FRAMING_TEST_LAYER );
		play::solids_gather ( game, one.kept );
		one.items.pop ( );
		one.light.sees = ~( 1u << FRAMING_TEST_LAYER );

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( traced_at ( pixels, middle, middle ) [ 0 ] < 16, "a camera that leaves the sign's layer out does not see it in the floor" );

		one.light.sees = BATCH_LAYERS_ALL;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( stock::abs ( traced_at ( pixels, middle, middle ) [ 0 ] - 128 ) <= 8, "one that sees the layer does" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_shade_what_they_show ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && materials_write ( one, "sign.shade", "surface paint ( surface given, surface_place at ) {\n\tsurface made = given;\n\tmade.color = float4 ( 0.0, 0.0, 0.0, 1.0 );\n\tmade.glow = float3 ( 0.0, 1.0, 0.0 );\n\treturn made;\n}\n" ) && materials_write ( one, "sign.material", "lathe material 1\nrough 1.0\ncode \"sign.shade\"\n" ) && materials_draw ( report, on, one, pixels, 1 ) ) {

		const uint8_t* seen = traced_at ( pixels, middle, middle );

		report.expect ( seen [ 0 ] <= 8 && seen [ 1 ] >= 247 && seen [ 2 ] <= 8, stock::writer ( ).add ( "a sign painted green by code shows as " ).number ( seen [ 0 ] ).letter ( ' ' ).number ( seen [ 1 ] ).letter ( ' ' ).number ( seen [ 2 ] ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_spread_on_rough_floors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > sharp;
	stock::list < uint8_t > soft;
	stock::list < uint8_t > next;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && materials_draw ( report, on, one, sharp, 1 ) && traced_floor ( one, "0.3" ) && materials_draw ( report, on, one, soft, 24 ) && materials_draw ( report, on, one, next, 25 ) ) {

		double share = traced_light ( soft ) / traced_light ( sharp );
		int32_t moved = 0;

		for ( int32_t i = 0; i < soft.count ( ); i += 4 )
			moved = stock::max ( moved, stock::abs ( soft [ i ] - next [ i ] ) );

		report.expect ( stock::abs ( share - 0.944 ) < 0.07, stock::writer ( ).add ( "a rough floor spreads the sign's light and keeps " ).fixed ( share, 3 ).add ( " of it on the picture, where 0.944 should fall" ).get ( ) );

		for ( int32_t i = 0; i < 4; i++ ) {

			const double expected [ 4 ] = { 0.455, 0.35, 0.16, 0.058 };
			double red = 0.0;

			for ( int32_t s = 0; s < 4; s++ )
				red += image::srgb_to_linear ( traced_at ( soft, middle + ( s % 2 ? i * 6 : -1 - i * 6 ), middle - s / 2 ) [ 0 ] / 255.0 ) / image::srgb_to_linear ( 128.0 / 255.0 ) / 4.0;

			report.expect ( stock::abs ( red - expected [ i ] ) < 0.05, stock::writer ( ).number ( i * 6 ).add ( " pixels from its middle the floor shows " ).fixed ( red, 3 ).add ( " of the sign, where " ).fixed ( expected [ i ], 3 ).add ( " should fall" ).get ( ) );

		}

		report.expect ( moved <= 12, stock::writer ( ).add ( "from one frame to the next no pixel changes by more than " ).number ( moved ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_show_closed_rooms_dark ( check& report ) {

	const float wide [ 3 ] = { 0.6f, 8.0f, 24.0f };
	const double open [ 3 ] = { 0.993, 0.446, 0.083 };
	const int32_t across = MATERIALS_TEST_SIZE / 2;
	materials_case one;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( materials_write ( one, "sign.material", "lathe material 1\ncolor 0.5 0.5 0.5 1.0\nrough 1.0\n" ), "a gray sign is written" );
	double whole = 0.0;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.8f;

	one.size = across;
	one.spill.strength = 0.001f;
	one.spill.rays = 1.0f;

	if ( fine )
		one.items [ 1 ] = materials_pane ( "sign.material", 2.4f, 4.0f );

	for ( int32_t k = 0; fine && k < 3; k++ ) {

		double apart = 0.0;
		double sum = 0.0;

		one.items [ 0 ].model [ 0 ] = wide [ k ];
		one.items [ 0 ].model [ 5 ] = wide [ k ];
		fine = traced_middle ( report, on, one, 20, sum, apart );
		whole = k == 0 ? sum / open [ 0 ] : whole;

		if ( fine )
			report.expect ( whole > 0.05 && stock::abs ( sum / whole - open [ k ] ) < 0.03 && apart / whole < 0.12, stock::writer ( ).add ( "a sign over a mirror " ).fixed ( wide [ k ], 1 ).add ( " m wide shows in it with " ).fixed ( sum / whole, 3 ).add ( " of the sky's light, where " ).fixed ( open [ k ], 3 ).add ( " reaches it, and its pixels differ by " ).fixed ( apart / whole, 3 ).get ( ) );

	}

	double usual = 0.0;
	double apart = 0.0;

	one.spill.strength = 0.0f;
	fine = fine && traced_middle ( report, on, one, 2, usual, apart );
	report.expect ( fine && stock::abs ( usual / whole - 1.0 ) < 0.03, stock::writer ( ).add ( "without a spill_3d the sky lights it as it does everything else, with " ).fixed ( usual / stock::max ( whole, 0.0001 ), 3 ).get ( ) );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

bool tests::traced_middle ( check& report, gpu::device on, materials_case& one, int32_t frames, double& sum, double& apart ) {

	stock::list < uint8_t > pixels;
	double least = 1000.0;
	double most = 0.0;

	sum = 0.0;

	if ( !materials_draw ( report, on, one, pixels, frames ) )
		return false;

	for ( int32_t i = 0; i < 36; i++ ) {

		double seen = image::srgb_to_linear ( pixels [ ( ( one.size / 2 - 3 + i / 6 ) * one.size + one.size / 2 - 3 + i % 6 ) * 4 ] / 255.0 );

		sum += seen / 36.0;
		least = stock::min ( least, seen );
		most = stock::max ( most, seen );

	}

	apart = most - least;

	return true;

}

bool tests::traced_thrown_scene ( check& report, materials_case& one ) {

	if ( !traced_begin ( report, one ) || !report.expect ( materials_write ( one, "sign.material", "lathe material 1\nrough 1.0\n" ), "a sign is written" ) )
		return false;

	one.size = MATERIALS_TEST_SIZE / 2;
	one.spill.strength = 1.0f;
	one.spill.rays = 1.0f;
	one.items [ 0 ].model [ 0 ] = 0.6f;
	one.items [ 0 ].model [ 5 ] = 0.6f;
	one.items [ 1 ] = materials_pane ( "sign.material", 2.4f, 4.0f );
	one.items.push ( materials_pane ( "", 8.0f, -0.02f ) );
	one.items [ 2 ].rough = 1.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.items [ 1 ].color [ c ] = 0.5f;

	return true;

}

void tests::traced_thrown_by ( materials_case& one, bool sunlit ) {

	const float sun [ 3 ] = { -0.83205f, 0.0f, -0.5547f };

	for ( int32_t c = 0; c < 3; c++ ) {

		one.items [ 2 ].color [ c ] = sunlit ? 0.5f : 0.0f;
		one.items [ 2 ].glow [ c ] = sunlit ? 0.0f : 0.5f;
		one.light.sun [ c ] = sun [ c ];
		one.light.sun_color [ c ] = sunlit ? 1.8028f : 0.0f;

	}

}

void tests::traced_mirrors_show_thrown_light ( check& report ) {

	const char* from [ 2 ] = { "glows", "lies in the sun" };
	const double expected = ( 0.5 * 0.96 + 0.04 ) * 0.5 * 0.547;
	materials_case one;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && traced_thrown_scene ( report, one );

	for ( int32_t k = 0; fine && k < 2; k++ ) {

		double apart = 0.0;
		double sum = 0.0;

		traced_thrown_by ( one, k == 1 );
		fine = traced_middle ( report, on, one, 20, sum, apart );

		if ( fine )
			report.expect ( stock::abs ( sum / expected - 1.0 ) < 0.1 && apart / expected < 0.2, stock::writer ( ).add ( "a sign over ground that " ).add ( from [ k ] ).add ( " shows in a mirror with " ).fixed ( sum, 3 ).add ( ", where " ).fixed ( expected, 3 ).add ( " is thrown at it, and its pixels differ by " ).fixed ( apart / expected, 3 ).add ( " of that" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_leave_no_trail ( check& report ) {

	const char* roughs [ 3 ] = { "0.0", "0.05", "0.3" };
	const int32_t frames = 25;
	const float step = 0.075f;
	const int32_t middle = MATERIALS_TEST_SIZE / 2;
	materials_case one;
	gpu::device on = reference_device_open ( report );
	bool fine = gpu::device_valid ( on ) && traced_begin ( report, one );

	if ( fine )
		stock::swap ( one.items [ 0 ], one.items [ 1 ] );

	for ( int32_t k = 0; fine && k < 3; k++ ) {

		stock::list < uint8_t > moved;
		stock::list < uint8_t > still;
		double behind = 0.0;
		double worst = 0.0;

		one.slide = step;
		one.items [ 0 ].model [ 12 ] = -0.9f;
		fine = traced_floor ( one, roughs [ k ] ) && materials_draw ( report, on, one, moved, frames );
		one.slide = 0.0f;
		fine = fine && materials_draw ( report, on, one, still, frames );

		for ( int32_t x = 0; fine && x < MATERIALS_TEST_SIZE; x++ ) {

			double more = 0.0;

			for ( int32_t y = -2; y <= 2; y++ )
				more += ( image::srgb_to_linear ( traced_at ( moved, x, middle + y ) [ 0 ] / 255.0 ) - image::srgb_to_linear ( traced_at ( still, x, middle + y ) [ 0 ] / 255.0 ) ) / image::srgb_to_linear ( 128.0 / 255.0 ) / 5.0;

			if ( x < middle ) {

				behind += stock::max ( more, 0.0 );
				worst = stock::max ( worst, more );

			}

		}

		report.expect ( fine && worst < 0.1, stock::writer ( ).add ( "a sign that crosses a floor of roughness " ).add ( roughs [ k ] ).add ( " a pixel a frame leaves at most " ).fixed ( worst, 3 ).add ( " of its light in the half behind it, " ).fixed ( behind, 3 ).add ( " pixels of it in all" ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && traced_begin ( report, one ) && traced_floor ( one, "0.15" ) && materials_draw ( report, on, one, pixels [ 0 ], 3 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "traced_mirrors_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;
		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], 3 );
		gpu_end ( session );

		for ( int32_t i = 0; traces && drawn && i < pixels [ 0 ].count ( ); i += 4 )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 4 ? 1 : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 100, stock::writer ( ).add ( "traced mirrors are within 4 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::traced_mirrors_light_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && traced_thrown_scene ( report, one );

	if ( drawn )
		traced_thrown_by ( one, true );

	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ], 4 );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "traced_mirrors_light_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;
		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], 4 );
		gpu_end ( session );

		for ( int32_t i = 0; traces && drawn && i < pixels [ 0 ].count ( ); i += 4 )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 4 ? 1 : 0;

		report.expect ( drawn && off <= one.size * one.size / 50, stock::writer ( ).add ( "light thrown at what a mirror shows is within 4 of 255 of the processor's in all but " ).number ( off ).add ( " of " ).number ( one.size * one.size ).add ( " pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::traced_tests ( suite& into ) {

	into.add ( "traced_mirrors_show_what_is_behind_the_camera", traced_mirrors_show_what_is_behind_the_camera );
	into.add ( "traced_mirrors_keep_to_their_limits", traced_mirrors_keep_to_their_limits );
	into.add ( "traced_mirrors_follow_layers", traced_mirrors_follow_layers );
	into.add ( "traced_mirrors_shade_what_they_show", traced_mirrors_shade_what_they_show );
	into.add ( "traced_mirrors_spread_on_rough_floors", traced_mirrors_spread_on_rough_floors );
	into.add ( "traced_mirrors_show_closed_rooms_dark", traced_mirrors_show_closed_rooms_dark );
	into.add ( "traced_mirrors_show_thrown_light", traced_mirrors_show_thrown_light );
	into.add ( "traced_mirrors_leave_no_trail", traced_mirrors_leave_no_trail );
	into.add ( "traced_mirrors_match_on_the_graphics_card", traced_mirrors_match_on_the_graphics_card );
	into.add ( "traced_mirrors_light_matches_on_the_graphics_card", traced_mirrors_light_matches_on_the_graphics_card );

}