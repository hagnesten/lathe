#include "tests/tinting_tests/tinting_tests.h"
#include "tests/bending_tests/bending_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/stills_tests/stills_tests.h"
#include "tests/traced_tests/traced_tests.h"
#include "graphics/glimpses/glimpses.h"
#include "image/transfer/transfer.h"
#include "models/glb/glb.h"
#include "models/gltf/gltf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::tinting_square ( float left, float right, models::model& out ) {

	const float places [ 4 ] [ 2 ] = { { left, -0.5f }, { right, -0.5f }, { right, 0.5f }, { left, 0.5f } };
	const uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };
	models::model_part part;

	out = models::model ( );

	for ( const float ( &place ) [ 2 ] : places ) {

		models::model_vertex one;

		one.position [ 0 ] = place [ 0 ];
		one.position [ 1 ] = place [ 1 ];
		one.normal [ 1 ] = 0.0f;
		one.normal [ 2 ] = 1.0f;
		one.uv [ 0 ] = place [ 0 ] + 0.5f;
		one.uv [ 1 ] = 0.5f - place [ 1 ];
		out.vertices.push ( one );

	}

	out.indices.add ( corners, 6 );
	part.index_count = 6;
	part.rough = 0.8f;
	out.parts.push ( stock::move ( part ) );
	models::model_bounds ( out );

}

void tests::tinting_hues ( models::model& of, const float* left, const float* right ) {

	for ( models::model_vertex& one : of.vertices )
		for ( int32_t k = 0; k < 4; k++ )
			one.tint [ k ] = models::model_tint ( one.position [ 0 ] > 0.0f ? right [ k ] : left [ k ] );

}

bool tests::tinting_save ( const materials_case& one, const char* name, const models::model& from ) {

	stock::text why;

	return models::glb_save ( from, stock::path_join ( one.root, name ), why );

}

bool tests::tinting_files ( const materials_case& one, models::model& from ) {

	const float tint [ 4 ] = { 0.5f, 0.25f, 0.75f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float color [ 4 ] = { 0.8f, 0.6f, 0.4f, 1.0f };

	for ( models::model_part& part : from.parts )
		stock::bytes_copy ( part.color, color, sizeof ( color ) );

	tinting_hues ( from, white, white );

	if ( !tinting_save ( one, "bare.glb", from ) )
		return false;

	tinting_hues ( from, tint, tint );

	if ( !tinting_save ( one, "tinted.glb", from ) )
		return false;

	tinting_hues ( from, white, white );

	for ( models::model_part& part : from.parts )
		for ( int32_t k = 0; k < 4; k++ )
			part.color [ k ] *= tint [ k ];

	return tinting_save ( one, "whole.glb", from );

}

bool tests::tinting_arm ( const materials_case& one ) {

	stock::list < uint8_t > file;
	models::model arm;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );

	if ( !models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ) )
		return false;

	for ( models::model_part& part : arm.parts )
		for ( float& glow : part.glow )
			glow = 0.0f;

	return tinting_files ( one, arm );

}

void tests::tinting_thing ( materials_case& one, int32_t at, const char* file, float across, float down, float away ) {

	graphics::mesh_item& thing = one.items [ at ];
	stock::matrix4 place = stock::translation ( { 0.0f, down, away } ) * stock::scaling ( { across, across, across } );

	thing = graphics::mesh_item ( );
	stock::bytes_copy ( thing.model, &place, 64 );
	thing.file = stock::text ( file );

}

bool tests::tinting_draw ( check& report, gpu::device on, materials_case& one, int32_t at, stock::list < uint8_t > ( &pixels ) [ TINTING_COUNT ], int32_t frames ) {

	const char* files [ TINTING_COUNT ] = { "tinted.glb", "whole.glb", "bare.glb" };
	bool drawn = true;

	for ( int32_t i = 0; drawn && i < TINTING_COUNT; i++ ) {

		one.items [ at ].file = stock::text ( files [ i ] );
		drawn = materials_draw ( report, on, one, pixels [ i ], frames );

	}

	return drawn;

}

void tests::tinting_same ( check& report, const char* what, const stock::list < uint8_t > ( &pixels ) [ TINTING_COUNT ] ) {

	int32_t off = materials_apart ( pixels [ 0 ], pixels [ 1 ] );
	int32_t apart = bending_differ ( pixels [ 0 ], pixels [ 2 ], 8 );

	report.expect ( off <= 1, stock::writer ( ).add ( what ).add ( " with colored points is within " ).number ( off ).add ( " of 255 of one whose material has that color" ).get ( ) );
	report.expect ( apart > 100, stock::writer ( ).add ( "and " ).number ( apart ).add ( " pixels differ from the one without" ).get ( ) );

}

void tests::tinting_multiplies_the_color_of_a_model ( check& report ) {

	materials_case one;
	models::model square;
	stock::list < uint8_t > pixels [ TINTING_COUNT ];
	gpu::device on = reference_device_open ( report );

	tinting_square ( -0.5f, 0.5f, square );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( tinting_files ( one, square ), "three squares are written" ) ) {

		one.light.output = MESH_OUTPUT_LIT;
		one.items.push ( graphics::mesh_item ( ) );
		tinting_thing ( one, 0, "tinted.glb", 2.0f, 0.0f, 0.0f );

		if ( tinting_draw ( report, on, one, 0, pixels, 1 ) )
			tinting_same ( report, "a square", pixels );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_runs_smoothly_between_points ( check& report ) {

	materials_case one;
	models::model square;
	stock::list < uint8_t > pixels;
	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	const float blue [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	gpu::device on = reference_device_open ( report );

	tinting_square ( -0.5f, 0.5f, square );
	tinting_hues ( square, red, blue );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( tinting_save ( one, "two.glb", square ), "a square of two colors is written" ) ) {

		one.items.push ( graphics::mesh_item ( ) );
		tinting_thing ( one, 0, "two.glb", 2.0f, 0.0f, 0.0f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			for ( int32_t x = 8; x < MATERIALS_TEST_SIZE; x += 16 ) {

				double share = ( x + 0.5 ) / MATERIALS_TEST_SIZE;
				int32_t first = static_cast < int32_t > ( image::linear_to_srgb ( 1.0 - share ) * 255.0 + 0.5 );
				int32_t last = static_cast < int32_t > ( image::linear_to_srgb ( share ) * 255.0 + 0.5 );
				stock::writer said;

				said.add ( "between a red and a blue point the light of both is mixed, here to " ).number ( first ).add ( " and " ).number ( last ).letter ( ':' );
				materials_say_a_pixel ( pixels, x, said );
				report.expect ( materials_near ( pixels, x, first, 0, last, 2 ), said.get ( ) );

			}

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_cuts_holes_and_their_shadows ( check& report ) {

	materials_case one;
	models::model square;
	models::model half;
	stock::list < uint8_t > pixels [ 3 ];
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float clear [ 4 ] = { 1.0f, 1.0f, 1.0f, 0.0f };
	const char* files [ 3 ] = { "cut.glb", "half.glb", "full.glb" };
	gpu::device on = reference_device_open ( report );

	tinting_square ( -0.5f, 0.0f, half );
	tinting_square ( -0.5f, 0.5f, square );
	half.parts [ 0 ].color [ 0 ] = 0.1f;
	square.parts [ 0 ].color [ 0 ] = 0.1f;

	bool written = gpu::device_valid ( on ) && materials_begin ( report, one ) && tinting_save ( one, "half.glb", half ) && tinting_save ( one, "full.glb", square );

	tinting_hues ( square, white, clear );
	square.parts [ 0 ].cutout = 0.5f;
	written = written && tinting_save ( one, "cut.glb", square );

	if ( report.expect ( written, "a whole square, half of one, and one that is clear on its right are written" ) ) {

		one.light.output = MESH_OUTPUT_LIT;
		one.light.sun [ 0 ] = -0.3f;
		one.light.sun_shadows = true;
		one.light.shadow_reach = 10.0f;
		one.light.rings = 1;
		one.items.push ( materials_pane ( "", 4.0f, -1.0f ) );
		one.items.push ( graphics::mesh_item ( ) );

		bool drawn = true;

		for ( int32_t i = 0; drawn && i < 3; i++ ) {

			tinting_thing ( one, 1, files [ i ], 1.0f, 0.0f, 0.0f );
			drawn = materials_draw ( report, on, one, pixels [ i ] );

		}

		if ( drawn ) {

			int32_t off = bending_differ ( pixels [ 0 ], pixels [ 1 ], 8 );
			int32_t apart = bending_differ ( pixels [ 0 ], pixels [ 2 ], 8 );

			report.expect ( off <= MATERIALS_TEST_SIZE, stock::writer ( ).add ( "a square that turns clear at its middle looks like half a square, shadow included, in all but " ).number ( off ).add ( " pixels" ).get ( ) );
			report.expect ( apart > off * 4 + 200, stock::writer ( ).add ( "and unlike a whole one in " ).number ( apart ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_stays_on_a_model_bent_by_bones ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ TINTING_COUNT ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( tinting_arm ( one ), "three arms are written" ) ) {

		one.light.output = MESH_OUTPUT_LIT;
		one.items.push ( graphics::mesh_item ( ) );
		tinting_thing ( one, 0, "tinted.glb", 1.0f, -1.0f, 0.0f );
		one.items [ 0 ].animated = true;
		one.items [ 0 ].clip = stock::text ( "Bend" );
		one.items [ 0 ].clip_time = 1.0f;
		one.items [ 0 ].loop = false;

		if ( tinting_draw ( report, on, one, 0, pixels, 1 ) )
			tinting_same ( report, "a bent arm", pixels );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_shows_in_traced_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ TINTING_COUNT ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( tinting_arm ( one ), "three arms are written" ) ) {

		for ( float& light : one.light.ambient )
			light = 1.0f;

		for ( int32_t bent = 0; bent < 2; bent++ ) {

			tinting_thing ( one, 1, "tinted.glb", 1.0f, -1.0f, 4.0f );
			one.items [ 1 ].animated = bent == 1;
			one.items [ 1 ].clip = stock::text ( bent == 1 ? "Bend" : "" );
			one.items [ 1 ].clip_time = 1.0f;
			one.items [ 1 ].loop = false;

			if ( tinting_draw ( report, on, one, 1, pixels, TINTING_FRAMES ) )
				tinting_same ( report, bent == 1 ? "a bent arm in a mirror" : "an arm in a mirror", pixels );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_colors_light_thrown_in_mirrors ( check& report ) {

	materials_case one;
	models::model ground;
	stock::list < uint8_t > pixels [ TINTING_COUNT ];
	gpu::device on = reference_device_open ( report );

	tinting_square ( -0.5f, 0.5f, ground );

	if ( gpu::device_valid ( on ) && traced_thrown_scene ( report, one ) && report.expect ( tinting_files ( one, ground ), "three grounds are written" ) ) {

		traced_thrown_by ( one, true );

		if ( tinting_draw ( report, on, one, 2, pixels, TINTING_FRAMES ) )
			tinting_same ( report, "a sign in a mirror, lit by ground outside the picture", pixels );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_reaches_the_code_of_a_material ( check& report ) {

	materials_case one;
	models::model square;
	stock::list < uint8_t > pixels;
	const float hue [ 4 ] = { 1.0f, 0.5f, 0.0f, 1.0f };
	const char* code = "surface paint ( surface made, surface_place at ) {\n\tmade.color.rgb = at.tint.bgr;\n\treturn made;\n}\n";
	gpu::device on = reference_device_open ( report );

	tinting_square ( -0.5f, 0.5f, square );
	tinting_hues ( square, hue, hue );

	bool written = gpu::device_valid ( on ) && materials_begin ( report, one ) && tinting_save ( one, "hue.glb", square ) && materials_write ( one, "swap.shade", code ) && materials_write ( one, "one.material", "lathe material 1\ncode \"swap.shade\"\n" );

	if ( report.expect ( written, "an orange square and a material that swaps red and blue are written" ) ) {

		one.items.push ( graphics::mesh_item ( ) );
		tinting_thing ( one, 0, "hue.glb", 2.0f, 0.0f, 0.0f );
		one.items [ 0 ].material = stock::name ( "one.material" );

		if ( materials_draw ( report, on, one, pixels ) ) {

			stock::writer said;

			said.add ( "the material's code reads the point's own color and shows it swapped:" );
			materials_say_a_pixel ( pixels, 32, said );
			report.expect ( materials_near ( pixels, 32, 0, 188, 255, 2 ), said.get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::tinting_shows_in_stills ( check& report ) {

	materials_case one;
	stills_case still;
	models::model square;
	image::picture made [ TINTING_COUNT ];
	const char* files [ TINTING_COUNT ] = { "tinted.glb", "whole.glb", "bare.glb" };
	stock::vector3 middle [ TINTING_COUNT ];

	tinting_square ( -0.5f, 0.5f, square );

	if ( materials_begin ( report, one ) && report.expect ( tinting_files ( one, square ), "three squares are written" ) ) {

		bool fine = true;

		still.root = one.root;
		stills_look ( still.view, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f } );
		stills_even_sky ( still.view );

		for ( int32_t i = 0; fine && i < TINTING_COUNT; i++ ) {

			still.view.items.clear ( );
			still.view.items.push ( graphics::mesh_item ( ) ).file = stock::text ( files [ i ] );
			stills_add ( still.view, graphics::solid::CUBE, { 0.0f, 0.0f, -3.0f }, { 0.1f, 0.1f, 0.1f }, { 1.0f, 1.0f, 1.0f } );
			fine = stills_trace ( report, still, 16, 2, made [ i ] );
			middle [ i ] = fine ? stills_middle ( made [ i ], STILLS_TEST_SIZE / 2, STILLS_TEST_SIZE / 2, 4 ) : stock::vector3 ( );

		}

		if ( fine ) {

			float off = stock::length ( middle [ 0 ] - middle [ 1 ] );

			report.expect ( off < 0.002f && middle [ 0 ].x > 0.1f, stock::writer ( ).add ( "a still of colored points is within " ).fixed ( off, 5 ).add ( " of one with that color in its material" ).get ( ) );
			report.expect ( stock::length ( middle [ 0 ] - middle [ 2 ] ) > 0.1f, "and unlike one without" );

		}

	}

	os::folder_remove_tree ( one.root );

}

void tests::tinting_shows_in_tiles ( check& report ) {

	materials_case one;
	models::model square;
	image::picture made [ TINTING_COUNT ];
	const char* files [ TINTING_COUNT ] = { "tinted.glb", "whole.glb", "bare.glb" };
	stock::list < stock::text > uses;
	stock::text why;
	bool fine = true;
	int32_t off = 0;
	int32_t apart = 0;

	tinting_square ( -0.5f, 0.5f, square );

	if ( materials_begin ( report, one ) && report.expect ( tinting_files ( one, square ), "three squares are written" ) ) {

		for ( int32_t i = 0; fine && i < TINTING_COUNT; i++ )
			fine = graphics::glimpses_make ( stock::path_join ( one.root, files [ i ] ), 64, made [ i ], why, uses );

		for ( int64_t i = 0; fine && i < made [ 0 ].bytes ( ); i++ ) {

			off = stock::max ( off, stock::abs ( made [ 0 ].pixels [ i ] - made [ 1 ].pixels [ i ] ) );
			apart = stock::max ( apart, stock::abs ( made [ 0 ].pixels [ i ] - made [ 2 ].pixels [ i ] ) );

		}

		report.expect ( fine && off <= 1 && apart > 40, stock::writer ( ).add ( "the tile of a model with colored points is within " ).number ( off ).add ( " of 255 of one with that color in its material, and up to " ).number ( apart ).add ( " from one without" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::tinting_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && traced_begin ( report, one ) && report.expect ( tinting_arm ( one ), "the arms are written" );

	if ( drawn ) {

		for ( float& light : one.light.ambient )
			light = 1.0f;

		one.items.push ( graphics::mesh_item ( ) );
		tinting_thing ( one, 1, "tinted.glb", 1.0f, -1.0f, 4.0f );
		tinting_thing ( one, 2, "tinted.glb", 0.5f, -0.5f, 0.5f );
		one.items [ 1 ].animated = true;
		one.items [ 1 ].clip = stock::text ( "Bend" );
		one.items [ 1 ].clip_time = 1.0f;
		one.items [ 1 ].loop = false;

	}

	drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ], TINTING_FRAMES );
	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "tinting_matches_on_the_graphics_card", report, session ) ) {

		bool traces = gpu::device_features ( session.device ).ray_tracing;

		drawn = !traces || materials_draw ( report, session.device, one, pixels [ 1 ], TINTING_FRAMES );
		gpu_end ( session );

		int32_t off = traces && drawn ? bending_differ ( pixels [ 0 ], pixels [ 1 ], 4 ) : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 100, stock::writer ( ).add ( "arms with colored points, one of them bent and in a mirror, are within 4 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::tinting_tests ( suite& into ) {

	into.add ( "tinting_multiplies_the_color_of_a_model", tinting_multiplies_the_color_of_a_model );
	into.add ( "tinting_runs_smoothly_between_points", tinting_runs_smoothly_between_points );
	into.add ( "tinting_cuts_holes_and_their_shadows", tinting_cuts_holes_and_their_shadows );
	into.add ( "tinting_stays_on_a_model_bent_by_bones", tinting_stays_on_a_model_bent_by_bones );
	into.add ( "tinting_shows_in_traced_mirrors", tinting_shows_in_traced_mirrors );
	into.add ( "tinting_colors_light_thrown_in_mirrors", tinting_colors_light_thrown_in_mirrors );
	into.add ( "tinting_reaches_the_code_of_a_material", tinting_reaches_the_code_of_a_material );
	into.add ( "tinting_shows_in_stills", tinting_shows_in_stills );
	into.add ( "tinting_shows_in_tiles", tinting_shows_in_tiles );
	into.add ( "tinting_matches_on_the_graphics_card", tinting_matches_on_the_graphics_card );

}