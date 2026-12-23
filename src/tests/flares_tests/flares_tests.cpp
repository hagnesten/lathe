#include "tests/flares_tests/flares_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/flaring/flaring.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"

bool tests::flares_begin ( check& report, materials_case& one ) {

	bool written = materials_begin ( report, one ) && materials_write ( one, "black.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\n" ) && materials_write ( one, "lamp.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 8\n" );

	one.light.output = MESH_OUTPUT_LIT;

	for ( int32_t c = 0; c < 3; c++ ) {

		one.light.sun_color [ c ] = 0.0f;
		one.light.ambient [ c ] = 0.0f;

	}

	return report.expect ( written, "a black and a glowing material are written" );

}

graphics::flare_item tests::flares_plain ( float across, float up, float away ) {

	graphics::flare_item made;

	made.position [ 0 ] = across;
	made.position [ 1 ] = up;
	made.position [ 2 ] = away;
	made.ghosts = 0;

	return made;

}

int32_t tests::flares_red ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y ) {

	return pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 ];

}

void tests::flares_glow_where_the_light_is ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && flares_begin ( report, one ) ) {

		one.flares.push ( flares_plain ( 0.5f, 0.5f, 0.0f ) );

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t brightest = 0;

			for ( int32_t i = 1; i < MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE; i++ )
				brightest = pixels [ i * 4 ] > pixels [ brightest * 4 ] ? i : brightest;

			int32_t x = brightest % MATERIALS_TEST_SIZE;
			int32_t y = brightest / MATERIALS_TEST_SIZE;

			report.expect ( x >= 47 && x <= 48 && y >= 15 && y <= 16, stock::writer ( ).add ( "a light half a meter right and up glows most at 48 16 of 64: " ).number ( x ).letter ( ' ' ).number ( y ).get ( ) );
			report.expect ( stock::abs ( flares_red ( pixels, 57, 15 ) - 99 ) <= 6, stock::writer ( ).add ( "halfway out the glow is an eighth of white, 99: " ).number ( flares_red ( pixels, 57, 15 ) ).get ( ) );
			report.expect ( flares_red ( pixels, 32, 40 ) == 0, "and nothing is lit past its edge" );

		}

		one.flares [ 0 ].streak = 20.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 16, 15 ) > 60 && flares_red ( pixels, 16, 12 ) == 0 && flares_red ( pixels, 48, 50 ) == 0, "a streak runs level through it" );

		one.flares [ 0 ].turn = 90.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 48, 48 ) > 60 && flares_red ( pixels, 16, 15 ) == 0, "or upright, turned by 90 degrees" );

		one.flares [ 0 ].position [ 2 ] = 5.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 48, 15 ) == 0 && flares_red ( pixels, 16, 48 ) == 0, "a light behind the camera draws none" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::flares_lie_through_the_middle ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && flares_begin ( report, one ) ) {

		one.flares.push ( flares_plain ( 0.75f, 0.0f, 0.0f ) );

		bool drawn = materials_draw ( report, on, one, pixels [ 0 ] );

		one.flares [ 0 ].ghosts = 3;
		drawn = drawn && materials_draw ( report, on, one, pixels [ 1 ] );

		if ( drawn ) {

			int32_t first = 0;
			int32_t off = 0;

			for ( int32_t y = 0; y < MATERIALS_TEST_SIZE; y++ )
				for ( int32_t x = 0; x < MATERIALS_TEST_SIZE; x++ )
					off += flares_red ( pixels [ 1 ], x, y ) != flares_red ( pixels [ 0 ], x, y ) && ( y < 25 || y > 38 ) ? 1 : 0;

			while ( first < MATERIALS_TEST_SIZE && flares_red ( pixels [ 1 ], first, 32 ) == flares_red ( pixels [ 0 ], first, 32 ) )
				first++;

			report.expect ( off == 0 && first >= 19 && first <= 21, stock::writer ( ).add ( "a light 24 pixels right of the middle has its farthest disc, 5 wide, 7.2 left of it: it starts at " ).number ( first ).add ( " for 20" ).get ( ) );

		}

		one.flares [ 0 ].position [ 0 ] = 1.1f;

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) )
			report.expect ( flares_red ( pixels [ 0 ], 63, 32 ) > 0, "a light just outside the picture still flares" );

		one.flares [ 0 ].position [ 0 ] = 1.4f;

		if ( materials_draw ( report, on, one, pixels [ 0 ] ) )
			report.expect ( flares_red ( pixels [ 0 ], 63, 32 ) == 0, "and one farther out does not" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::flares_hide_behind_things ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && flares_begin ( report, one ) ) {

		one.flares.push ( flares_plain ( 0.0f, 0.0f, -1.0f ) );
		one.items.push ( materials_pane ( "black.material", 0.5f, 0.0f ) );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 32, 32 ) == 0, "a pane in front of the light hides its flare" );

		one.flares [ 0 ].near = 1.5f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 32, 32 ) > 240, "unless it is nearer to the light than the flare allows for" );

		one.flares [ 0 ].near = 0.0f;
		one.flares [ 0 ].sun = true;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 32, 32 ) == 0, "it hides the sun too" );

		one.items [ 0 ].model [ 12 ] = 0.6f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 32, 32 ) > 200, "and lets it show against the open sky beside it" );

		one.items [ 0 ].model [ 12 ] = 0.25f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( stock::abs ( flares_red ( pixels, 30, 32 ) - 160 ) < 40, stock::writer ( ).add ( "and a pane whose edge crosses the light lets about half through: " ).number ( flares_red ( pixels, 30, 32 ) ).get ( ) );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::flares_come_from_bright_parts ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && flares_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "lamp.material", 0.15f, 0.0f ) );
		one.items [ 0 ].model [ 12 ] = 0.35f;
		one.flare.on = true;
		one.flare.ghosts = 3;
		one.flare.halo = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 15, 32 ) > 20 && flares_red ( pixels, 60, 60 ) < 5, stock::writer ( ).add ( "a bright patch right of the middle shows again left of it, " ).number ( flares_red ( pixels, 15, 32 ) ).add ( ", and not in the corner, " ).number ( flares_red ( pixels, 60, 60 ) ).get ( ) );

		one.flare.threshold = 20.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( flares_red ( pixels, 15, 32 ) == 0 && flares_red ( pixels, 43, 32 ) == 255, "and not when it is below what must be reached" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::flares_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	stock::list < graphics::flare_item > found;
	graphics::flare_screen screen;
	lathe::camera_3d lens;
	lathe::light_3d light;
	lathe::flare_3d flare;
	const double place [ 3 ] = { 0.0, 0.0, -4.0 };

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	world::entity lamp = world::world_create ( game );

	light.kind = lathe::LIGHT_3D_SPOT;
	light.cone = 60.0f;
	light.inner = 40.0f;
	light.color = { 1.0f, 0.0f, 0.0f, 1.0f };
	light.intensity = 5.0f;
	flare.strength = 2.0f;
	flare.ghosts = 40;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.light_3d ), &light, sizeof ( light ) );
	stock::bytes_copy ( world::world_add ( game, lamp, game.types.flare_3d ), &flare, sizeof ( flare ) );
	eye.camera = world::scene_key ( game, camera ) + 1;
	play::flaring_gather ( game, eye, found, screen );
	report.expect ( found.empty ( ) && !screen.on, "a spot light turned away does not flare" );

	stock::quaternion back = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float );

	stock::bytes_copy ( world::world_add ( game, lamp, game.types.rotation ), &back, 16 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.flare_3d ), &flare, sizeof ( flare ) );
	play::flaring_gather ( game, eye, found, screen );
	report.expect ( found.count ( ) == 1 && found [ 0 ].position [ 2 ] == -4.0f && found [ 0 ].color [ 0 ] == 2.0f && found [ 0 ].color [ 1 ] == 0.0f && found [ 0 ].ghosts == FLARES_GHOSTS, "turned to the camera it does, in its own hue whatever its intensity, with no more discs than there are" );
	report.expect ( screen.on && screen.color [ 0 ] == 2.0f, "and the camera's own makes flares of what is bright" );

	stock::quaternion aside = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float - 25.0f * stock::pi_float / 180.0f );

	stock::bytes_copy ( world::world_write ( game, lamp, game.types.rotation ), &aside, 16 );
	found.clear ( );
	play::flaring_gather ( game, eye, found, screen );
	report.expect ( found.count ( ) == 1 && stock::abs ( found [ 0 ].color [ 0 ] - 1.098f ) < 0.01f, "25 degrees aside, between a cone of 40 and one of 60, it is ( cos 25 - cos 30 ) / ( cos 20 - cos 30 ) as bright" );

	graphics::scene_keep kept;

	for ( int32_t frame = 0; frame < 3; frame++ )
		play::drawing_scene_view ( game, eye, 1.0f, kept );

	report.expect ( kept.view.flares.count ( ) == 1 && kept.view.flare.on, "a view kept from frame to frame has each flare once" );
	world::world_remove ( game, camera, game.types.flare_3d );
	play::drawing_scene_view ( game, eye, 1.0f, kept );
	report.expect ( !kept.view.flare.on, "and forgets the camera's own when it is taken away" );

}

void tests::flares_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && flares_begin ( report, one );

	if ( drawn ) {

		graphics::flare_item flare = flares_plain ( 0.4f, 0.3f, -1.0f );

		flare.ghosts = FLARES_GHOSTS;
		flare.halo = 0.4f;
		flare.streak = 0.6f;
		flare.turn = 20.0f;
		flare.fringe = 1.0f;
		one.flares.push ( flare );
		one.flare.on = true;
		one.flare.halo = 0.3f;
		one.flare.fringe = 1.0f;
		one.items.push ( materials_pane ( "lamp.material", 0.15f, 0.0f ) );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "flares_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "flares of a light and of the picture are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::flares_tests ( suite& into ) {

	into.add ( "flares_glow_where_the_light_is", flares_glow_where_the_light_is );
	into.add ( "flares_lie_through_the_middle", flares_lie_through_the_middle );
	into.add ( "flares_hide_behind_things", flares_hide_behind_things );
	into.add ( "flares_come_from_bright_parts", flares_come_from_bright_parts );
	into.add ( "flares_come_from_the_components", flares_come_from_the_components );
	into.add ( "flares_match_on_the_graphics_card", flares_match_on_the_graphics_card );

}