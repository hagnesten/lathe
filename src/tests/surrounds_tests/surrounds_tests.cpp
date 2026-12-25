#include "tests/surrounds_tests/surrounds_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "gpu/formats/formats.h"
#include "graphics/offscreen/offscreen.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/surrounding/surrounding.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::surrounds_begin ( check& report, materials_case& one ) {

	if ( !materials_begin ( report, one ) )
		return false;

	bool written = materials_write ( one, "red.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 0 0 1\n" ) && materials_write ( one, "blue.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 0 0 1 1\n" ) && materials_write ( one, "black.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\n" ) && materials_write ( one, "bright.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 4\n" );

	written = written && materials_write ( one, "gray.material", "lathe material 1\ncolor 0.735357 0.735357 0.735357 1\nrough 1\nglow 0.349190 0.349190 0.349190 1\n" ) && materials_write ( one, "mirror.material", "lathe material 1\ncolor 1 1 1 1\nmetal 1\nrough 0\n" ) && materials_write ( one, "white.material", "lathe material 1\ncolor 1 1 1 1\nrough 1\n" );
	one.light.output = MESH_OUTPUT_LIT;
	one.eye = { 0.0f, 0.0f, 1.5f };

	for ( int32_t c = 0; c < 3; c++ )
		one.light.sun_color [ c ] = 0.0f;

	return report.expect ( written, "the materials of a room are written" );

}

graphics::mesh_item tests::surrounds_wall ( const char* material, int32_t axis, float side ) {

	graphics::mesh_item made;
	stock::vector3 size = { SURROUNDS_TEST_ROOM, SURROUNDS_TEST_ROOM, SURROUNDS_TEST_ROOM };
	stock::vector3 place;

	( &size.x ) [ axis ] = 0.02f;
	( &place.x ) [ axis ] = side * SURROUNDS_TEST_ROOM * 0.5f;

	stock::matrix4 model = stock::translation ( place ) * stock::scaling ( size );

	stock::bytes_copy ( made.model, &model, 64 );
	made.material = stock::name ( material );

	return made;

}

graphics::surround_item tests::surrounds_box ( float half ) {

	graphics::surround_item made;

	made.id = 1;
	made.soft = 0.001f;

	for ( int32_t i = 0; i < 3; i++ ) {

		made.inward [ i * 5 ] = 1.0f / half;
		made.half [ i ] = half;

	}

	return made;

}

int32_t tests::surrounds_at ( const stock::list < uint8_t >& pixels, int32_t x, int32_t y, int32_t channel ) {

	return pixels [ ( y * MATERIALS_TEST_SIZE + x ) * 4 + channel ];

}

void tests::surrounds_show_walls_in_mirrors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && surrounds_begin ( report, one ) ) {

		graphics::mesh_item left = surrounds_wall ( "red.material", 2, 1.0f );
		graphics::mesh_item right = surrounds_wall ( "blue.material", 2, 1.0f );

		left.model [ 0 ] = 2.5f;
		left.model [ 12 ] = -0.75f;
		right.model [ 0 ] = 1.5f;
		right.model [ 12 ] = 1.25f;
		one.items.push ( materials_pane ( "mirror.material", 1.0f, 0.0f ) );
		one.items [ 0 ].metal = 1.0f;
		one.items.push ( left );
		one.items.push ( right );
		one.surrounds.push ( surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f ) );
		one.surrounds [ 0 ].place [ 2 ] = 0.5f;

		if ( materials_draw ( report, on, one, pixels ) ) {

			int32_t edge = 0;

			while ( edge < MATERIALS_TEST_SIZE && surrounds_at ( pixels, edge, 32, 0 ) > surrounds_at ( pixels, edge, 32, 2 ) )
				edge++;

			report.expect ( surrounds_at ( pixels, 8, 32, 0 ) >= 250 && surrounds_at ( pixels, 8, 32, 2 ) <= 5 && surrounds_at ( pixels, 60, 32, 0 ) <= 5 && surrounds_at ( pixels, 60, 32, 2 ) >= 250, "a mirror shows the red and blue halves of the wall behind the camera" );
			report.expect ( edge >= 44 && edge <= 47, stock::writer ( ).add ( "they meet 0.5 m right of the middle, which a mirror 2 m away shows 0.214 m right, at column 45.7: " ).number ( edge ).get ( ) );

		}

		one.surrounds [ 0 ].strength = 0.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( surrounds_at ( pixels, 8, 32, 0 ) == 0, "with no strength it shows the sky, which is black here" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::surrounds_light_by_walls ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t bounces [ 2 ] = { 0, 3 };
	const int32_t shown [ 2 ] = { 89, 122 };

	if ( gpu::device_valid ( on ) && surrounds_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "white.material", 0.6f, -0.3f ) );
		one.items [ 0 ].rough = 1.0f;

		for ( int32_t i = 0; i < 6; i++ )
			one.items.push ( surrounds_wall ( i == 2 ? "bright.material" : "black.material", i / 2, i % 2 == 0 ? 1.0f : -1.0f ) );

		one.surrounds.push ( surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f ) );
		one.surrounds [ 0 ].bounces = 0;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( stock::abs ( surrounds_at ( pixels, 32, 32, 1 ) - 178 ) <= 5, stock::writer ( ).add ( "a ceiling four times as bright as white lights an upright pane in the middle of a cube by its 0.1115 share of the view, 178: " ).number ( surrounds_at ( pixels, 32, 32, 1 ) ).get ( ) );

		for ( int32_t i = 1; i < 7; i++ )
			one.items [ i ].material = stock::name ( "gray.material" );

		for ( int32_t i = 0; i < 2; i++ ) {

			one.surrounds [ 0 ].bounces = bounces [ i ];

			if ( materials_draw ( report, on, one, pixels ) )
				report.expect ( stock::abs ( surrounds_at ( pixels, 32, 32, 1 ) - shown [ i ] ) <= 4, stock::writer ( ).add ( "walls that glow at 0.1 and give back half light a white pane, after " ).number ( bounces [ i ] ).add ( " bounces, to " ).number ( shown [ i ] ).add ( ": " ).number ( surrounds_at ( pixels, 32, 32, 1 ) ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::surrounds_end_at_their_box ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && surrounds_begin ( report, one ) ) {

		graphics::surround_item wide = surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f );
		graphics::surround_item narrow = wide;

		one.items.push ( materials_pane ( "white.material", 1.2f, -0.3f ) );

		for ( int32_t i = 0; i < 6; i++ )
			one.items.push ( surrounds_wall ( "bright.material", i / 2, i % 2 == 0 ? 1.0f : -1.0f ) );

		narrow.id = 2;
		narrow.half [ 0 ] = 0.25f;
		narrow.inward [ 0 ] = 4.0f;
		narrow.light = 0.0f;
		narrow.strength = 0.0f;
		one.surrounds.push ( narrow );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( surrounds_at ( pixels, 32, 32, 1 ) == 0, "one without strength or light leaves the pane to the sky" );

		one.surrounds [ 0 ].light = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( surrounds_at ( pixels, 44, 32, 1 ) > 250 && surrounds_at ( pixels, 47, 32, 1 ) == 0 && surrounds_at ( pixels, 16, 32, 1 ) == 0, "a box half a meter wide ends 13.3 columns from the middle of a pane 1.8 m away" );

		one.surrounds [ 0 ].soft = 0.25f;

		for ( int32_t i = 1; i < 7; i++ )
			one.items [ i ].material = stock::name ( "gray.material" );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( surrounds_at ( pixels, 47, 32, 1 ) > surrounds_at ( pixels, 52, 32, 1 ) && surrounds_at ( pixels, 52, 32, 1 ) > surrounds_at ( pixels, 57, 32, 1 ), "and a soft edge fades" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::surrounds_reach_the_walls_they_fit ( check& report ) {

	const float half [ 3 ] = { 0.3f, 0.2f, 0.3f };
	const float middle [ 3 ] = { 0.0f, 0.0f, -0.6f };
	const char* said [ 3 ] = { "a wall right where the box ends is lit by the room, out to its corners", "so is one a little outside that faces in", "the far side of a wall, which faces away, is left to the sky" };
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && surrounds_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "white.material", 1.2f, -0.3f ) );

		for ( int32_t i = 0; i < 6; i++ )
			one.items.push ( surrounds_wall ( "bright.material", i / 2, i % 2 == 0 ? 1.0f : -1.0f ) );

		one.surrounds.push ( surrounds_box ( 0.6f ) );
		one.surrounds [ 0 ].soft = 0.2f;

		for ( int32_t i = 0; i < 3; i++ ) {

			one.surrounds [ 0 ].half [ 2 ] = half [ i ];
			one.surrounds [ 0 ].inward [ 10 ] = 1.0f / half [ i ];
			one.surrounds [ 0 ].inward [ 11 ] = -middle [ i ] / half [ i ];

			if ( !materials_draw ( report, on, one, pixels ) )
				break;

			int32_t center = surrounds_at ( pixels, 32, 32, 1 );
			int32_t corner = surrounds_at ( pixels, 5, 5, 1 );

			report.expect ( i < 2 ? center > 250 && corner > 250 : center == 0 && corner == 0, stock::writer ( ).add ( said [ i ] ).add ( ": " ).number ( center ).add ( " and " ).number ( corner ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::surrounds_look_again_when_lights_change ( check& report ) {

	const bool running [ 4 ] = { false, false, true, true };
	const bool slides [ 4 ] = { false, true, true, true };
	const int32_t wanted [ 4 ] = { 18, 21, 18, 21 };
	const char* said [ 4 ] = { "a scene that stands still is looked at once, six ways for each of three rounds", "while a game is stopped a moved mesh makes it look again, one way each frame", "in a running game it does not", "unless it is live" };
	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && surrounds_begin ( report, one ) ) {

		one.items.push ( materials_pane ( "white.material", 0.6f, -0.3f ) );
		one.items [ 0 ].rough = 1.0f;
		one.surrounds.push ( surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f ) );

		for ( int32_t i = 0; i < 4; i++ ) {

			one.running = running [ i ];
			one.slide = slides [ i ] ? 0.01f : 0.0f;
			one.surrounds [ 0 ].live = i == 3;

			if ( materials_draw ( report, on, one, pixels, 5 ) )
				report.same ( static_cast < int32_t > ( one.surrounds_drawn ), wanted [ i ], said [ i ] );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

bool tests::surrounds_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	surrounds_case& from = *static_cast < surrounds_case* > ( given );
	int32_t frame = from.one.frame;

	from.drawn [ frame ] = paint.meshes.surrounds.drawn;
	from.one.light.sees = from.sees [ frame ];

	return materials_fill ( paint, list, &from.one );

}

void tests::surrounds_look_again_for_other_layers ( check& report ) {

	const uint32_t all = LATHE_LAYERS_ALL;
	const uint32_t sees [ 2 ] [ SURROUNDS_TEST_FRAMES ] = { { all, all, 1, 1, 1, all, all, all }, { all, 1, all, 1, all, 1, all, 1 } };
	const int64_t wanted [ 2 ] [ SURROUNDS_TEST_FRAMES ] = { { 0, 18, 18, 36, 36, 36, 36, 36 }, { 0, 54, 108, 162, 162, 162, 162, 162 } };
	const int32_t rooms [ 2 ] = { 1, 3 };
	const char* words [ 2 ] = { "a camera that leaves out layers looks around once more, and its first look is there when it draws them again:", "two cameras that draw different layers each keep the looks of three rooms, more than there was space for at first:" };
	gpu::device on = reference_device_open ( report );

	for ( int32_t kind = 0; gpu::device_valid ( on ) && kind < 2; kind++ ) {

		surrounds_case from;
		stock::list < uint8_t > pixels;
		stock::text why;
		stock::writer said;

		if ( !surrounds_begin ( report, from.one ) )
			break;

		from.one.running = true;
		from.one.items.push ( materials_pane ( "white.material", 0.6f, -0.3f ) );
		stock::bytes_copy ( from.sees, sees [ kind ], sizeof ( from.sees ) );

		for ( int32_t i = 0; i < rooms [ kind ]; i++ )
			from.one.surrounds.push ( surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f + static_cast < float > ( i ) ) ).id = static_cast < uint64_t > ( i + 1 );

		bool right = graphics::offscreen_draw ( on, from.one.size, from.one.size, nullptr, surrounds_fill, &from, pixels, why, SURROUNDS_TEST_FRAMES );

		said.add ( words [ kind ] );

		for ( int32_t f = 0; f < SURROUNDS_TEST_FRAMES; f++ ) {

			right = right && from.drawn [ f ] == wanted [ kind ] [ f ];
			said.letter ( ' ' ).number ( from.drawn [ f ] );

		}

		report.expect ( right, said.get ( ) );
		os::folder_remove_tree ( from.one.root );

	}

	gpu::device_close ( on );

}

void tests::surrounds_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	stock::list < graphics::surround_item > found;
	lathe::surround_3d around;
	const double place [ 3 ] = { 10.0, 0.0, 0.0 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::pi_float * 0.5f );

	world::world_start ( game );
	eye.place = { 8.0, 0.0, 0.0 };

	world::entity one = world::world_create ( game );

	around.size = { 8.0f, 2.0f, 4.0f };
	around.bounces = 90;
	around.live = true;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.rotation ), &turned, 16 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.surround_3d ), &around, sizeof ( around ) );
	play::surrounding_gather ( game, eye, found );

	if ( report.expect ( found.count ( ) == 1, "a surround is read" ) ) {

		const graphics::surround_item& made = found [ 0 ];

		report.expect ( made.live && made.bounces == SURROUNDS_BOUNCES_MOST && made.half [ 0 ] == 4.0f && made.half [ 1 ] == 1.0f && made.half [ 2 ] == 2.0f && made.place [ 0 ] == 2.0f, "with its room, 2 m right of the camera, and no more bounces than are drawn" );
		report.expect ( stock::abs ( made.inward [ 0 ] * 2.0f + made.inward [ 3 ] ) < 0.0001f && stock::abs ( stock::abs ( made.inward [ 2 ] ) - 0.25f ) < 0.0001f, "and turned a quarter, its width lies along the depth" );

	}

	found.clear ( );
	eye.flat = 5.0f;
	play::surrounding_gather ( game, eye, found );
	report.expect ( found.empty ( ), "a flat camera has none" );

}

void tests::surrounds_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	const char* walls [ 6 ] = { "red.material", "blue.material", "bright.material", "gray.material", "gray.material", "gray.material" };
	bool drawn = gpu::device_valid ( on ) && surrounds_begin ( report, one ) && materials_write ( one, "satin.material", "lathe material 1\ncolor 0.9 0.8 0.6 1\nmetal 1\nrough 0.4\n" );

	if ( drawn ) {

		one.items.push ( materials_pane ( "satin.material", 0.5f, 0.0f ) );
		one.items.push ( materials_pane ( "mirror.material", 0.5f, 0.0f ) );
		one.items.push ( materials_pane ( "white.material", 1.0f, -0.1f ) );
		one.items [ 0 ].shape = graphics::solid::SPHERE;
		one.items [ 0 ].metal = 1.0f;
		one.items [ 0 ].rough = 1.0f;
		one.items [ 0 ].model [ 10 ] = 0.5f;
		one.items [ 0 ].model [ 12 ] = -0.25f;
		one.items [ 1 ].metal = 1.0f;
		one.items [ 1 ].model [ 12 ] = 0.25f;

		for ( int32_t i = 0; i < 6; i++ )
			one.items.push ( surrounds_wall ( walls [ i ], i / 2, i % 2 == 0 ? 1.0f : -1.0f ) );

		one.surrounds.push ( surrounds_box ( SURROUNDS_TEST_ROOM * 0.5f ) );
		one.surrounds [ 0 ].place [ 2 ] = 0.8f;
		drawn = materials_draw ( report, on, one, pixels [ 0 ] );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "surrounds_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a ball, a mirror and a pane in a room of colored walls are within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::surrounds_tests ( suite& into ) {

	into.add ( "surrounds_show_walls_in_mirrors", surrounds_show_walls_in_mirrors );
	into.add ( "surrounds_light_by_walls", surrounds_light_by_walls );
	into.add ( "surrounds_end_at_their_box", surrounds_end_at_their_box );
	into.add ( "surrounds_reach_the_walls_they_fit", surrounds_reach_the_walls_they_fit );
	into.add ( "surrounds_look_again_when_lights_change", surrounds_look_again_when_lights_change );
	into.add ( "surrounds_look_again_for_other_layers", surrounds_look_again_for_other_layers );
	into.add ( "surrounds_come_from_the_components", surrounds_come_from_the_components );
	into.add ( "surrounds_match_on_the_graphics_card", surrounds_match_on_the_graphics_card );

}