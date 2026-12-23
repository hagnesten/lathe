#include "tests/shading_tests/shading_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const tests::shading_case tests::shading_cases [ SHADING_TEST_CASES ] = {
	{ .named = "a sun well in front of a yellow wall drawn in two tones", .light = { 0.6f, 0.0f, 0.8f }, .wanted = 255 },
	{ .named = "a sun that grazes it", .light = { 0.9539392f, 0.0f, 0.3f }, .wanted = 137 },
	{ .named = "a sun behind it", .light = { 0.6f, 0.0f, -0.8f }, .wanted = 137 },
	{ .named = "a sun its layer leaves out", .light = { 0.6f, 0.0f, 0.8f }, .layers = 2, .wanted = 0 }
};

bool tests::shading_begin ( check& report, materials_case& one ) {

	const char* code = "float3 respond ( surface made, surface_place at, light_ray ray ) {\n\tfloat lit = max ( dot ( ray.normal, ray.toward_light ), 0.0 ) * ray.open;\n\treturn made.color.rgb * ray.color * ( lit > 0.5 ? 1.0 : 0.25 );\n}\n";

	if ( !materials_begin ( report, one ) || !report.expect ( materials_write ( one, "drawn.shade", code ) && materials_write ( one, "drawn.material", "lathe material 1\ncolor 1 1 0 1\nrough 1\nshading \"drawn.shade\"\n" ), "a material with a shading file is written" ) )
		return false;

	one.light.output = MESH_OUTPUT_LIT;
	one.items.push ( materials_pane ( "drawn.material", 2.0f, 0.0f ) );
	one.items [ 0 ].rough = 1.0f;

	return true;

}

void tests::shading_sun ( const shading_case& of, materials_case& one ) {

	one.light.sun [ 0 ] = -of.light.x;
	one.light.sun [ 1 ] = -of.light.y;
	one.light.sun [ 2 ] = -of.light.z;
	one.light.sun_layers = of.layers;

}

void tests::shading_say ( check& report, gpu::device on, materials_case& one, const char* named, int32_t wanted ) {

	stock::list < uint8_t > pixels;
	stock::writer said;

	if ( !materials_draw ( report, on, one, pixels ) )
		return;

	said.add ( named ).add ( " shows " ).number ( wanted ).letter ( ':' );
	materials_say_a_pixel ( pixels, 32, said );
	report.expect ( materials_near ( pixels, 32, wanted, wanted, 0, 1 ), said.get ( ) );

}

void tests::shading_answers_each_light ( check& report ) {

	materials_case one;
	graphics::mesh_lamp lamp;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && shading_begin ( report, one ) ) {

		for ( const shading_case& each : shading_cases ) {

			shading_sun ( each, one );
			shading_say ( report, on, one, each.named, each.wanted );

		}

		shading_sun ( shading_cases [ 0 ], one );
		one.light.sun_shadows = true;
		one.light.rings = 1;
		one.light.shadow_reach = 4.0f;
		one.light.ring_size = 2048;
		one.items.push ( materials_pane ( "", 0.4f, 1.6f ) );
		one.items [ 1 ].model [ 12 ] = 1.2f;
		shading_say ( report, on, one, "the shadow of a thing beside the view", 137 );
		one.items.cut ( 1 );
		one.light.sun_shadows = false;
		lamp.position [ 2 ] = 1.0f;
		lamp.range = 1000.0f;

		for ( int32_t c = 0; c < 3; c++ )
			one.light.sun_color [ c ] = 0.0f;

		one.light.lamps.push ( lamp );
		shading_say ( report, on, one, "a lamp straight in front", 255 );
		one.light.lamps [ 0 ].kind = MESH_LAMP_PANEL;
		shading_say ( report, on, one, "a lit square of 1 m, 1 m away, of which it sees 0.239", 134 );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::shading_says_what_is_missing ( check& report ) {

	materials_case one;
	graphics::paint_program made;
	graphics::paint_ask ask;

	ask.shading = stock::text ( "empty.shade" );

	if ( materials_begin ( report, one ) && report.expect ( materials_write ( one, "empty.shade", "float3 answer ( ) {\n\treturn float3 ( 1.0 );\n}\n" ), "a file without the function is written" ) )
		report.expect ( !graphics::paints_compile ( one.root, ask, graphics::paint_use::MESH, made ) && made.problem.starts ( "empty.shade" ) && made.problem.find ( "respond" ) > 0, made.problem.get ( ) );

	os::folder_remove_tree ( one.root );

}

void tests::shading_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	graphics::mesh_lamp lamp;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && shading_begin ( report, one );

	lamp.position [ 0 ] = 0.4f;
	lamp.position [ 2 ] = 0.5f;
	one.light.lamps.push ( lamp );
	shading_sun ( shading_cases [ 1 ], one );
	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ] );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "shading_matches_on_the_graphics_card", report, session ) ) {

		int32_t apart = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			apart += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && apart < pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "two tones fall in the same places on the graphics card: " ).number ( apart ).add ( " of " ).number ( pixels [ 0 ].count ( ) ).add ( " values more than 2 apart" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::shading_tests ( suite& into ) {

	into.add ( "shading_answers_each_light", shading_answers_each_light );
	into.add ( "shading_says_what_is_missing", shading_says_what_is_missing );
	into.add ( "shading_matches_on_the_graphics_card", shading_matches_on_the_graphics_card );

}