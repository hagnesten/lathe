#include "tests/sprites_tests/sprites_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "graphics/sprites/sprites.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::sprites_scene_draw ( gpu::device on, uint8_t* pixels, int32_t& draws ) {

	graphics::sprite_drawer drawer;

	if ( !graphics::sprites_begin ( drawer, on, gpu::format::RGBA8_UNORM, true, false ) )
		return false;

	gpu::texture_desc page_desc;
	gpu::texture_desc target_desc;
	uint8_t first [ 64 ] = { };
	const uint8_t second [ 16 ] = { 255, 255, 0, 255, 0, 255, 255, 255, 255, 0, 255, 255, 255, 255, 255, 255 };

	for ( int32_t y = 0; y < 4; y++ ) {

		for ( int32_t x = 0; x < 4; x++ ) {

			uint8_t* texel = first + ( y * 4 + x ) * 4;

			texel [ 0 ] = static_cast < uint8_t > ( x * 85 );
			texel [ 1 ] = static_cast < uint8_t > ( y * 85 );
			texel [ 2 ] = static_cast < uint8_t > ( 255 - ( x + y ) * 30 );
			texel [ 3 ] = 255;

		}

	}

	page_desc.width = 4;
	page_desc.height = 4;
	target_desc.width = SPRITES_SCENE_SIZE;
	target_desc.height = SPRITES_SCENE_SIZE;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture page_a = gpu::texture_make ( on, page_desc );

	page_desc.width = 2;
	page_desc.height = 2;

	gpu::texture page_b = gpu::texture_make ( on, page_desc );
	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer readback = gpu_readback_buffer ( on, SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE * 4 );
	graphics::sprite one;

	one.pivot [ 0 ] = 0.0f;
	one.pivot [ 1 ] = 0.0f;
	one.size [ 0 ] = 16.0f;
	one.size [ 1 ] = 16.0f;
	one.page = page_a;
	one.position [ 0 ] = 4.0f;
	one.position [ 1 ] = 4.0f;
	graphics::sprites_add ( drawer, one );
	one.position [ 0 ] = 24.0f;
	one.flip_x = true;
	graphics::sprites_add ( drawer, one );
	one.flip_x = false;
	one.page = page_b;
	one.pivot [ 0 ] = 0.5f;
	one.pivot [ 1 ] = 0.5f;
	one.position [ 0 ] = 52.0f;
	one.position [ 1 ] = 12.0f;
	one.angle = 1.5707963267948966f;
	graphics::sprites_add ( drawer, one );
	one.angle = 0.0f;
	one.pivot [ 0 ] = 0.0f;
	one.pivot [ 1 ] = 0.0f;
	one.page = page_a;
	one.size [ 0 ] = 8.0f;
	one.size [ 1 ] = 8.0f;
	one.position [ 0 ] = 8.0f;
	one.position [ 1 ] = 44.0f;
	graphics::sprites_add ( drawer, one );
	one.page = page_b;
	one.size [ 0 ] = 16.0f;
	one.size [ 1 ] = 16.0f;
	one.position [ 0 ] = 40.0f;
	one.tint [ 3 ] = 0.5f;
	graphics::sprites_add ( drawer, one );
	one.tint [ 0 ] = 0.5f;
	one.tint [ 1 ] = 0.5f;
	one.tint [ 2 ] = 0.5f;
	one.tint [ 3 ] = 1.0f;
	one.position [ 0 ] = 0.0f;
	one.position [ 1 ] = 40.0f;
	one.size [ 0 ] = 64.0f;
	one.size [ 1 ] = 24.0f;
	one.layer = -1;
	graphics::sprites_add ( drawer, one );

	float camera [ 16 ] = { };
	bool fine = page_a.value && page_b.value && target.value && readback.value;

	graphics::sprites_camera_pixels ( SPRITES_SCENE_SIZE, SPRITES_SCENE_SIZE, true, camera );

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		fine = gpu::upload_to_texture ( list, page_a, 0, 0, first, 16 ) && gpu::upload_to_texture ( list, page_b, 0, 0, second, 8 );
		pass.colors [ 0 ].target = gpu::texture_view ( on, target );
		pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
		pass.color_count = 1;
		pass.width = SPRITES_SCENE_SIZE;
		pass.height = SPRITES_SCENE_SIZE;
		fine = fine && gpu::pass_begin ( list, pass ) && graphics::sprites_draw ( drawer, list, camera );
		gpu::pass_end ( list );
		region.width = SPRITES_SCENE_SIZE;
		region.height = SPRITES_SCENE_SIZE;
		fine = fine && gpu::copy_to_buffer ( list, target, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, readback, ticket, 0, pixels, SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE * 4, true );

	}

	draws = drawer.draws;
	graphics::sprites_end ( drawer );
	gpu::texture_destroy ( on, page_a );
	gpu::texture_destroy ( on, page_b );
	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, readback );

	return fine;

}

void tests::sprites_sort_by_layer_and_batch_by_page ( check& report ) {

	graphics::sprite_drawer drawer;
	graphics::sprite one;
	const uint32_t pages [ 6 ] = { 1, 1, 2, 1, 2, 2 };
	const int32_t layers [ 6 ] = { 0, 0, 0, -1, 1, 0 };

	for ( int32_t i = 0; i < 6; i++ ) {

		one.page.value = pages [ i ];
		one.layer = layers [ i ];
		one.order = static_cast < float > ( 6 - i );
		graphics::sprites_add ( drawer, one );

	}

	graphics::sprites_sort ( drawer );

	stock::writer seen;

	for ( int32_t index : drawer.sorted )
		seen.number ( index );

	report.same ( stock::text ( seen.get ( ) ), "301254", "layers first, then the order sprites were added in" );
	report.same ( drawer.batches.count ( ), 2, "neighbors on one page share a batch, across layers too" );
	drawer.sorting = graphics::sprite_sorting::ORDER;
	graphics::sprites_sort ( drawer );

	stock::writer ordered;

	for ( int32_t index : drawer.sorted )
		ordered.number ( index );

	report.same ( stock::text ( ordered.get ( ) ), "352104", "with order sorting, each layer runs by its order key" );

}

void tests::sprite_instances_pack_into_32_bytes ( check& report ) {

	graphics::sprite one;
	graphics::sprite_instance made;

	report.same ( static_cast < int64_t > ( sizeof ( graphics::sprite_instance ) ), SPRITE_INSTANCE_BYTES, "an instance is 32 bytes" );
	one.position [ 0 ] = 10.0f;
	one.position [ 1 ] = 20.0f;
	one.size [ 0 ] = 8.0f;
	one.size [ 1 ] = 4.0f;
	one.pivot [ 0 ] = 0.0f;
	one.pivot [ 1 ] = 0.0f;
	one.source [ 0 ] = 16.0f;
	one.source [ 1 ] = 0.0f;
	one.source [ 2 ] = 16.0f;
	one.source [ 3 ] = 32.0f;
	graphics::sprite_instance_fill ( one, 64, 64, false, made );
	report.expect ( made.center [ 0 ] == 14.0f && made.center [ 1 ] == 22.0f, "a corner pivot moves the center by half the size" );
	report.expect ( made.uv_low [ 0 ] == 16384 && made.uv_high [ 0 ] == 32768 && made.uv_low [ 1 ] == 32768 && made.uv_high [ 1 ] == 0, "with Y up, the sprite's bottom samples the bottom of its source" );
	graphics::sprite_instance_fill ( one, 64, 64, true, made );
	report.expect ( made.uv_low [ 1 ] == 0 && made.uv_high [ 1 ] == 32768, "with Y down, its top samples the top" );
	one.flip_x = true;
	graphics::sprite_instance_fill ( one, 64, 64, true, made );
	report.expect ( made.uv_low [ 0 ] == 32768 && made.uv_high [ 0 ] == 16384, "flipping swaps the source edges" );
	one.tint [ 1 ] = 0.5f;
	graphics::sprite_instance_fill ( one, 64, 64, true, made );
	report.expect ( made.tint [ 0 ] == 255 && made.tint [ 1 ] == 128, "tints are stored as bytes" );

}

void tests::sprites_draw_exactly_on_the_reference ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	int32_t draws = 0;

	pixels.resize ( SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE * 4 );
	report.expect ( sprites_scene_draw ( on, pixels.data ( ), draws ), "the sprite scene is drawn" );
	gpu::device_close ( on );

	auto at = [ & ] ( int32_t x, int32_t y, int32_t r, int32_t g, int32_t b ) {

		const uint8_t* p = pixels.data ( ) + ( y * SPRITES_SCENE_SIZE + x ) * 4;

		return stock::abs ( p [ 0 ] - r ) <= 1 && stock::abs ( p [ 1 ] - g ) <= 1 && stock::abs ( p [ 2 ] - b ) <= 1;

	};

	bool page = true;
	bool flipped = true;

	for ( int32_t j = 0; j < 4; j++ ) {

		for ( int32_t i = 0; i < 4; i++ ) {

			page = page && at ( 4 + i * 4 + 1, 4 + j * 4 + 2, i * 85, j * 85, 255 - ( i + j ) * 30 );
			flipped = flipped && at ( 24 + i * 4 + 2, 4 + j * 4 + 1, ( 3 - i ) * 85, j * 85, 255 - ( 3 - i + j ) * 30 );

		}

	}

	report.expect ( page, "each texel of the page covers its 4 by 4 block, top row at the top" );
	report.expect ( flipped, "the flipped sprite shows the page mirrored" );
	report.expect ( at ( 56, 8, 255, 255, 0 ) && at ( 48, 8, 255, 0, 255 ) && at ( 48, 16, 255, 255, 255 ) && at ( 56, 16, 0, 255, 255 ), "the sprite turned a quarter moves each corner texel one corner along" );
	report.expect ( at ( 9, 45, 0, 0, 255 ), "a layer 0 sprite added before the layer -1 band is drawn on top of it" );
	report.expect ( at ( 60, 60, 128, 128, 128 ), "the band is tinted to half its texel" );
	report.expect ( at ( 44, 48, 128, 191, 64 ), "the half-clear sprite blends over the band" );
	report.expect ( at ( 30, 30, 0, 0, 0 ), "pixels no sprite covers keep the clear color" );
	report.same ( draws, 5, "six sprites on two pages take five draws" );

}

void tests::sprites_match_vulkan ( check& report ) {

	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;
	int32_t draws = 0;

	hardware.resize ( SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE * 4 );
	reference.resize ( SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE * 4 );

	gpu_session session;

	if ( !gpu_begin ( "sprites_match_vulkan", report, session ) )
		return;

	bool drawn = sprites_scene_draw ( session.device, hardware.data ( ), draws );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the sprite scene is drawn on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( sprites_scene_draw ( on, reference.data ( ), draws ), "and on the reference" );
	gpu::device_close ( on );

	int32_t wrong = 0;
	int32_t first = -1;

	for ( int32_t i = 0; i < SPRITES_SCENE_SIZE * SPRITES_SCENE_SIZE; i++ ) {

		bool close = true;

		for ( int32_t c = 0; c < 4; c++ )
			close = close && stock::abs ( static_cast < int32_t > ( hardware [ i * 4 + c ] ) - reference [ i * 4 + c ] ) <= 1;

		if ( !close && wrong++ == 0 )
			first = i;

	}

	stock::writer line;

	line.add ( "the sprites match the hardware within one step" );

	if ( first >= 0 )
		line.add ( " (first difference at " ).number ( first % SPRITES_SCENE_SIZE ).letter ( ',' ).number ( first / SPRITES_SCENE_SIZE ).letter ( ')' );

	report.same ( wrong, 0, line.get ( ) );

}

void tests::sprites_tests ( suite& into ) {

	into.add ( "sprites_sort_by_layer_and_batch_by_page", sprites_sort_by_layer_and_batch_by_page );
	into.add ( "sprite_instances_pack_into_32_bytes", sprite_instances_pack_into_32_bytes );
	into.add ( "sprites_draw_exactly_on_the_reference", sprites_draw_exactly_on_the_reference );
	into.add ( "sprites_match_vulkan", sprites_match_vulkan );

}