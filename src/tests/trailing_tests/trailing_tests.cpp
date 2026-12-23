#include "tests/trailing_tests/trailing_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/trailing/trailing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/world/world.h"

void tests::trailing_lay ( materials_case& one, const lathe::trail_3d& of, float up, float deep ) {

	stock::list < play::trail_point > points;
	graphics::mesh_item item;

	for ( int32_t i = 0; i < 3; i++ ) {

		play::trail_point made;

		made.place = { static_cast < double > ( i ) - 1.0, static_cast < double > ( up ), static_cast < double > ( deep ) };
		made.laid = static_cast < double > ( i ) * 0.5;
		made.starts = i == 0 ? 1 : 0;
		points.push ( made );

	}

	if ( !play::trailing_draw ( of, points, 1.0, { one.eye.x, one.eye.y, one.eye.z }, one.ribbons, item ) )
		return;

	for ( int32_t i = item.ribbon_first; i < one.ribbons.count ( ); i++ )
		one.ribbons [ i ].place [ 2 ] += one.eye.z;

	item.model [ 14 ] += one.eye.z;
	one.items.push ( item );

}

void tests::trailing_lays_and_lets_go ( check& report ) {

	lathe::trail_3d trail;
	stock::list < play::trail_point > points;

	trail.seconds = 1.0f;
	trail.step = 0.25f;

	for ( int32_t i = 0; i <= 160; i++ )
		play::trailing_step ( trail, { i * 0.03125, 0.0, 0.0 }, i / 64.0, points );

	report.expect ( points.count ( ) == 9 && points.back ( ).place.x == 5.0 && points [ 0 ].place.x == 3.0, stock::writer ( ).add ( "at two meters a second, with a corner every quarter meter that stays a second, the last two meters have nine: " ).number ( points.count ( ) ).get ( ) );

	for ( int32_t i = 161; i <= 230; i++ )
		play::trailing_step ( trail, { 5.0, 0.0, 0.0 }, i / 64.0, points );


	stock::list < graphics::ribbon_point > ribbons;
	graphics::mesh_item item;

	report.expect ( points.count ( ) == 1 && points [ 0 ].starts && !play::trailing_draw ( trail, points, 230 / 64.0, { }, ribbons, item ) && ribbons.empty ( ), "and after standing for a second only the one it stands on is left, and nothing is drawn" );
	points.clear ( );
	trail.seconds = 1000.0f;
	trail.step = 0.01f;

	for ( int32_t i = 0; i < 2000; i++ )
		play::trailing_step ( trail, { i * 0.1, 0.0, 0.0 }, 10.0 + i, points );

	report.expect ( points.count ( ) == TRAILING_POINTS_MOST && points.back ( ).laid == 2009.0, "a trail that stays very long keeps its newest 512 corners" );

}

void tests::trailing_stops_and_starts_again ( check& report ) {

	lathe::trail_3d trail;
	stock::list < play::trail_point > points;
	stock::list < graphics::ribbon_point > ribbons;
	graphics::mesh_item item;

	trail.seconds = 100.0f;
	trail.step = 1.0f;
	play::trailing_step ( trail, { 0.0, 0.0, 0.0 }, 0.0, points );
	play::trailing_step ( trail, { 1.0, 0.0, 0.0 }, 1.0, points );
	trail.on = false;
	play::trailing_step ( trail, { 1.5, 0.0, 0.0 }, 2.0, points );
	play::trailing_step ( trail, { 2.5, 0.0, 0.0 }, 3.0, points );
	report.expect ( points.count ( ) == 3 && points [ 2 ].ends && points [ 2 ].place.x == 1.5, "turned off it ends where it is and lays no more" );
	trail.on = true;
	play::trailing_step ( trail, { 3.0, 0.0, 0.0 }, 4.0, points );
	play::trailing_step ( trail, { 4.0, 0.0, 0.0 }, 5.0, points );
	play::trailing_step ( trail, { 50.0, 0.0, 0.0 }, 6.0, points );
	play::trailing_step ( trail, { 51.0, 0.0, 0.0 }, 7.0, points );
	report.expect ( points.count ( ) == 7 && points [ 3 ].starts && points [ 4 ].ends && points [ 5 ].starts, "turned on again, or moved 46 meters at once, it starts anew" );
	play::trailing_draw ( trail, points, 7.0, { }, ribbons, item );
	report.expect ( item.ribbon_count == 4 * RIBBONS_CORNERS, stock::writer ( ).add ( "so seven corners are joined by four pieces: " ).number ( item.ribbon_count / RIBBONS_CORNERS ).get ( ) );

}

void tests::trailing_is_drawn_along_its_way ( check& report ) {

	materials_case one;
	lathe::trail_3d trail;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	trail.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	trail.end_color = { 0.0f, 0.0f, 1.0f, 1.0f };
	trail.width = 0.5f;
	trail.end_width = 0.5f;
	trail.seconds = 1.0f;

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) ) {

		trailing_lay ( one, trail, 0.0f, 0.0f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			const uint8_t* row = pixels.data ( ) + 32 * MATERIALS_TEST_SIZE * 4;
			int32_t tall = 0;

			for ( int32_t y = 0; y < MATERIALS_TEST_SIZE; y++ )
				tall += pixels [ ( y * MATERIALS_TEST_SIZE + 32 ) * 4 ] > 100 ? 1 : 0;

			report.expect ( tall == 16, stock::writer ( ).add ( "a trail half a meter wide is 16 pixels of 1/32 m: " ).number ( tall ).get ( ) );
			report.expect ( row [ 62 * 4 ] > 250 && row [ 62 * 4 + 2 ] < 50 && row [ 1 * 4 ] < 50 && row [ 1 * 4 + 2 ] > 250, "red where it is laid and blue a second behind" );
			report.expect ( stock::abs ( row [ 32 * 4 ] - 188 ) <= 2 && stock::abs ( row [ 32 * 4 + 2 ] - 188 ) <= 2, stock::writer ( ).add ( "and half of each between them, 188 on the screen: " ).number ( row [ 32 * 4 ] ).letter ( ' ' ).number ( row [ 32 * 4 + 2 ] ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::trailing_is_drawn_in_depth_order ( check& report ) {

	materials_case one;
	lathe::trail_3d trail;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	trail.color = trail.end_color = { 1.0f, 0.0f, 0.0f, 0.5f };
	trail.width = trail.end_width = 1.0f;

	if ( gpu::device_valid ( on ) && materials_begin ( report, one ) && report.expect ( materials_write ( one, "blue.material", "lathe material 1\ncolor 0 0 1 1\nrough 1\n" ), "a blue material is written" ) ) {

		one.items.push ( materials_pane ( "blue.material", 1.0f, 0.5f ) );
		one.items [ 0 ].model [ 12 ] = 1.0f;
		one.items.push ( materials_pane ( "blue.material", 1.0f, -0.5f ) );
		one.items [ 1 ].model [ 12 ] = -1.0f;
		trailing_lay ( one, trail, 0.0f, 0.0f );

		if ( materials_draw ( report, on, one, pixels ) ) {

			const uint8_t* row = pixels.data ( ) + 32 * MATERIALS_TEST_SIZE * 4;

			report.expect ( row [ 56 * 4 ] < 20 && row [ 56 * 4 + 2 ] > 250, "a pane in front hides it" );
			report.expect ( stock::abs ( row [ 8 * 4 ] - 188 ) <= 2 && stock::abs ( row [ 8 * 4 + 2 ] - 188 ) <= 2, stock::writer ( ).add ( "and one behind shows half through it, 188: " ).number ( row [ 8 * 4 ] ).letter ( ' ' ).number ( row [ 8 * 4 + 2 ] ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::trailing_follows_an_entity ( check& report ) {

	world::world game;
	lathe::trail_3d trail;
	lathe::tick clock;
	stock::list < graphics::ribbon_point > ribbons;
	stock::list < graphics::mesh_item > items;

	world::world_start ( game );
	clock.step = 1.0 / 50.0;
	trail.step = 0.05f;
	trail.seconds = 10.0f;

	world::entity one = world::world_create ( game );
	double place [ 3 ] = { 1000000.0, 0.0, -5.0 };

	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.trail_3d ), &trail, sizeof ( trail ) );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &clock, sizeof ( clock ) );

	for ( int32_t i = 1; i <= 50; i++ ) {

		clock.number = static_cast < uint64_t > ( i );
		place [ 0 ] += 0.0625;
		stock::bytes_copy ( world::resource_write ( game, game.types.tick ), &clock, sizeof ( clock ) );
		stock::bytes_copy ( world::world_write ( game, one, game.types.position ), place, 24 );
		play::trailing_tick ( game );

	}

	play::trailing_gather ( game, { 1000000.0, 0.0, 0.0 }, LATHE_LAYERS_ALL, ribbons, items );

	if ( !report.expect ( items.count ( ) == 1 && items [ 0 ].ribbon_count == 49 * RIBBONS_CORNERS + RIBBONS_CORNERS, stock::writer ( ).add ( "an entity that moved for fifty ticks a thousand kilometers out has laid fifty corners and its own place: " ).number ( ribbons.count ( ) / RIBBONS_CORNERS ).get ( ) ) )
		return;

	report.expect ( stock::abs ( items [ 0 ].model [ 0 ] - 3.0625f ) < 0.0001f && stock::abs ( ribbons [ 0 ].place [ 0 ] - 0.0625f ) < 0.0001f, stock::writer ( ).add ( "it is 3.0625 m long to the millimeter: " ).fixed ( items [ 0 ].model [ 0 ], 4 ).get ( ) );

	items.clear ( );
	play::trailing_gather ( game, { 1000000.0, 0.0, 0.0 }, 2, ribbons, items );
	report.expect ( items.empty ( ), "a camera that leaves out its layer does not draw it" );

}

void tests::trailing_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	lathe::trail_3d trail;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	trail.color = { 1.0f, 0.5f, 0.1f, 0.9f };
	trail.end_color = { 0.1f, 0.2f, 1.0f, 0.1f };
	trail.width = 0.6f;

	bool drawn = gpu::device_valid ( on ) && materials_begin ( report, one );

	if ( drawn ) {

		trailing_lay ( one, trail, 0.0f, 0.0f );
		trail.add = true;
		trailing_lay ( one, trail, 0.3f, 0.0f );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "trailing_matches_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "the card's trails are within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );
		gpu_end ( session );

	}

	os::folder_remove_tree ( one.root );

}

void tests::trailing_tests ( suite& into ) {

	into.add ( "trailing_lays_and_lets_go", trailing_lays_and_lets_go );
	into.add ( "trailing_stops_and_starts_again", trailing_stops_and_starts_again );
	into.add ( "trailing_is_drawn_along_its_way", trailing_is_drawn_along_its_way );
	into.add ( "trailing_is_drawn_in_depth_order", trailing_is_drawn_in_depth_order );
	into.add ( "trailing_follows_an_entity", trailing_follows_an_entity );
	into.add ( "trailing_matches_on_the_graphics_card", trailing_matches_on_the_graphics_card );

}