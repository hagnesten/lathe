#include "tests/fogs_tests/fogs_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"

bool tests::fogs_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.light.fog.density = stock::ln_two_float * 0.5f;
	one.items.push ( materials_pane ( "black.material", 1.0f, 0.0f ) );

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.fog.color [ c ] = 1.0f;

	}

	return report.expect ( materials_write ( one, "black.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\n" ), "a black material is written" );

}

double tests::fogs_summed ( const graphics::fog_state& fog, double climb, double reach ) {

	double step = reach / FOGS_TEST_STEPS;
	double met = 0.0;

	for ( int32_t i = 0; i < FOGS_TEST_STEPS; i++ )
		met += static_cast < double > ( fog.density ) * stock::exp ( -static_cast < double > ( fog.thinning ) * ( climb * ( i + 0.5 ) * step - fog.height ) ) * step;

	return 1.0 - stock::exp ( -met );

}

int32_t tests::fogs_shown ( double light ) {

	return static_cast < int32_t > ( gpu::format_srgb_encode ( static_cast < float > ( light ) ) * 255.0f + 0.5f );

}

int32_t tests::fogs_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ];

}

void tests::fogs_say ( check& report, const char* what, int32_t seen, int32_t expected ) {

	report.expect ( stock::abs ( seen - expected ) <= 1, stock::writer ( ).add ( what ).add ( " shows " ).number ( seen ).add ( ", expected " ).number ( expected ).get ( ) );

}

void tests::fogs_thicken_with_distance ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && fogs_begin ( report, one ) && materials_draw ( report, on, one, pixels ) ) {

		fogs_say ( report, "a black pane 3 m into white fog that takes half in 2 m", fogs_at ( pixels, middle, middle ), 210 );
		fogs_say ( report, "the open view past it", fogs_at ( pixels, 2, middle ), 255 );
		one.light.fog.start = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the pane when the fog starts 1 m away", fogs_at ( pixels, middle, middle ), 188 );

		one.light.fog.start = 4.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the pane when the fog starts behind it", fogs_at ( pixels, middle, middle ), 0 );

		one.light.fog.start = 0.0f;
		one.light.fog.most = 0.25f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the pane when the fog hides at most a quarter", fogs_at ( pixels, middle, middle ), 112 );

		one.light.fog.density = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the pane without fog", fogs_at ( pixels, middle, middle ), 0 );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_thin_with_height ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && fogs_begin ( report, one ) ) {

		one.items [ 0 ] = materials_pane ( "black.material", 1.9f, 0.0f );
		one.light.fog.thinning = stock::ln_two_float * 2.0f;
		one.light.fog.height = -0.5;

		if ( materials_draw ( report, on, one, pixels ) ) {

			fogs_say ( report, "the pane level with a camera half a meter up, where the fog is half as thick,", fogs_at ( pixels, middle, middle ), 171 );

			for ( int32_t y = 4; y < MATERIALS_TEST_SIZE; y += 11 ) {

				double high = 1.0 - ( y + 0.5 ) / middle;
				double reach = stock::sqrt ( high * high + 9.0 );

				fogs_say ( report, "the pane at another height", fogs_at ( pixels, middle, y ), fogs_shown ( fogs_summed ( one.light.fog, high / reach, reach ) ) );

			}

		}

		one.items.clear ( );
		one.light.fog.density *= 0.1f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			double high = 1.0 - 4.5 / middle;

			fogs_say ( report, "the open view upward, through all the fog there is,", fogs_at ( pixels, middle, 4 ), fogs_shown ( fogs_summed ( one.light.fog, high / stock::sqrt ( high * high + 9.0 ), 100.0 ) ) );
			fogs_say ( report, "the open view downward", fogs_at ( pixels, middle, MATERIALS_TEST_SIZE - 4 ), 255 );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_glow_toward_the_sun ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && fogs_begin ( report, one ) ) {

		one.items.clear ( );
		one.light.sun [ 2 ] = 1.0f;
		one.light.fog.sun = 0.5f;
		one.light.fog.focus = 32.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			one.light.sun_color [ c ] = 1.0f;
			one.light.fog.color [ c ] = 0.0f;

		}

		if ( materials_draw ( report, on, one, pixels ) ) {

			double aside = 1.0 - 2.5 / middle;

			fogs_say ( report, "black fog straight toward a sun it takes half the light of", fogs_at ( pixels, middle, middle ), 188 );
			fogs_say ( report, "the same fog 17 degrees beside it", fogs_at ( pixels, 2, middle ), fogs_shown ( 0.5 * stock::exp ( -16.0 * stock::log ( 1.0 + aside * aside / 9.0 ) ) ) );

		}

		one.light.sun [ 2 ] = -1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the fog with the sun behind the camera", fogs_at ( pixels, middle, middle ), 0 );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_dim_light_that_is_added ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && fogs_begin ( report, one ) && materials_write ( one, "added.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0.5 0.5 0.5 1\nglow_strength 1\nblend add\n" ) ) {

		one.light.fog.density = stock::ln_two_float / 3.0f;
		one.items [ 0 ] = materials_pane ( "added.material", 1.0f, 0.0f );

		for ( int32_t c = 0; c < 3; c++ )
			one.light.fog.color [ c ] = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "an added glow of 128 through fog that takes half", fogs_at ( pixels, middle, middle ), 92 );

		for ( int32_t c = 0; c < 3; c++ )
			one.light.fog.color [ c ] = 0.25f;

		if ( materials_draw ( report, on, one, pixels ) )
			fogs_say ( report, "the same glow over gray fog, which is not added twice,", fogs_at ( pixels, middle, middle ), fogs_shown ( 0.25 + 0.107 ) );

		one.items [ 0 ].material = stock::name ( );
		one.items [ 0 ].blend = MESH_BLEND_ADD;

		for ( int32_t c = 0; c < 3; c++ )
			one.items [ 0 ].glow [ c ] = 0.5f;

		one.light.fog.density = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			double clear = static_cast < double > ( gpu::format_srgb_decode ( static_cast < float > ( fogs_at ( pixels, middle, middle ) ) / 255.0f ) );

			one.light.fog.density = stock::ln_two_float / 3.0f;

			if ( materials_draw ( report, on, one, pixels ) )
				fogs_say ( report, "an added item without a material", fogs_at ( pixels, middle, middle ), fogs_shown ( 0.25 + clear * 0.5 ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_come_from_the_component ( check& report ) {

	world::world game;
	graphics::fog_state seen;
	lathe::fog_3d fog;

	world::world_start ( game );
	play::drawing_fog_read ( game, seen );
	report.expect ( seen.density == 0.0f, "a scene without fog_3d is clear" );

	const int32_t types [ 2 ] = { game.types.position, game.types.fog_3d };
	world::entity first = world::world_create_with ( game, types, 2 );
	world::entity second = world::world_create_with ( game, types, 2 );

	world::cells_write ( game, first, game.types.position, stock::vector3d { 0.0, 12.5, 0.0 } );
	fog.color = { 1.0f, 0.5f, 0.0f, 1.0f };
	fog.density = 0.25f;
	fog.halves = 4.0f;
	fog.most = 3.0f;
	fog.haze = 0.5f;
	fog.haze_spread = 1.0f;
	world::cells_write ( game, first, game.types.fog_3d, fog );
	fog.density = 0.5f;
	world::cells_write ( game, second, game.types.fog_3d, fog );
	play::drawing_fog_read ( game, seen );
	report.expect ( seen.density == 0.25f && seen.height == 12.5 && seen.most == 1.0f, "of two fogs the older one counts, measured at its entity's height and hiding no more than everything" );
	report.expect ( stock::abs ( seen.thinning * 4.0f - stock::ln_two_float ) < 0.0001f, "it is half as thick 4 m up" );
	report.expect ( seen.haze == 0.5f && seen.haze_spread == 0.95f, "its haze is read, its spread held to 0.95" );
	report.expect ( seen.color [ 0 ] == 1.0f && stock::abs ( seen.color [ 1 ] - 0.2140f ) < 0.0005f && seen.color [ 2 ] == 0.0f, "its color is turned into linear light" );
	fog.halves = 0.0f;
	world::cells_write ( game, first, game.types.fog_3d, fog );
	play::drawing_fog_read ( game, seen );
	report.expect ( seen.thinning == 0.0f, "with 0 for halves it is the same at every height" );

}

void tests::fogs_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && fogs_begin ( report, one );

	one.light.fog.thinning = stock::ln_two_float;
	one.light.fog.sun = 0.5f;
	one.light.sun_color [ 0 ] = 1.0f;
	one.light.sun [ 0 ] = 0.4f;
	one.light.sun [ 2 ] = 1.0f;
	one.light.fog.color [ 0 ] = 0.2f;
	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ] );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "fogs_match_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		int32_t off = drawn ? materials_apart ( pixels [ 0 ], pixels [ 1 ] ) : 255;

		report.expect ( off <= 2, stock::writer ( ).add ( "fog on the graphics card is within 2 of 255 of the processor's, found " ).number ( off ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

bool tests::fogs_lamp ( check& report, materials_case& one ) {

	if ( !fogs_begin ( report, one ) || !report.expect ( materials_write ( one, "lamp.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 4\n" ), "a glowing material is written" ) )
		return false;

	one.items [ 0 ] = materials_pane ( "black.material", 4.0f, -1.0f );
	one.items.push ( materials_pane ( "lamp.material", 0.25f, -0.9f ) );
	one.items.push ( materials_pane ( "black.material", 0.5f, 1.0f ) );
	one.items [ 2 ].model [ 12 ] = 0.45f;
	one.light.fog.start = 2.2f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.fog.color [ c ] = 0.0f;

	return true;

}

void tests::fogs_soften_lights_inside_them ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && fogs_lamp ( report, one ) && materials_draw ( report, on, one, pixels [ 0 ] ) ) {

		one.light.fog.haze = 1.0f;

		if ( materials_draw ( report, on, one, pixels [ 1 ] ) ) {

			int32_t beside = fogs_at ( pixels [ 1 ], middle - 8, middle );
			int32_t farther = fogs_at ( pixels [ 1 ], middle - 14, middle );
			int32_t covered = fogs_at ( pixels [ 1 ], middle + 14, middle );

			report.expect ( fogs_at ( pixels [ 0 ], middle - 8, middle ) == 0, "without haze a lamp in fog lights nothing beside it" );
			report.expect ( beside > 30 && farther > 5 && farther < beside, stock::writer ( ).add ( "with it the lamp glows into the fog around it, " ).number ( beside ).add ( " close by and " ).number ( farther ).add ( " farther away" ).get ( ) );
			report.expect ( covered <= 1, stock::writer ( ).add ( "but not over a thing in front of the fog, which shows " ).number ( covered ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_keep_an_even_view_even ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && fogs_begin ( report, one ) ) {

		one.items [ 0 ] = materials_pane ( "black.material", 4.0f, 0.0f );

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) ) {

			one.light.fog.haze = 1.0f;

			if ( materials_draw ( report, on, one, pixels [ 1 ] ) )
				report.expect ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) <= 2, stock::writer ( ).add ( "haze neither lightens nor darkens an even wall in fog, the most " ).number ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) ).add ( " apart" ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::fogs_soften_the_same_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && fogs_lamp ( report, one );

	one.light.fog.haze = 1.0f;
	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ] );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "fogs_soften_the_same_on_the_graphics_card", report, session ) ) {

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		int32_t off = drawn ? materials_apart ( pixels [ 0 ], pixels [ 1 ] ) : 255;

		report.expect ( off <= 2, stock::writer ( ).add ( "haze on the graphics card is within 2 of 255 of the processor's, found " ).number ( off ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}
void tests::fogs_tests ( suite& into ) {

	into.add ( "fogs_thicken_with_distance", fogs_thicken_with_distance );
	into.add ( "fogs_thin_with_height", fogs_thin_with_height );
	into.add ( "fogs_glow_toward_the_sun", fogs_glow_toward_the_sun );
	into.add ( "fogs_dim_light_that_is_added", fogs_dim_light_that_is_added );
	into.add ( "fogs_come_from_the_component", fogs_come_from_the_component );
	into.add ( "fogs_match_on_the_graphics_card", fogs_match_on_the_graphics_card );
	into.add ( "fogs_soften_lights_inside_them", fogs_soften_lights_inside_them );
	into.add ( "fogs_keep_an_even_view_even", fogs_keep_an_even_view_even );
	into.add ( "fogs_soften_the_same_on_the_graphics_card", fogs_soften_the_same_on_the_graphics_card );

}