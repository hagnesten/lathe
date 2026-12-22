#include "tests/lobes_tests/lobes_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/lobes/lobes.h"
#include "graphics/reflections/reflections.h"
#include "gpu/formats/formats.h"
#include "os/files/folders/folders.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

constinit const tests::lobes_case tests::lobes_cases [ LOBES_TEST_CASES ] = {
	{ .named = "a plain surface", .words = "rough 1\n", .light = { 0.8660254f, 0.0f, 0.5f } },
	{ .named = "a clear coat", .words = "rough 1\ncoat 1\ncoat_rough 0.6\n", .light = { 0.6f, 0.0f, 0.8f }, .coat = 1.0f, .coat_rough = 0.6f },
	{ .named = "half a coat, grazed", .words = "rough 1\ncoat 0.5\ncoat_rough 0.8\n", .light = { 0.9797959f, 0.0f, 0.2f }, .coat = 0.5f, .coat_rough = 0.8f },
	{ .named = "cloth", .words = "rough 1\ncloth 1 1 1 1\ncloth_rough 0.5\n", .light = { 0.8660254f, 0.0f, 0.5f }, .cloth = 1.0f },
	{ .named = "a leaf lit from behind", .words = "rough 1\nthrough 1 1 1 1\n", .light = { 0.8660254f, 0.0f, -0.5f }, .through = 1.0f },
	{ .named = "wax lit from the front", .words = "rough 1\nsoft 1 1 1 1\n", .light = { 0.8660254f, 0.0f, 0.5f }, .soft = 1.0f },
	{ .named = "wax lit from behind", .words = "rough 1\nsoft 1 1 1 1\n", .light = { 0.8660254f, 0.0f, -0.5f }, .soft = 1.0f },
	{ .named = "a highlight along its streak", .words = "rough 0.6\nstretch 0.7\n", .light = { 0.8660254f, 0.0f, 0.5f }, .rough = 0.6f, .wide = 0.7f },
	{ .named = "a highlight across its streak", .words = "rough 0.6\nstretch 0.7\nstretch_turn 0.25\n", .light = { 0.8660254f, 0.0f, 0.5f }, .rough = 0.6f, .wide = -0.7f }
};

float tests::lobes_gloss ( stock::vector3 light, stock::vector3 half, float wide, float high ) {

	float lean = half.x * half.x / ( wide * wide ) + half.y * half.y / ( high * high ) + half.z * half.z;
	float blocked = stock::sqrt ( 1.0f + ( wide * wide * light.x * light.x + high * high * light.y * light.y ) / ( light.z * light.z ) );

	return 1.0f / ( wide * high * lean * lean ) * 2.0f / ( 1.0f + blocked ) / ( 4.0f * light.z );

}

float tests::lobes_worked ( const lobes_case& of ) {

	stock::vector3 half = stock::normalize ( of.light + stock::vector3 { 0.0f, 0.0f, 1.0f } );
	stock::vector2 strength = graphics::reflections_strength ( 1.0f, of.rough );
	float up = stock::max ( of.light.z, 0.0f );
	float mirror = 0.04f + 0.96f * stock::pow ( 1.0f - half.z, 5.0f );
	float around = ( 1.0f + of.soft ) * ( 1.0f + of.soft );
	float inside = ( stock::max ( of.light.z + of.soft, 0.0f ) - up ) / around + of.through * stock::max ( -of.light.z, 0.0f );
	float light = 0.5f * ( ( 1.0f - mirror ) * up / around + 0.96f * inside );

	if ( up > 0.0f )
		light += mirror * ( 1.0f + 0.04f * ( 1.0f / ( strength.x + strength.y ) - 1.0f ) ) * lobes_gloss ( of.light, half, of.rough * of.rough * ( 1.0f + of.wide ), of.rough * of.rough * ( 1.0f - of.wide ) ) * up;

	if ( of.cloth > 0.0f )
		light = light * ( 1.0f - of.cloth * lobes_cloth_summed ( 1.0f, of.cloth_rough ) ) + of.cloth * ( 2.0f + 1.0f / ( of.cloth_rough * of.cloth_rough ) ) * 0.5f * stock::pow ( half.x, 1.0f / ( of.cloth_rough * of.cloth_rough ) ) / 4.0f * up;

	float coat = of.coat * mirror;

	return light * ( 1.0f - coat ) + ( of.coat > 0.0f ? coat * lobes_gloss ( of.light, half, of.coat_rough * of.coat_rough, of.coat_rough * of.coat_rough ) * up : 0.0f );

}

float tests::lobes_cloth_summed ( float facing, float rough ) {

	stock::vector3 seen = { stock::sqrt ( 1.0f - facing * facing ), 0.0f, facing };
	float fuzz = 1.0f / ( rough * rough );
	double sum = 0.0;

	for ( int32_t r = 0; r < LOBES_TEST_STEPS; r++ ) {

		float light = ( static_cast < float > ( r ) + 0.5f ) / LOBES_TEST_STEPS;
		float flat = stock::sqrt ( 1.0f - light * light );

		for ( int32_t a = 0; a < LOBES_TEST_STEPS; a++ ) {

			float turn = ( static_cast < float > ( a ) + 0.5f ) / LOBES_TEST_STEPS * 2.0f * stock::pi_float;
			stock::vector3 half = stock::normalize ( seen + stock::vector3 { flat * stock::cos ( turn ), flat * stock::sin ( turn ), light } );
			float sine = stock::sqrt ( stock::max ( 1.0f - half.z * half.z, 0.0f ) );

			sum += static_cast < double > ( ( 2.0f + fuzz ) * stock::pow ( sine, fuzz ) * light / ( 4.0f * ( light + facing - light * facing ) ) );

		}

	}

	return static_cast < float > ( sum / ( static_cast < double > ( LOBES_TEST_STEPS ) * LOBES_TEST_STEPS ) );

}

void tests::lobes_cloth_shares_match_a_plain_sum ( check& report ) {

	const float facings [ 4 ] = { 0.1f, 0.3f, 0.6f, 1.0f };
	const float roughs [ 3 ] = { 0.4f, 0.7f, 1.0f };
	float worst = 0.0f;

	for ( float facing : facings )
		for ( float rough : roughs )
			worst = stock::max ( worst, stock::abs ( graphics::lobes_cloth_strength ( facing, rough ) - stock::min ( lobes_cloth_summed ( facing, rough ), 1.0f ) ) );

	report.expect ( worst < 0.01f, stock::writer ( ).add ( "how much light cloth gives back, by angle and roughness, matches a sum over 90,000 directions within " ).real ( worst ).take ( ).get ( ) );

}

void tests::lobes_light_a_pane_as_worked_out ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "one.material", 2.0f, 0.0f ) );
	one.items [ 0 ].rough = 1.0f;

	for ( const lobes_case& each : lobes_cases ) {

		const float light [ 3 ] = { each.light.x, each.light.y, each.light.z };
		float worked = lobes_worked ( each );
		stock::writer said;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.sun [ c ] = -light [ c ];

		if ( !report.expect ( materials_write ( one, "one.material", stock::writer ( ).add ( "lathe material 1\ncolor 0.7353569 0.7353569 0.7353569 1\n" ).add ( each.words ).take ( ).get ( ) ), "the material is written" ) || !materials_draw ( report, on, one, pixels ) )
			break;

		int32_t wanted = static_cast < int32_t > ( gpu::format_srgb_encode ( worked ) * 255.0f + 0.5f );

		said.add ( each.named ).add ( " gives back " ).fixed ( static_cast < double > ( worked ), 4 ).add ( " of the light, shown as " ).number ( wanted ).letter ( ':' );
		materials_say_a_pixel ( pixels, 32, said );
		report.expect ( materials_near ( pixels, 32, wanted, wanted, wanted, 2 ), said.get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lobes_fade_light_with_depth ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	const float depths [ 3 ] = { 0.05f, 0.1f, 0.2f };
	int32_t shown [ 3 ] = { };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) || !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "one.material", "lathe material 1\nrough 1\nsoft 1 1 1 1\nsoft_depth 0.1\nthrough 1 1 1 1\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun [ 2 ] = 1.0f;
	one.light.sun_shadows = true;
	one.light.rings = 1;
	one.light.shadow_reach = 2.0f;
	one.light.ring_size = 4096;
	one.items.push ( materials_pane ( "one.material", 1.0f, 0.0f ) );
	one.items [ 0 ].rough = 1.0f;

	for ( int32_t i = 0; written && i < 3; i++ ) {

		one.items [ 0 ].model [ 10 ] = depths [ i ];
		one.items [ 0 ].model [ 14 ] = depths [ i ] * -0.5f;

		if ( !materials_draw ( report, on, one, pixels ) )
			break;

		shown [ i ] = pixels [ ( MATERIALS_TEST_SIZE / 2 * MATERIALS_TEST_SIZE + 32 ) * 4 ];

		int32_t wanted = static_cast < int32_t > ( gpu::format_srgb_encode ( stock::exp ( -depths [ i ] / 0.1f ) * 0.96f ) * 255.0f + 0.5f );
		stock::writer said;

		said.add ( "light from behind a slab " ).real ( depths [ i ] ).add ( " m thick fades by e for each 0.1 m: " ).number ( shown [ i ] ).add ( " shown, " ).number ( wanted ).add ( " worked out" );
		report.expect ( stock::abs ( shown [ i ] - wanted ) <= 8, said.get ( ) );

	}

	report.expect ( written && shown [ 0 ] > shown [ 1 ] + 30 && shown [ 1 ] > shown [ 2 ] + 30, "a thicker slab lets less through" );
	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::lobes_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	gpu_session session;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;

	if ( !materials_begin ( report, one ) )
		return;

	bool written = materials_write ( one, "one.material", "lathe material 1\ncolor 0.8 0.3 0.2 1\nrough 0.5\ncoat 0.7\ncoat_rough 0.2\ncloth 0.3 0.3 0.6 1\nthrough 0.2 0.5 0.1 1\nsoft 0.6 0.3 0.2 1\nstretch 0.6\nstretch_turn 0.1\n" );

	one.light.output = MESH_OUTPUT_LIT;
	one.light.sun [ 0 ] = -0.8f;
	one.light.sun [ 1 ] = -0.6f;
	one.light.sun [ 2 ] = 0.2f;
	one.light.sky = true;
	one.light.lamps.resize ( 2 );
	one.light.lamps [ 0 ] = { .position = { -2.0f, 1.0f, 2.0f }, .kind = MESH_LAMP_PANEL, .toward = { 0.6f, -0.3f, -0.74f }, .across = { 0.776f, 0.0f, 0.63f }, .half_wide = 0.8f, .half_high = 0.6f };
	one.light.lamps [ 1 ] = { .position = { 1.5f, -1.0f, 2.0f }, .color = { 1.0f, 0.5f, 0.2f } };

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sky_top [ c ] = 0.1f * static_cast < float > ( c + 1 );
		one.light.sky_horizon [ c ] = 0.3f;

	}

	one.items.push ( materials_pane ( "one.material", 1.6f, 0.0f ) );
	one.items [ 0 ].shape = graphics::solid::SPHERE;
	one.items [ 0 ].model [ 10 ] = 1.6f;
	one.items [ 0 ].rough = 1.0f;

	gpu::device on = reference_device_open ( report );
	bool drawn = written && gpu::device_valid ( on ) && materials_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "lobes_match_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = materials_draw ( report, session.device, one, pixels );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < plain.count ( ); i++ )
			apart += stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < plain.count ( ) / 200, stock::writer ( ).add ( "a ball with every kind of lobe is lit the same on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart" ).take ( ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::lobes_tests ( suite& into ) {

	into.add ( "lobes_cloth_shares_match_a_plain_sum", lobes_cloth_shares_match_a_plain_sum );
	into.add ( "lobes_light_a_pane_as_worked_out", lobes_light_a_pane_as_worked_out );
	into.add ( "lobes_fade_light_with_depth", lobes_fade_light_with_depth );
	into.add ( "lobes_match_on_the_graphics_card", lobes_match_on_the_graphics_card );

}