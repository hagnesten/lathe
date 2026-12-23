#include "tests/photometry_tests/photometry_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "play/drawing/drawing.h"
#include "play/photometry/photometry.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::photometry_follows_the_definitions ( check& report ) {

	lathe::photo_3d noon;
	lathe::light_3d light;
	graphics::mesh_lamp lamp;

	noon.aperture = 16.0f;
	noon.shutter = 128.0f;

	float shown = play::photometry_shown ( noon );

	report.expect ( stock::abs ( shown * 39321.6f - 1.0f ) < 0.0001f, "f/16 at 1/128 s and ISO 100, the 15 of the exposure scale, shows 39,322 nits as white" );
	light.unit = lathe::LIGHT_3D_LUX;
	light.intensity = 100000.0f;
	report.expect ( stock::abs ( play::photometry_strength ( light, lamp, shown ) - 0.80953f ) < 0.0001f, "so a white wall in 100,000 lux of sun, 31,831 nits, shows at 0.81 of white" );
	light.kind = lathe::LIGHT_3D_POINT;
	light.unit = lathe::LIGHT_3D_LUMENS;
	light.intensity = 800.0f;
	report.expect ( stock::abs ( play::photometry_strength ( light, lamp, 1.0f ) * stock::pi_float - 63.662f ) < 0.001f, "a bulb of 800 lumens is 63.7 candelas every way" );
	light.unit = lathe::LIGHT_3D_CANDELAS;
	report.expect ( stock::abs ( play::photometry_strength ( light, lamp, 1.0f ) * stock::pi_float - 800.0f ) < 0.001f, "candelas are taken as they are" );
	light.kind = lathe::LIGHT_3D_AREA;
	lamp.half_wide = 1.0f;
	lamp.half_high = 0.25f;
	light.unit = lathe::LIGHT_3D_LUMENS;
	light.intensity = 3141.5927f;
	report.expect ( stock::abs ( play::photometry_strength ( light, lamp, 1.0f ) - 1000.0f ) < 0.01f, "a panel of one square meter and 3,142 lumens is 1,000 nits bright" );
	light.unit = lathe::LIGHT_3D_CANDELAS;
	light.intensity = 1000.0f;
	report.expect ( stock::abs ( play::photometry_strength ( light, lamp, 1.0f ) - 1000.0f ) < 0.01f, "as is one of 1,000 candelas straight ahead" );
	light.unit = lathe::LIGHT_3D_NITS;
	report.expect ( play::photometry_strength ( light, lamp, 0.5f ) == 500.0f, "and one of 1,000 nits, of which the camera shows its share" );
	light.unit = lathe::LIGHT_3D_LUMENS;

	const float nits [ 3 ] = { 1273.24f, 318.31f, 318.31f };
	const char* forms [ 3 ] = { "a disc a meter across", "a tube 1 m long and 1 m thick", "a ball a meter across" };

	lamp.half_wide = 0.5f;
	lamp.half_high = 0.5f;

	for ( int32_t i = 0; i < 3; i++ ) {

		lamp.form = MESH_LAMP_DISC + i;
		light.intensity = 3141.5927f;
		report.expect ( stock::abs ( play::photometry_strength ( light, lamp, 1.0f ) - nits [ i ] ) < 0.01f, stock::writer ( ).add ( forms [ i ] ).add ( " of 3,142 lumens is " ).fixed ( nits [ i ], 0 ).add ( " nits bright" ).get ( ) );

	}

	light.intensity = 1000.0f;
	light.unit = lathe::LIGHT_3D_PLAIN;
	report.expect ( play::photometry_strength ( light, lamp, 0.5f ) == 1000.0f, "but a plain light does not depend on the camera" );

}

void tests::photometry_cones_keep_their_lumens ( check& report ) {

	const float angles [ 3 ] [ 2 ] = { { 20.0f, 5.0f }, { 60.0f, 60.0f }, { 170.0f, 90.0f } };
	lathe::light_3d light;

	light.kind = lathe::LIGHT_3D_SPOT;
	light.unit = lathe::LIGHT_3D_LUMENS;
	light.intensity = 1000.0f;

	for ( const float ( &angle ) [ 2 ] : angles ) {

		graphics::mesh_lamp lamp;
		double sum = 0.0;

		lamp.outer = stock::cos ( angle [ 0 ] * stock::pi_float / 360.0f );
		lamp.inner = stock::cos ( angle [ 1 ] * stock::pi_float / 360.0f );

		double middle = static_cast < double > ( play::photometry_strength ( light, lamp, 1.0f ) ) * stock::pi;

		for ( int32_t i = 0; i < 100000; i++ ) {

			double turn = ( i + 0.5 ) * stock::pi / 100000.0;
			double facing = stock::cos ( turn );
			double share = lamp.inner > lamp.outer ? stock::clamp ( ( facing - lamp.outer ) / ( lamp.inner - lamp.outer ), 0.0, 1.0 ) : facing >= lamp.outer ? 1.0 : 0.0;

			sum += middle * share * share * ( 3.0 - 2.0 * share ) * 2.0 * stock::pi * stock::sin ( turn ) * stock::pi / 100000.0;

		}

		report.expect ( stock::abs ( sum - 1000.0 ) < 1.0, stock::writer ( ).add ( "a cone of " ).number ( static_cast < int32_t > ( angle [ 0 ] ) ).add ( " degrees gives " ).fixed ( sum, 1 ).add ( " of its 1000 lumens, added up over every direction" ).get ( ) );

	}

}

void tests::photometry_white_follows_its_temperature ( check& report ) {

	stock::vector3 none = play::photometry_tint ( 0.0f );
	stock::vector3 day = play::photometry_tint ( 6504.0f );
	stock::vector3 bulb = play::photometry_tint ( 2700.0f );
	stock::vector3 shade = play::photometry_tint ( 12000.0f );
	float worst = 0.0f;

	for ( float kelvin = 1700.0f; kelvin <= 25000.0f; kelvin += 100.0f ) {

		stock::vector3 tint = play::photometry_tint ( kelvin );

		worst = stock::max ( worst, stock::abs ( tint.x * 0.2126729f + tint.y * 0.7151522f + tint.z * 0.0721750f - 1.0f ) );

	}

	report.expect ( none.x == 1.0f && none.y == 1.0f && none.z == 1.0f, "no temperature leaves the color alone" );
	report.expect ( stock::abs ( day.x - 1.0425f ) < 0.01f && stock::abs ( day.y - 0.9839f ) < 0.01f && stock::abs ( day.z - 1.0348f ) < 0.01f, "a glowing body of 6504 kelvin is close to a screen's white, with a little less green" );
	report.expect ( bulb.x > 1.5f && bulb.z < 0.3f && bulb.x > bulb.y && bulb.y > bulb.z, "a bulb of 2700 kelvin is orange" );
	report.expect ( shade.z > shade.y && shade.y > shade.x, "and open shade of 12000 is blue" );
	report.expect ( worst < 0.02f, stock::writer ( ).add ( "a light's temperature changes its brightness by at most " ).fixed ( static_cast < double > ( worst ), 4 ).get ( ) );

}

bool tests::photometry_draw ( check& report, gpu::device on, materials_case& one, const lathe::light_3d& light, float away, stock::list < uint8_t >& pixels ) {

	world::world game;
	const double place [ 3 ] = { 0.0, 0.0, static_cast < double > ( away ) };

	world::world_start ( game );

	world::entity lamp = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, lamp, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.light_3d ), &light, sizeof ( light ) );
	play::drawing_light ( game, { }, { }, one.light );
	one.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.0f;

	return materials_draw ( report, on, one, pixels );

}

void tests::photometry_lamps_fade_with_the_square_of_the_distance ( check& report ) {

	const float gaps [ PHOTOMETRY_TEST_GAPS ] = { 1.0f, 2.0f, 4.0f };
	const uint32_t kinds [ 2 ] = { lathe::LIGHT_3D_POINT, lathe::LIGHT_3D_SPOT };
	materials_case one;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );

	for ( uint32_t kind : kinds ) {

		for ( float gap : gaps ) {

			lathe::light_3d light;
			stock::list < uint8_t > lamp;
			stock::list < uint8_t > sun;

			light.color = { 1.0f, 1.0f, 1.0f, 1.0f };
			light.shadows = false;
			light.kind = kind;
			light.range = 1000.0f;
			light.unit = lathe::LIGHT_3D_CANDELAS;
			light.intensity = 2000.0f;

			bool drawn = photometry_draw ( report, on, one, light, gap, lamp );

			light.kind = lathe::LIGHT_3D_SUN;
			light.unit = lathe::LIGHT_3D_LUX;
			light.intensity = 2000.0f / ( gap * gap );
			drawn = photometry_draw ( report, on, one, light, gap, sun ) && drawn;

			const int32_t middle = ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + MATERIALS_TEST_SIZE / 2 ) * 4;
			int32_t seen = drawn ? lamp [ middle ] : 0;
			int32_t wanted = drawn ? sun [ middle ] : 255;

			report.expect ( seen > 20 && stock::abs ( seen - wanted ) <= 1, stock::writer ( ).add ( "2000 candelas " ).fixed ( static_cast < double > ( gap ), 0 ).add ( " m away light a wall as " ).fixed ( 2000.0 / static_cast < double > ( gap * gap ), 0 ).add ( " lux of sun do: " ).number ( seen ).add ( " and " ).number ( wanted ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::photometry_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	lathe::light_3d light;
	stock::list < uint8_t > pixels [ 2 ];

	light.kind = lathe::LIGHT_3D_SPOT;
	light.unit = lathe::LIGHT_3D_LUMENS;
	light.intensity = 1500.0f;
	light.kelvin = 3000.0f;
	light.shadows = false;

	if ( !gpu_begin ( "photometry_matches_on_the_graphics_card", report, session ) )
		return;

	bool drawn = materials_begin ( report, one );

	one.items.push ( materials_pane ( "", 2.0f, 0.0f ) );
	drawn = drawn && photometry_draw ( report, session.device, one, light, 1.5f, pixels [ 0 ] );
	gpu_end ( session );

	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && drawn && photometry_draw ( report, on, one, light, 1.5f, pixels [ 1 ] ) )
		report.expect ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) <= 2, stock::writer ( ).add ( "a warm spot of 1500 lumens lights a wall within " ).number ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) ).add ( " of 255 of the processor's picture" ).get ( ) );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::photometry_comes_from_the_components ( check& report ) {

	world::world game;
	lathe::sky_3d sky;
	play::drawing_eye eye;
	graphics::mesh_light light;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity above = world::world_create ( game );

	world::world_add ( game, camera, game.types.camera_3d );
	play::drawing_find_eye ( game, eye );
	report.expect ( stock::abs ( play::photometry_shown ( eye.photo ) * 1152.0f - 1.0f ) < 0.0001f, "a camera without photo_3d is at f/4, 1/60 s and ISO 100, where 1152 nits are white" );
	reinterpret_cast < lathe::photo_3d* > ( world::world_add ( game, camera, game.types.photo_3d ) )->iso = 400.0f;
	play::drawing_find_eye ( game, eye );
	report.expect ( stock::abs ( play::photometry_shown ( eye.photo ) * 288.0f - 1.0f ) < 0.0001f, "and with ISO 400 in one, 288 are" );
	sky.nits = true;
	sky.intensity = 576.0f;
	stock::bytes_copy ( world::world_add ( game, above, game.types.sky_3d ), &sky, sizeof ( sky ) );
	play::drawing_light ( game, { }, eye.photo, light );
	report.expect ( light.sky && stock::abs ( light.sky_intensity - 2.0f ) < 0.001f, "a sky of 576 nits then shows at twice white" );

}

void tests::photometry_tests ( suite& into ) {

	into.add ( "photometry_follows_the_definitions", photometry_follows_the_definitions );
	into.add ( "photometry_cones_keep_their_lumens", photometry_cones_keep_their_lumens );
	into.add ( "photometry_white_follows_its_temperature", photometry_white_follows_its_temperature );
	into.add ( "photometry_lamps_fade_with_the_square_of_the_distance", photometry_lamps_fade_with_the_square_of_the_distance );
	into.add ( "photometry_matches_on_the_graphics_card", photometry_matches_on_the_graphics_card );
	into.add ( "photometry_comes_from_the_components", photometry_comes_from_the_components );

}