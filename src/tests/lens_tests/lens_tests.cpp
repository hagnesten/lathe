#include "tests/lens_tests/lens_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "graphics/offscreen/offscreen.h"
#include "image/tga/tga.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::lens_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const lens_case& one = *static_cast < const lens_case* > ( given );
	graphics::scene_view view;
	graphics::mesh_item bar;
	stock::matrix4 both = stock::perspective ( 2.0f * stock::atan ( one.half_high ), 1.0f, 0.1f, 100.0f ) * stock::look_at ( { 0.0f, 0.0f, 3.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix4 place = stock::translation ( { one.bar * 3.0f * one.half_high, 0.0f, 0.0f } ) * stock::scaling ( { 0.2f * one.half_high, 0.6f * one.half_high, 1.0f } );

	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 2 ] = 3.0f;
	view.post = one.post;

	for ( int32_t c = 0; c < 3; c++ ) {

		view.clear [ c ] = one.light;
		view.light.sun [ c ] = c == 2 ? -1.0f : 0.0f;
		view.light.sun_color [ c ] = 1.0f;
		view.light.ambient [ c ] = 0.0f;

	}

	bar.shape = graphics::solid::CARD;
	stock::bytes_copy ( bar.model, &place, 64 );

	if ( one.light == 0.0f )
		view.items.push ( bar );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( one.size ), static_cast < float > ( one.size ) );

}

bool tests::lens_draw ( check& report, gpu::device on, lens_case& one, stock::list < uint8_t >& pixels ) {

	stock::text why;
	bool drawn = graphics::offscreen_draw ( on, one.size, one.size, nullptr, lens_fill, &one, pixels, why );

	return report.expect ( drawn && pixels.count ( ) == one.size * one.size * 4, why.empty ( ) ? "the scene is drawn" : why.get ( ) );

}

float tests::lens_middle ( const stock::list < uint8_t >& pixels, int32_t channel ) {

	const uint8_t* row = pixels.data ( ) + LENS_TEST_SIZE / 2 * LENS_TEST_SIZE * 4 + channel;
	float sum = 0.0f;
	float total = 0.0f;

	for ( int32_t x = 0; x < LENS_TEST_SIZE; x++ ) {

		sum += ( static_cast < float > ( x ) + 0.5f ) * static_cast < float > ( row [ x * 4 ] );
		total += static_cast < float > ( row [ x * 4 ] );

	}

	return total > 0.0f ? sum / total : -1.0f;

}

void tests::lens_moves_things_where_its_curve_says ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	const char* what [ 3 ] = { "through a plain lens a bar halfway to the edge stands at 48", "a lens bent out moves it to 53.6", "a wide view kept upright moves it to 52.7" };
	const float wanted [ 3 ] = { 48.0f, 53.56f, 52.66f };

	for ( int32_t k = 0; k < 3; k++ ) {

		lens_case one;
		stock::list < uint8_t > pixels;

		one.bar = 0.5f;
		one.post.lens.bend = k == 1 ? 1.0f : 0.0f;
		one.post.lens.wide = k == 2 ? 1.0f : 0.0f;
		one.half_high = k == 2 ? 1.7320508f : one.half_high;
		one.post.lens.half_high = one.half_high;

		if ( !lens_draw ( report, on, one, pixels ) )
			break;

		float got = lens_middle ( pixels, 0 );
		stock::writer said;

		said.add ( what [ k ] ).add ( ": " ).fixed ( static_cast < double > ( got ), 2 );
		report.expect ( stock::abs ( got - wanted [ k ] ) < 0.4f, said.get ( ) );

	}

	gpu::device_close ( on );

}

void tests::lens_fringes_part_colors_toward_the_edge ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	lens_case one;
	stock::list < uint8_t > pixels;

	one.post.lens.fringe = 8.0f;

	bool fine = lens_draw ( report, on, one, pixels );
	float middle = lens_middle ( pixels, 0 ) - lens_middle ( pixels, 2 );

	one.bar = 0.75f;
	fine = fine && lens_draw ( report, on, one, pixels );

	float red = lens_middle ( pixels, 0 );
	float green = lens_middle ( pixels, 1 );
	float blue = lens_middle ( pixels, 2 );

	gpu::device_close ( on );

	stock::writer said;

	said.add ( "toward the edge red moves out and blue in by about as much, " ).fixed ( static_cast < double > ( red - green ), 2 ).add ( " and " ).fixed ( static_cast < double > ( green - blue ), 2 ).add ( " pixels, and in the middle they stay together, " ).fixed ( static_cast < double > ( middle ), 2 );
	report.expect ( fine && red - green > 1.0f && green - blue > 1.0f && stock::abs ( red + blue - 2.0f * green ) < 0.8f && stock::abs ( middle ) < 0.1f, said.get ( ) );

}

void tests::lens_glow_spreads_tints_and_shows_dirt ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	lens_case one;
	image::picture dirt;
	stock::list < uint8_t > file;
	stock::list < uint8_t > pixels;
	int32_t near [ 2 ] = { };
	int32_t far [ 2 ] = { };

	one.post.bloom = 0.5f;
	one.post.bloom_threshold = 0.0f;
	one.light = 0.5f;

	for ( int32_t k = 0; k < 2; k++ ) {

		one.post.bloom_spread = k == 0 ? 0.2f : 0.8f;

		if ( !lens_draw ( report, on, one, pixels ) )
			break;

		stock::writer said;

		said.add ( "an even view gains half its light in glow, 225, at any spread: " ).number ( pixels [ 0 ] );
		report.expect ( stock::abs ( pixels [ 0 ] - 225 ) <= 1, said.get ( ) );

		lens_case spot = one;

		spot.light = 0.0f;
		spot.post.bloom = 4.0f;

		if ( !lens_draw ( report, on, spot, pixels ) )
			break;

		const uint8_t* row = pixels.data ( ) + LENS_TEST_SIZE / 2 * LENS_TEST_SIZE * 4;

		near [ k ] = row [ 36 * 4 ];
		far [ k ] = row [ 60 * 4 ];

	}

	stock::writer said;

	said.add ( "a wide spread takes glow from right beside a light, " ).number ( near [ 0 ] ).add ( " to " ).number ( near [ 1 ] ).add ( ", and gives it to far away, " ).number ( far [ 0 ] ).add ( " to " ).number ( far [ 1 ] );
	report.expect ( near [ 1 ] < near [ 0 ] && far [ 1 ] > far [ 0 ] + 10, said.get ( ) );
	dirt.create ( 2, 1, image::layout::RGBA8 );

	const uint8_t halves [ 8 ] = { 0, 0, 0, 255, 255, 255, 255, 255 };

	stock::bytes_copy ( dirt.row ( 0 ), halves, 8 );

	if ( report.expect ( image::tga_write ( dirt, file ) && os::folder_temp_make ( "lathe-lens", one.root ) == os::file_error::NONE && os::file_replace ( stock::path_join ( one.root, "dirt.tga" ), file.data ( ), file.count ( ) ) == os::file_error::NONE, "a picture of dirt is written" ) ) {

		one.post.dirt = stock::name ( "dirt.tga" );
		one.post.dirt_strength = 1.0f;
		one.post.bloom_tint [ 1 ] = 0.5f;

		if ( lens_draw ( report, on, one, pixels ) ) {

			const uint8_t* right = pixels.data ( ) + ( LENS_TEST_SIZE - 1 ) * 4;

			said = stock::writer ( );
			said.add ( "clean glass shows the glow in its tint, 225 and 207, and dirt doubles it to white: " ).number ( pixels [ 0 ] ).add ( " and " ).number ( pixels [ 1 ] ).add ( ", then " ).number ( right [ 0 ] );
			report.expect ( stock::abs ( pixels [ 0 ] - 225 ) <= 1 && stock::abs ( pixels [ 1 ] - 207 ) <= 1 && right [ 0 ] >= 254, said.get ( ) );

		}

		os::folder_remove_tree ( one.root );

	}

	gpu::device_close ( on );

}

void tests::lens_matches_on_the_graphics_card ( check& report ) {

	gpu_session session;
	lens_case one;
	stock::list < uint8_t > plain;
	stock::list < uint8_t > pixels;
	int32_t worst = 0;
	int32_t apart = 0;

	one.bar = 0.4f;
	one.half_high = 1.2f;
	one.post.lens.half_high = 1.2f;
	one.post.lens.bend = -0.6f;
	one.post.lens.wide = 0.7f;
	one.post.lens.fringe = 3.0f;
	one.post.bloom = 1.0f;
	one.post.bloom_threshold = 0.2f;
	one.post.bloom_spread = 0.7f;
	one.post.smoothing = 1.0f;

	gpu::device on = reference_device_open ( report );
	bool drawn = gpu::device_valid ( on ) && lens_draw ( report, on, one, plain );

	gpu::device_close ( on );

	if ( !drawn || !gpu_begin ( "lens_matches_on_the_graphics_card", report, session ) )
		return;

	drawn = lens_draw ( report, session.device, one, pixels );
	gpu_end ( session );

	for ( int32_t i = 0; drawn && i < plain.count ( ); i++ ) {

		int32_t off = stock::abs ( static_cast < int32_t > ( plain [ i ] ) - static_cast < int32_t > ( pixels [ i ] ) );

		worst = stock::max ( worst, off );
		apart += off > 2 ? 1 : 0;

	}

	stock::writer said;

	said.add ( "a bent, wide and fringed lens gives the same picture on the graphics card: " ).number ( apart ).add ( " of " ).number ( plain.count ( ) ).add ( " values more than 2 apart, the worst by " ).number ( worst );
	report.expect ( drawn && apart < plain.count ( ) / 200, said.get ( ) );

}

void tests::lens_comes_from_the_camera ( check& report ) {

	world::world game;
	lathe::camera_3d lens;
	lathe::post_3d post;
	lathe::lens_3d look;
	play::drawing_eye eye;

	world::world_start ( game );

	world::entity camera = world::world_create ( game );
	double at [ 3 ] = { 0.0, 0.0, 5.0 };

	lens.field_y = 90.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, camera, game.types.camera_3d ), &lens, sizeof ( lathe::camera_3d ) );
	report.expect ( stock::bytes_equal ( world::world_add ( game, camera, game.types.post_3d ), &post, sizeof ( lathe::post_3d ) ), "a new post_3d holds the values the game header gives it" );
	look.bend = -3.0f;
	look.wide = 0.5f;
	look.fringe = 2.0f;
	stock::bytes_copy ( world::world_add ( game, camera, game.types.lens_3d ), &look, sizeof ( lathe::lens_3d ) );
	report.expect ( play::drawing_find_eye ( game, eye ) && eye.post.lens.bend == -1.0f && eye.post.lens.wide == 0.5f && eye.post.lens.fringe == 2.0f && stock::abs ( eye.post.lens.half_high - 1.0f ) < 0.0001f, "lens_3d reaches the view, held in range, with the camera's angle" );

}

void tests::lens_tests ( suite& into ) {

	into.add ( "lens_moves_things_where_its_curve_says", lens_moves_things_where_its_curve_says );
	into.add ( "lens_fringes_part_colors_toward_the_edge", lens_fringes_part_colors_toward_the_edge );
	into.add ( "lens_glow_spreads_tints_and_shows_dirt", lens_glow_spreads_tints_and_shows_dirt );
	into.add ( "lens_matches_on_the_graphics_card", lens_matches_on_the_graphics_card );
	into.add ( "lens_comes_from_the_camera", lens_comes_from_the_camera );

}