#include "tests/living_tests/living_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "graphics/offscreen/offscreen.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/store/store.h"

bool tests::living_begin ( check& report, materials_case& one ) {

	bool written = materials_begin ( report, one )
		&& materials_write ( one, "live.material", "lathe material 1\npicture \"live:pond\"\nedges clamp\n" )
		&& materials_write ( one, "count.shade", "float4 live ( float4 before, live_place at ) {\n\treturn float4 ( before.rgb + at.own.x, 1.0 );\n}\n" )
		&& materials_write ( one, "slide.shade", "float4 live ( float4 before, live_place at ) {\n\tif ( at.count == 0u )\n\t\treturn float4 ( float3 ( at.cell.x == 0 ? 1.0 : 0.0 ), 1.0 );\n\treturn before_at ( at.cell - int2 ( int ( at.own.x ), 0 ) );\n}\n" );

	one.items.push ( materials_pane ( "live.material", 1.0f, 0.0f ) );

	return report.expect ( written, "a material that shows a live picture, and two ways to make one, are written" );

}

void tests::living_add ( materials_case& one, const char* file, float own, int32_t size, float rate ) {

	graphics::living_item made;

	made.name = stock::name ( "pond" );
	made.file = stock::name ( file );
	made.own [ 0 ] = own;
	made.width = size;
	made.height = size;
	made.rate = rate;
	one.living.clear ( );
	one.living.push ( made );

}

void tests::living_pictures_grow_from_step_to_step ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && living_begin ( report, one ) ) {

		const living_try cases [ 4 ] = {

			{ 0.0f, 137, "at the start it has been made once: a quarter of white light is shown as 137" },
			{ 0.5f, 188, "after half a second at 2 steps a second it holds two quarters" },
			{ 1.0f, 225, "after a second three" },
			{ 1.4f, 225, "and between two steps it stays" }

		};

		for ( const living_try& each : cases ) {

			living_add ( one, "count.shade", 0.25f, 12, 2.0f );
			one.light.time = each.time;

			if ( materials_draw ( report, on, one, pixels ) )
				report.expect ( materials_near ( pixels, 32, each.wanted, each.wanted, each.wanted, 1 ), each.words );

		}

		one.living.clear ( );

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( materials_near ( pixels, 32, 255, 255, 255, 1 ), "a name no live picture has shows white" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::living_pictures_read_their_neighbors ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && living_begin ( report, one ) ) {

		living_add ( one, "slide.shade", 1.0f, 16, 1.0f );
		one.light.time = 4.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( pixels [ ( 32 * 64 + 25 ) * 4 ] > 200 && pixels [ ( 32 * 64 + 21 ) * 4 ] < 20 && pixels [ ( 32 * 64 + 29 ) * 4 ] < 20, "a line one of 16 columns wide is four columns further after four steps" );

		living_add ( one, "slide.shade", -1.0f, 16, 1.0f );
		one.light.time = 1.0f;

		if ( materials_draw ( report, on, one, pixels ) )
			report.expect ( pixels [ ( 32 * 64 + 46 ) * 4 ] > 200 && pixels [ ( 32 * 64 + 17 ) * 4 ] < 20, "and one that leaves on the left comes back on the right" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::living_pictures_say_what_is_wrong ( check& report ) {

	materials_case one;
	graphics::paint_program read;

	if ( living_begin ( report, one ) && report.expect ( materials_write ( one, "typo.shade", "float4 live ( float4 before, live_place at ) {\n\treturn beforre;\n}\n" ) && materials_write ( one, "bound.shade", "[material] texture2d mask;\n\nfloat4 live ( float4 before, live_place at ) {\n\treturn load ( mask, int2 ( 0, 0 ), 0 );\n}\n" ), "two broken ones are written" ) ) {

		report.expect ( graphics::living_compile ( one.root, stock::text ( "slide.shade" ), read ), read.problem.get ( ) );
		report.expect ( !graphics::living_compile ( one.root, stock::text ( "typo.shade" ), read ) && read.problem.starts ( "typo.shade, line 2: " ), read.problem.get ( ) );
		report.expect ( !graphics::living_compile ( one.root, stock::text ( "bound.shade" ), read ) && read.problem.starts ( "bound.shade: mask cannot be bound" ), read.problem.get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::living_pictures_come_from_the_components ( check& report ) {

	world::world game;
	play::drawing_eye eye;
	graphics::scene_keep kept;
	lathe::live_picture picture;
	const char* words [ 2 ] = { "pond", "ripples.shade" };
	world::store_handle handles [ 2 ];

	world::world_start ( game );

	world::entity one = world::world_create ( game );

	for ( int32_t i = 0; i < 2; i++ )
		world::store_text_set ( game.data, handles [ i ], words [ i ] );

	stock::bytes_copy ( &picture.name, &handles [ 0 ], sizeof ( world::store_handle ) );
	stock::bytes_copy ( &picture.file, &handles [ 1 ], sizeof ( world::store_handle ) );
	picture.own = { 1.0f, 2.0f, 3.0f, 4.0f };
	picture.width = 128;
	stock::bytes_copy ( world::world_add ( game, one, game.types.live_picture ), &picture, sizeof ( picture ) );

	for ( int32_t frame = 0; frame < 3; frame++ )
		play::drawing_scene_view ( game, eye, 1.0f, kept );

	if ( !report.expect ( kept.view.living.count ( ) == 1, "a view kept from frame to frame has the picture once" ) )
		return;

	const graphics::living_item& found = kept.view.living [ 0 ];

	report.expect ( found.name == stock::name ( "pond" ) && found.file == stock::name ( "ripples.shade" ) && found.own [ 3 ] == 4.0f && found.width == 128 && found.height == 256 && found.rate == 60.0f, "with everything its component says" );

}

bool tests::living_seen_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	graphics::scene_view view;
	stock::matrix4 place = stock::translation ( { -0.5f, 0.0f, 0.0f } ) * stock::scaling ( { 1.0f, 2.0f, 0.01f } );
	stock::matrix4 both = stock::perspective ( 2.0f * stock::atan ( 1.0f / 3.0f ), 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );

	paint.content_root = static_cast < materials_case* > ( given )->root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.light.sun_color [ c ] = 0.0f;
		view.light.ambient [ c ] = 0.0f;

	}

	view.items.push ( materials_pane ( "gray.material", 1.0f, 0.0f ) );
	stock::bytes_copy ( view.items [ 0 ].model, &place, 64 );
	view.into = stock::name ( "pond" );
	view.into_size [ 0 ] = 64;
	view.into_size [ 1 ] = 64;

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, 0.0f, 0.0f ) && materials_fill ( paint, list, given );

}

void tests::living_cameras_draw_into_pictures ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	stock::text why;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && living_begin ( report, one ) && report.expect ( materials_write ( one, "gray.material", "lathe material 1\ncolor 0 0 0 1\nrough 1\nglow 1 1 1 1\nglow_strength 0.25\n" ), "and a glowing one" ) ) {

		bool drawn = graphics::offscreen_draw ( on, one.size, one.size, nullptr, living_seen_fill, &one, pixels, why, 1 );

		report.expect ( drawn && pixels.count ( ) == one.size * one.size * 4, why.empty ( ) ? "a camera draws into a picture and another shows it" : why.get ( ) );

		if ( drawn )
			report.expect ( materials_near ( pixels, 24, 137, 137, 137, 1 ) && materials_near ( pixels, 40, 0, 0, 0, 1 ) && materials_near ( pixels, 8, 0, 0, 0, 1 ), "the pane shows, in the same frame, the gray left half and the empty right half the first camera sees" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::living_cameras_with_pictures_stay_off_the_screen ( check& report ) {

	world::world game;
	play::drawing_seat seats [ DRAWING_EYES_MOST ];
	graphics::scene_keep kept;
	lathe::camera_3d lens;
	lathe::camera_picture picture;
	world::store_handle handle;

	world::world_start ( game );

	world::entity watching = world::world_create ( game );
	world::entity playing = world::world_create ( game );

	world::store_text_set ( game.data, handle, "yard" );
	stock::bytes_copy ( &picture.name, &handle, sizeof ( handle ) );
	picture.width = 320;
	picture.height = 2;
	stock::bytes_copy ( world::world_add ( game, watching, game.types.camera_3d ), &lens, sizeof ( lens ) );
	stock::bytes_copy ( world::world_add ( game, watching, game.types.camera_picture ), &picture, sizeof ( picture ) );
	stock::bytes_copy ( world::world_add ( game, playing, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_seats ( game, game.types.camera_3d, seats ) == 1 && seats [ 0 ].one == playing, "the first camera draws into a picture, so the second fills the screen" );
	play::drawing_into_pictures ( game, 0.0, kept );
	play::drawing_into_pictures ( game, 0.0, kept );
	report.expect ( kept.pictures.count ( ) == 1 && kept.pictures [ 0 ].into == stock::name ( "yard" ) && kept.pictures [ 0 ].into_size [ 0 ] == 320 && kept.pictures [ 0 ].into_size [ 1 ] == LIVING_SIDE_LEAST, "one picture is asked for, 320 wide and no less than 8 high" );
	world::world_remove ( game, watching, game.types.camera_picture );
	play::drawing_into_pictures ( game, 0.0, kept );
	report.expect ( kept.pictures.empty ( ) && play::drawing_seats ( game, game.types.camera_3d, seats ) == 1 && seats [ 0 ].one == watching, "without it the camera is an ordinary one again" );

}

void tests::living_pictures_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];
	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && living_begin ( report, one ) && report.expect ( materials_write ( one, "waves.shade", "float4 live ( float4 before, live_place at ) {\n\tif ( at.count == 0u )\n\t\treturn float4 ( exp2 ( -float ( at.cell.x * at.cell.x + at.cell.y * at.cell.y ) * 0.02 ), 0.0, at.uv.y, 1.0 );\n\tfloat around = before_at ( at.cell + int2 ( 1, 0 ) ).r + before_at ( at.cell - int2 ( 1, 0 ) ).r + before_at ( at.cell + int2 ( 0, 1 ) ).r + before_at ( at.cell - int2 ( 0, 1 ) ).r;\n\treturn float4 ( around * 0.25, before.r, before.b, 1.0 );\n}\n" ), "and one that spreads" );

	one.light.time = 6.0f;

	if ( drawn ) {

		living_add ( one, "waves.shade", 0.0f, 40, 1.0f );
		drawn = materials_draw ( report, on, one, pixels [ 0 ] ) && report.expect ( stock::abs ( pixels [ 0 ] [ ( 18 * 64 + 40 ) * 4 + 2 ] - pixels [ 0 ] [ ( 45 * 64 + 40 ) * 4 + 2 ] ) > 100, "the processor's picture goes from dark to bright along the pane" );

	}

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "living_pictures_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ] );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i++ )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 2 ? 1 : 0;

		report.expect ( drawn && off <= pixels [ 0 ].count ( ) / 200, stock::writer ( ).add ( "a picture spread over seven steps is within 2 of 255 of the processor's in all but " ).number ( off ).add ( " of 16384 values" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::living_tests ( suite& into ) {

	into.add ( "living_pictures_grow_from_step_to_step", living_pictures_grow_from_step_to_step );
	into.add ( "living_pictures_read_their_neighbors", living_pictures_read_their_neighbors );
	into.add ( "living_pictures_say_what_is_wrong", living_pictures_say_what_is_wrong );
	into.add ( "living_pictures_come_from_the_components", living_pictures_come_from_the_components );
	into.add ( "living_cameras_draw_into_pictures", living_cameras_draw_into_pictures );
	into.add ( "living_cameras_with_pictures_stay_off_the_screen", living_cameras_with_pictures_stay_off_the_screen );
	into.add ( "living_pictures_match_on_the_graphics_card", living_pictures_match_on_the_graphics_card );

}