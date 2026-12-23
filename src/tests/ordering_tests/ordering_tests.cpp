#include "tests/ordering_tests/ordering_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"

#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/solids/solids.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::ordering_begin ( check& report, materials_case& one ) {

	bool written = materials_begin ( report, one ) && materials_write ( one, "red.material", "lathe material 1\ncolor 1 0 0 0.5\nblend see_through\n" ) && materials_write ( one, "blue.material", "lathe material 1\ncolor 0 0 1 0.5\nblend see_through\n" ) && materials_write ( one, "white.material", "lathe material 1\n" );

	return report.expect ( written, "two see-through materials and a solid one are written" );

}

graphics::mesh_item tests::ordering_turned ( const char* material, float turn ) {

	graphics::mesh_item made = materials_pane ( material, 1.4f, 0.0f );
	stock::matrix4 place = stock::rotation ( stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, turn ) ) * stock::scaling ( { 1.4f, 1.4f, 0.002f } );

	stock::bytes_copy ( made.model, &place, 64 );

	return made;

}

void tests::ordering_mixes_panes_by_how_near_they_are ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 3 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && ordering_begin ( report, one ) ) {

		one.see_through = POST_MIXED;
		one.items.push ( materials_pane ( "white.material", 4.0f, -2.0f ) );
		one.items.push ( materials_pane ( "red.material", 1.0f, 1.0f ) );
		one.items.push ( materials_pane ( "blue.material", 2.0f, -1.0f ) );

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		stock::swap ( one.items [ 1 ], one.items [ 2 ] );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );
		one.anti_aliasing = POST_ALIASED;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 2 ] );

		for ( int32_t i = 0; drawn && i < 3; i++ ) {

			stock::writer said;

			said.add ( i == 0 ? "a red pane 2 m away counts eight times a blue one 4 m away, both let half by, and a quarter of the white wall shows: 245 137 156, " : i == 1 ? "whichever is given first, " : "and the same with one sample a pixel, " );
			materials_say_a_pixel ( pixels [ i ], 32, said );
			report.expect ( materials_near ( pixels [ i ], 32, 245, 137, 156, 2 ), said.get ( ) );

		}

		report.expect ( materials_apart ( pixels [ 0 ], pixels [ 1 ] ) <= 1, "the order they are given in changes nothing but the last rounding" );
		one.items [ 0 ] = materials_pane ( "white.material", 4.0f, 1.5f );
		drawn = drawn && materials_draw ( report, on, one, pixels [ 0 ] );
		report.expect ( drawn && materials_near ( pixels [ 0 ], 32, 255, 255, 255, 0 ), "and a wall in front of them hides them" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::ordering_lets_crossing_panes_cross ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && ordering_begin ( report, one ) ) {

		one.items.push ( ordering_turned ( "red.material", 0.7f ) );
		one.items.push ( ordering_turned ( "blue.material", -0.7f ) );

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		one.see_through = POST_MIXED;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );

		if ( drawn ) {

			const uint8_t* rows [ 2 ] = { pixels [ 0 ].data ( ) + 32 * MATERIALS_TEST_SIZE * 4, pixels [ 1 ].data ( ) + 32 * MATERIALS_TEST_SIZE * 4 };
			int32_t off = 0;

			for ( int32_t x = 18; x < 46; x++ )
				off = stock::max ( off, stock::abs ( rows [ 1 ] [ x * 4 ] - rows [ 1 ] [ ( 63 - x ) * 4 + 2 ] ) );

			report.expect ( stock::abs ( rows [ 0 ] [ 20 * 4 ] - rows [ 0 ] [ 43 * 4 ] ) <= 1, "drawn one by one, one of two crossing panes lies over the other on both sides" );
			report.expect ( stock::abs ( rows [ 1 ] [ 20 * 4 ] - rows [ 1 ] [ 43 * 4 ] ) > 30 && off <= 2, stock::writer ( ).add ( "mixed, each leads on the side where it is nearer, " ).number ( rows [ 1 ] [ 20 * 4 ] ).add ( " and " ).number ( rows [ 1 ] [ 43 * 4 ] ).add ( " of red, alike within " ).number ( off ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::ordering_follows_the_order_given ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && ordering_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "red.material", 1.0f, 1.0f ) );
		one.items.push ( materials_pane ( "blue.material", 2.0f, -1.0f ) );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 188, 0, 137, 1 ), "the near pane lies over the far one" );

		one.items [ 1 ].order = 1;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 137, 0, 188, 1 ), "until the far one is given a higher number" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::ordering_comes_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::solid_batch kept;
	lathe::camera_3d lens;
	lathe::post_3d post;
	lathe::mesh_3d mesh;
	lathe::order_3d order;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity pane = world::world_create ( game );

	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.post_3d ), &post, sizeof ( post ) );
	stock::bytes_copy ( world::world_add ( game, pane, game.types.mesh_3d ), &mesh, sizeof ( mesh ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.see_through == POST_SORTED, "a camera draws see-through things one by one" );
	post.see_through = lathe::POST_3D_MIXED;
	stock::bytes_copy ( world::world_write ( game, camera, game.types.post_3d ), &post, sizeof ( post ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.see_through == POST_MIXED, "and mixes them when its post_3d says so" );
	play::solids_gather ( game, kept );
	report.expect ( kept.used == 1 && kept.blocks [ 0 ].looks [ 0 ].order == 0 && play::drawing_order ( game, pane ) == 0, "a mesh has no order of its own" );
	order.order = -3;
	stock::bytes_copy ( world::world_add ( game, pane, game.types.order_3d ), &order, sizeof ( order ) );
	play::solids_gather ( game, kept );
	report.expect ( kept.used == 1 && kept.blocks [ 0 ].looks [ 0 ].order == -3 && play::drawing_order ( game, pane ) == -3, "until order_3d gives it one" );

}

void tests::ordering_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && ordering_begin ( report, one );

	if ( drawn ) {

		one.see_through = POST_MIXED;
		one.items.push ( materials_pane ( "white.material", 0.8f, -1.0f ) );
		one.items.push ( ordering_turned ( "red.material", 0.7f ) );
		one.items.push ( ordering_turned ( "blue.material", -0.7f ) );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "ordering_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "two crossing panes in front of a wall are within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::ordering_tests ( suite& into ) {

	into.add ( "ordering_mixes_panes_by_how_near_they_are", ordering_mixes_panes_by_how_near_they_are );
	into.add ( "ordering_lets_crossing_panes_cross", ordering_lets_crossing_panes_cross );
	into.add ( "ordering_follows_the_order_given", ordering_follows_the_order_given );
	into.add ( "ordering_comes_from_the_components", ordering_comes_from_the_components );
	into.add ( "ordering_matches_on_the_graphics_card", ordering_matches_on_the_graphics_card );

}