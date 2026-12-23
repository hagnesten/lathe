#include "tests/decals_tests/decals_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/decals/decals.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/world/world.h"

bool tests::decals_begin ( check& report, materials_case& one ) {

	return materials_begin ( report, one ) && report.expect ( materials_write ( one, "blue.material", "lathe material 1\ncolor 0 0 1 1\nrough 1\n" ), "a blue material is written" );

}

graphics::decal_item tests::decals_red ( float across, float up, float deep ) {

	graphics::decal_item made;

	made.model [ 0 ] = across;
	made.model [ 5 ] = up;
	made.model [ 10 ] = deep;
	made.color [ 1 ] = 0.0f;
	made.color [ 2 ] = 0.0f;
	made.soft = 0.0f;

	return made;

}

void tests::decals_say ( check& report, const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t red, int32_t green, int32_t blue, const char* what ) {

	const uint8_t* at = pixels.data ( ) + ( y * MATERIALS_TEST_SIZE + x ) * 4;

	report.expect ( stock::abs ( at [ 0 ] - red ) <= 1 && stock::abs ( at [ 1 ] - green ) <= 1 && stock::abs ( at [ 2 ] - blue ) <= 1, stock::writer ( ).add ( what ).add ( ": " ).number ( at [ 0 ] ).add ( " " ).number ( at [ 1 ] ).add ( " " ).number ( at [ 2 ] ).get ( ) );

}

void tests::decals_cover_what_is_inside_their_box ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && decals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "blue.material", 4.0f, 0.0f ) );
		one.decals.push ( decals_red ( 1.0f, 0.5f, 0.4f ) );

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t covered = 0;

			for ( int32_t i = 0; i < pixels.count ( ); i += 4 )
				covered += pixels [ i ] > 127 ? 1 : 0;

			report.expect ( covered == 32 * 16, stock::writer ( ).add ( "a decal of 1 by 0.5 m covers 32 by 16 pixels of 1/32 m: " ).number ( covered ).get ( ) );
			decals_say ( report, pixels, 16, 24, 255, 0, 0, "its first corner is red" );
			decals_say ( report, pixels, 15, 24, 0, 0, 255, "and the wall beside it stays blue" );

		}

		one.items [ 0 ] = materials_pane ( "blue.material", 4.0f, -1.0f );
		one.items.push ( materials_pane ( "blue.material", 1.0f, 0.0f ) );
		one.items [ 1 ].model [ 12 ] = -0.5f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			decals_say ( report, pixels, 28, 32, 255, 0, 0, "what stands inside the box is covered" );
			decals_say ( report, pixels, 36, 32, 0, 0, 255, "a wall a meter behind it is not" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::decals_fade_with_depth_and_angle ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && decals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "blue.material", 4.0f, -0.005f ) );
		one.decals.push ( decals_red ( 1.0f, 1.0f, 0.4f ) );
		one.decals [ 0 ].soft = 1.0f;
		one.decals [ 0 ].model [ 14 ] = 0.1f;

		if ( materials_draw ( report, on, one, pixels ) )
			decals_say ( report, pixels, 32, 32, 188, 0, 188, "half way from the middle to the end of its depth a fully soft decal is half there" );

		stock::matrix4 tilted = stock::rotation_y ( stock::pi_float / 3.0f ) * stock::scaling ( { 4.0f, 4.0f, 0.01f } );

		stock::bytes_copy ( one.items [ 0 ].model, &tilted, 64 );
		one.decals [ 0 ] = decals_red ( 1.0f, 1.0f, 2.0f );
		one.decals [ 0 ].turn = 59.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			decals_say ( report, pixels, 32, 32, 0, 0, 255, "a wall turned by 60 degrees stays bare when the limit is 59" );

		one.decals [ 0 ].turn = 61.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			decals_say ( report, pixels, 32, 32, 255, 0, 0, "and is covered when it is 61" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::decals_lie_in_order_and_the_right_way_round ( check& report ) {

	const uint8_t green [ 4 ] = { 0, 255, 0, 255 };
	const uint8_t white [ 4 ] = { 255, 255, 255, 255 };
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && decals_begin ( report, one ) && report.expect ( materials_picture ( one, "halves.tga", "aabb", green, white ), "a picture of two halves is written" ) ) {

		graphics::decal_item halves = decals_red ( 1.0f, 1.0f, 0.4f );

		halves.color [ 1 ] = 1.0f;
		halves.color [ 2 ] = 1.0f;
		halves.picture = stock::name ( "halves.tga" );
		one.items.push ( materials_pane ( "blue.material", 4.0f, 0.0f ) );
		one.decals.push ( decals_red ( 0.5f, 0.5f, 0.4f ) );
		one.decals.push ( halves );
		one.decals [ 0 ].order = 1;

		if ( materials_draw ( report, on, one, pixels ) ) {

			decals_say ( report, pixels, 20, 32, 0, 255, 0, "the left of the picture is on the left" );
			decals_say ( report, pixels, 44, 32, 255, 255, 255, "and its right on the right, with nothing of the left around the edge" );
			decals_say ( report, pixels, 32, 32, 255, 0, 0, "the decal of the higher order is on top though it comes first" );

		}

		one.decals [ 0 ].order = -1;
		one.decals [ 1 ].model [ 0 ] = -1.0f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			decals_say ( report, pixels, 20, 32, 255, 255, 255, "a mirrored entity mirrors the picture" );
			decals_say ( report, pixels, 26, 32, 255, 255, 255, "and the lower order is hidden" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::decals_keep_the_smooth_normals_under_them ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && decals_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "blue.material", 1.0f, 0.0f ) );
		one.items [ 0 ].shape = graphics::solid::SPHERE;
		one.items [ 0 ].model [ 10 ] = 1.0f;
		one.light.output = MESH_OUTPUT_NORMAL;

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		one.decals.push ( decals_red ( 4.0f, 4.0f, 4.0f ) );
		one.decals [ 0 ].turn = 89.0f;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );

		if ( drawn ) {

			int32_t most = 0;

			for ( int32_t y = 0; y < MATERIALS_TEST_SIZE; y++ )
				for ( int32_t x = 0; x < MATERIALS_TEST_SIZE; x++ )
					for ( int32_t c = 0; c < 3 && ( x - 32 ) * ( x - 32 ) + ( y - 32 ) * ( y - 32 ) < 14 * 14; c++ )
						most = stock::max ( most, stock::abs ( pixels [ 0 ] [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + c ] - pixels [ 1 ] [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + c ] ) );

			report.expect ( most <= 2, stock::writer ( ).add ( "a decal over a ball has the ball's own smooth normals within 2 of 255: " ).number ( most ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::decals_wear_materials_with_code ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && decals_begin ( report, one ) && report.expect ( materials_write ( one, "stripe.shade", "surface paint ( surface given, surface_place at ) {\n\tsurface made = given;\n\tmade.color = float4 ( at.own.x, 1.0, 0.0, at.uv.x < 0.5 ? 1.0 : 0.0 );\n\treturn made;\n}\n" ) && materials_write ( one, "stripe.material", "lathe material 1\ncode \"stripe.shade\"\nblend see_through\n" ), "a material with code is written" ) ) {

		one.items.push ( materials_pane ( "blue.material", 4.0f, 0.0f ) );
		one.decals.push ( decals_red ( 1.0f, 1.0f, 0.4f ) );
		one.decals [ 0 ].material = stock::name ( "stripe.material" );
		one.decals [ 0 ].own [ 0 ] = 1.0f;

		if ( materials_draw ( report, on, one, pixels, 2 ) ) {

			decals_say ( report, pixels, 20, 32, 255, 255, 0, "the material's code gives the color, from the entity's own number" );
			decals_say ( report, pixels, 44, 32, 0, 0, 255, "and says where nothing is laid" );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::decals_follow_their_component ( check& report ) {

	world::world game;
	stock::list < graphics::decal_item > made;
	const double place [ 3 ] = { 100.0, 2.0, -40.0 };
	lathe::decal_3d decal;

	world::world_start ( game );

	world::entity one = world::world_create ( game );

	decal.size = { 2.0f, 3.0f, 0.5f };
	decal.order = 4;
	decal.rough = 0.3f;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, sizeof ( place ) );
	stock::bytes_copy ( world::world_add ( game, one, game.types.decal_3d ), &decal, sizeof ( decal ) );
	play::decals_gather ( game, { 100.0, 0.0, -38.0 }, LATHE_LAYERS_ALL, made );
	report.expect ( made.count ( ) == 1 && made [ 0 ].model [ 0 ] == 2.0f && made [ 0 ].model [ 5 ] == 3.0f && made [ 0 ].model [ 10 ] == 0.5f && made [ 0 ].model [ 13 ] == 2.0f && made [ 0 ].model [ 14 ] == -2.0f, "the box is as large as its size and stands where its entity does" );
	report.expect ( made.count ( ) == 1 && made [ 0 ].order == 4 && made [ 0 ].rough == 0.3f && made [ 0 ].turn == 75.0f && made [ 0 ].layers == 1, "with the component's order, roughness and angle" );

	made.clear ( );
	play::decals_gather ( game, { 100.0, 0.0, -38.0 }, 2, made );
	report.expect ( made.empty ( ), "a camera that leaves out its layer does not lay it" );

}

void tests::decals_match_on_the_graphics_card ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu_session session;

	if ( !decals_begin ( report, one ) )
		return;

	one.items.push ( materials_pane ( "blue.material", 1.6f, 0.0f ) );
	one.items [ 0 ].shape = graphics::solid::SPHERE;
	one.items [ 0 ].model [ 10 ] = 1.6f;
	one.light.output = MESH_OUTPUT_LIT;
	one.decals.push ( decals_red ( 1.0f, 1.0f, 4.0f ) );
	one.decals [ 0 ].soft = 0.5f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && materials_draw ( report, on, one, pixels [ 0 ] );

	gpu::device_close ( on );
	one.frame = 0;

	if ( drawn && gpu_begin ( "decals_match_on_the_graphics_card", report, session ) ) {

		if ( materials_draw ( report, session.device, one, pixels [ 1 ] ) ) {

			int32_t apart = 0;

			for ( int32_t i = 0; i < pixels [ 0 ].count ( ); i++ )
				apart += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

			report.expect ( apart * 200 < pixels [ 0 ].count ( ), stock::writer ( ).add ( "the graphics card shows the same within 3 of 255 but for " ).number ( apart ).add ( " of " ).number ( pixels [ 0 ].count ( ) ).add ( " values" ).get ( ) );

		}

		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::decals_tests ( suite& into ) {

	into.add ( "decals_cover_what_is_inside_their_box", decals_cover_what_is_inside_their_box );
	into.add ( "decals_fade_with_depth_and_angle", decals_fade_with_depth_and_angle );
	into.add ( "decals_lie_in_order_and_the_right_way_round", decals_lie_in_order_and_the_right_way_round );
	into.add ( "decals_keep_the_smooth_normals_under_them", decals_keep_the_smooth_normals_under_them );
	into.add ( "decals_wear_materials_with_code", decals_wear_materials_with_code );
	into.add ( "decals_follow_their_component", decals_follow_their_component );
	into.add ( "decals_match_on_the_graphics_card", decals_match_on_the_graphics_card );

}