#include "tests/mirrors_tests/mirrors_tests.h"
#include "tests/creases_tests/creases_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::mirrors_begin ( check& report, materials_case& one ) {

	if ( !creases_begin ( report, one ) )
		return false;

	graphics::mesh_item sign = materials_pane ( "sign.material", 1.0f, 0.0f );
	stock::matrix4 place = stock::translation ( { 0.0f, 0.65f, 0.25f } ) * stock::scaling ( { 0.8f, 0.1f, 0.5f } );

	stock::bytes_copy ( sign.model, &place, 64 );
	one.items [ 0 ].metal = 1.0f;
	one.items [ 0 ].rough = 1.0f;
	one.items.push ( sign );
	one.eye = { 0.0f, -2.4f, 1.0f };
	one.mirror.strength = 1.0f;
	one.mirror.reach = 8.0f;

	for ( int32_t c = 0; c < 3; c++ )
		one.light.ambient [ c ] = 0.05f;

	return report.expect ( materials_write ( one, "ground.material", "lathe material 1\nmetal 1.0\nrough 0.0\n" ) && materials_write ( one, "sign.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\nglow 0.5 0.1 0.0 1.0\nglow_strength 1.0\n" ), "a mirror and a glowing sign are written" );

}

int32_t tests::mirrors_row ( float along ) {

	stock::vector3 eye = { 0.0f, -2.4f, 1.0f };
	stock::vector3 ahead = stock::normalize ( stock::vector3 { 0.0f, 0.0f, 0.0f } - eye );
	stock::vector3 up = stock::normalize ( stock::cross ( { 1.0f, 0.0f, 0.0f }, ahead ) );
	stock::vector3 gap = stock::vector3 { 0.0f, along, 0.0f } - eye;
	float high = stock::dot ( gap, up ) / stock::dot ( gap, ahead ) * 3.0f;

	return static_cast < int32_t > ( ( 0.5f - high * 0.5f ) * static_cast < float > ( MATERIALS_TEST_SIZE ) );

}

const uint8_t* tests::mirrors_at ( const stock::list < uint8_t >& pixels, int32_t x, float along ) {

	return pixels.data ( ) + ( mirrors_row ( along ) * MATERIALS_TEST_SIZE + x ) * 4;

}

void tests::mirrors_show_what_stands_on_the_floor ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );
	const int32_t middle = MATERIALS_TEST_SIZE / 2;

	if ( gpu::device_valid ( on ) && mirrors_begin ( report, one ) && materials_draw ( report, on, one, pixels, 1 ) ) {

		const uint8_t* seen = mirrors_at ( pixels, middle, -0.1f );
		const uint8_t* past = mirrors_at ( pixels, middle, -0.65f );
		const uint8_t* beside = mirrors_at ( pixels, middle + 28, 0.0f );

		report.expect ( stock::abs ( seen [ 0 ] - 128 ) <= 8 && stock::abs ( seen [ 1 ] - 26 ) <= 8, stock::writer ( ).add ( "a sign that glows 128 26 0 shows in the floor before it as " ).number ( seen [ 0 ] ).letter ( ' ' ).number ( seen [ 1 ] ).letter ( ' ' ).number ( seen [ 2 ] ).get ( ) );
		report.expect ( past [ 0 ] < 90 && beside [ 0 ] < 90, stock::writer ( ).add ( "its picture ends 1 m before it, where the ray passes over its top, and at its side: " ).number ( past [ 0 ] ).add ( " and " ).number ( beside [ 0 ] ).get ( ) );

		one.crease.strength = 4.0f;
		one.crease.reach = 1.0f;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( stock::abs ( mirrors_at ( pixels, middle, -0.1f ) [ 0 ] - 128 ) <= 8, "creases in the light of the sky leave what it mirrors as bright" );

		one.crease.strength = 0.0f;
		one.mirror.strength = 0.0f;

		if ( materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( mirrors_at ( pixels, middle, -0.1f ) [ 0 ] < 90, "without it the floor shows only the sky" );

		one.mirror.strength = 1.0f;

		if ( materials_write ( one, "ground.material", "lathe material 1\nmetal 1.0\nrough 0.6\n" ) && materials_draw ( report, on, one, pixels, 1 ) )
			report.expect ( mirrors_at ( pixels, middle, -0.1f ) [ 0 ] < 90, "nor does a floor rougher than the limit show it" );

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}

void tests::mirrors_cross_what_is_hidden ( check& report ) {

	materials_case one;
	stock::list < uint8_t > pixels;
	gpu::device on = reference_device_open ( report );

	if ( gpu::device_valid ( on ) && mirrors_begin ( report, one ) && materials_write ( one, "bar.material", "lathe material 1\ncolor 0.0 0.0 0.0 1.0\nrough 1.0\n" ) ) {

		stock::matrix4 wall = stock::translation ( { 0.0f, 1.0f, 1.0f } ) * stock::scaling ( { 4.0f, 0.02f, 2.0f } );
		stock::matrix4 bar = stock::translation ( { 0.0f, 0.0f, 0.6f } ) * stock::scaling ( { 1.6f, 0.02f, 0.2f } );

		stock::bytes_copy ( one.items [ 1 ].model, &wall, 64 );
		one.items.push ( materials_pane ( "bar.material", 1.0f, 0.0f ) );
		stock::bytes_copy ( one.items [ 2 ].model, &bar, 64 );
		one.mirror.thick = 0.1f;

		if ( materials_draw ( report, on, one, pixels, 1 ) ) {

			const uint8_t* seen = mirrors_at ( pixels, MATERIALS_TEST_SIZE / 2, -0.02f );

			report.expect ( stock::abs ( seen [ 0 ] - 128 ) <= 8 && stock::abs ( seen [ 1 ] - 26 ) <= 8, stock::writer ( ).add ( "the floor mirrors the part of a wall that a bar hides from the camera as " ).number ( seen [ 0 ] ).letter ( ' ' ).number ( seen [ 1 ] ).letter ( ' ' ).number ( seen [ 2 ] ).get ( ) );

		}

	}

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

}
void tests::mirrors_follow_the_camera ( check& report ) {

	graphics::mirror_picture before;
	graphics::mirror_view view;
	float head [ MIRRORS_HEAD_ROWS * 4 ];
	stock::matrix4 then = stock::perspective ( 1.0f, 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 1.0f, 2.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	const double origin [ 3 ] = { 1005.0, 20.0, -300.0 };
	stock::matrix4 back;

	before.origin [ 0 ] = 1000.0;
	before.origin [ 1 ] = 20.0;
	before.origin [ 2 ] = -302.0;
	stock::bytes_copy ( before.view_projection, &then, 64 );
	view.before = &before;
	graphics::mirrors_head ( view, origin, head );
	stock::bytes_copy ( &back, head + 4, 64 );

	stock::vector4 expected = then * stock::vector4 { 5.5f, 0.25f, 1.5f, 1.0f };
	stock::vector4 found = back * stock::vector4 { 0.5f, 0.25f, -0.5f, 1.0f };

	report.expect ( stock::abs ( expected.x - found.x ) + stock::abs ( expected.y - found.y ) + stock::abs ( expected.w - found.w ) < 0.0001f, "when the scene's origin moves 5 m and 2 m, a point is still found where the frame before drew it" );

}

void tests::mirrors_come_from_the_component ( check& report ) {

	world::world game;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	const double place [ 3 ] = { 0.0, 1.0, 4.0 };
	lathe::camera_3d lens;
	lathe::mirror_3d mirror;

	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), place, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lens ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.mirror.strength == 0.0f, "a camera without mirror_3d mirrors only the sky" );
	mirror.strength = 3.0f;
	mirror.reach = 12.0f;
	mirror.thick = 0.5f;
	mirror.rough = 0.25f;
	mirror.rays = 0.5f;
	mirror.rays_reach = 80.0f;
	mirror.rays_rough = 0.3f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.mirror_3d ), &mirror, sizeof ( mirror ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.mirror.strength == 1.0f && eye.post.mirror.reach == 12.0f && eye.post.mirror.thick == 0.5f && eye.post.mirror.rough == 0.25f && eye.post.mirror.rays == 0.5f && eye.post.mirror.rays_reach == 80.0f && eye.post.mirror.rays_rough == 0.3f, "one with it takes its numbers, and a strength held to 1" );

}

void tests::mirrors_match_on_the_graphics_card ( check& report ) {

	gpu_session session;
	materials_case one;
	stock::list < uint8_t > pixels [ 2 ];

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && mirrors_begin ( report, one ) && materials_draw ( report, on, one, pixels [ 0 ], 3 );

	gpu::device_close ( on );

	if ( drawn && gpu_begin ( "mirrors_match_on_the_graphics_card", report, session ) ) {

		int32_t off = 0;

		drawn = materials_draw ( report, session.device, one, pixels [ 1 ], 3 );
		gpu_end ( session );

		for ( int32_t i = 0; drawn && i < pixels [ 0 ].count ( ); i += 4 )
			off += stock::abs ( pixels [ 0 ] [ i ] - pixels [ 1 ] [ i ] ) > 3 ? 1 : 0;

		report.expect ( drawn && off <= MATERIALS_TEST_SIZE * MATERIALS_TEST_SIZE / 100, stock::writer ( ).add ( "a mirrored sign is within 3 of 255 of the processor's in all but " ).number ( off ).add ( " of 4096 pixels" ).get ( ) );

	}

	os::folder_remove_tree ( one.root );

}

void tests::mirrors_tests ( suite& into ) {

	into.add ( "mirrors_show_what_stands_on_the_floor", mirrors_show_what_stands_on_the_floor );
	into.add ( "mirrors_cross_what_is_hidden", mirrors_cross_what_is_hidden );
	into.add ( "mirrors_follow_the_camera", mirrors_follow_the_camera );
	into.add ( "mirrors_come_from_the_component", mirrors_come_from_the_component );
	into.add ( "mirrors_match_on_the_graphics_card", mirrors_match_on_the_graphics_card );

}