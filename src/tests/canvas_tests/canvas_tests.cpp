#include "tests/canvas_tests/canvas_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/text_tests/text_tests.h"
#include "graphics/canvas/canvas.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"

bool tests::canvas_scene_draw ( gpu::device on, const fonts::face& font, uint8_t* pixels, int32_t& items ) {

	graphics::canvas paint;

	if ( !graphics::canvas_start ( paint, on, gpu::format::RGBA8_UNORM ) )
		return false;

	gpu::texture_desc page_desc;
	gpu::texture_desc target_desc;
	const uint8_t blue [ 16 ] = { 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255, 255, 0, 0, 255, 255 };
	const float red [ 4 ] = { 1, 0, 0, 1 };
	const float green [ 4 ] = { 0, 1, 0, 1 };
	const float white [ 4 ] = { 1, 1, 1, 1 };
	const float yellow [ 4 ] = { 1, 1, 0, 1 };
	const float magenta [ 4 ] = { 1, 0, 1, 1 };
	const float moved [ 6 ] = { 0.5f, 0.0f, 0.0f, 0.5f, 0.0f, 50.0f };

	page_desc.width = 2;
	page_desc.height = 2;
	target_desc.width = CANVAS_SCENE_SIZE;
	target_desc.height = CANVAS_SCENE_SIZE;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture page = gpu::texture_make ( on, page_desc );
	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer readback = gpu_readback_buffer ( on, CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4 );
	fonts::text_layout layout;
	fonts::text_style style;

	style.size = 20.0f;
	fonts::layout_text ( font, "I", 1, style, layout );
	graphics::canvas_begin ( paint, CANVAS_SCENE_SIZE, CANVAS_SCENE_SIZE );
	graphics::canvas_rectangle ( paint, 4, 4, 24, 24, red );
	graphics::canvas_sprite ( paint, page, nullptr, 12, 12, 16, 16, white );
	graphics::canvas_rectangle ( paint, 20, 20, 12, 12, green );
	graphics::canvas_text ( paint, font, 1, 20.0f, layout, 40.0f, 4.0f, white );
	graphics::canvas_clip_push ( paint, 36, 36, 10, 10 );
	graphics::canvas_rectangle ( paint, 30, 30, 30, 30, yellow );
	graphics::canvas_clip_pop ( paint );
	graphics::canvas_transform_push ( paint, moved );
	graphics::canvas_rectangle ( paint, 0, 0, 16, 16, magenta );
	graphics::canvas_transform_pop ( paint );
	items = paint.items.count ( );

	bool fine = page.value && target.value && readback.value;

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		fine = gpu::upload_to_texture ( list, page, 0, 0, blue, 8 ) && graphics::canvas_upload ( paint, list );
		pass.colors [ 0 ].target = gpu::texture_view ( on, target );
		pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
		pass.color_count = 1;
		pass.width = CANVAS_SCENE_SIZE;
		pass.height = CANVAS_SCENE_SIZE;
		fine = fine && gpu::pass_begin ( list, pass ) && graphics::canvas_draw ( paint, list );
		gpu::pass_end ( list );
		region.width = CANVAS_SCENE_SIZE;
		region.height = CANVAS_SCENE_SIZE;
		fine = fine && gpu::copy_to_buffer ( list, target, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, readback, ticket, 0, pixels, CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4, true );

	}

	graphics::canvas_stop ( paint );
	gpu::texture_destroy ( on, page );
	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, readback );

	return fine;

}

void tests::canvas_keeps_order_clips_and_transforms ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;
	int32_t items = 0;

	pixels.resize ( CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4 );
	report.expect ( canvas_scene_draw ( on, font, pixels.data ( ), items ), "the canvas is drawn" );
	gpu::device_close ( on );

	auto is = [ & ] ( int32_t x, int32_t y, int32_t r, int32_t g, int32_t b ) {

		const uint8_t* p = pixels.data ( ) + ( y * CANVAS_SCENE_SIZE + x ) * 4;

		return p [ 0 ] == r && p [ 1 ] == g && p [ 2 ] == b;

	};

	report.expect ( is ( 6, 6, 255, 0, 0 ) && is ( 26, 13, 0, 0, 255 ) && is ( 22, 22, 0, 255, 0 ), "a shape, a sprite and a shape land in the order they were drawn" );
	report.expect ( is ( 45, 10, 255, 255, 255 ) && is ( 40, 10, 0, 0, 0 ), "text lands between them on its baseline" );
	report.expect ( is ( 40, 40, 255, 255, 0 ) && is ( 34, 34, 0, 0, 0 ) && is ( 46, 40, 0, 0, 0 ) && is ( 45, 45, 255, 255, 0 ), "the clipped rectangle shows only inside its clip" );
	report.expect ( is ( 3, 53, 255, 0, 255 ) && is ( 7, 57, 255, 0, 255 ) && is ( 8, 53, 0, 0, 0 ) && is ( 3, 49, 0, 0, 0 ), "the transform moves and halves the last rectangle" );
	report.same ( items, 6, "consecutive draws of one kind under one clip share an item" );

}

void tests::canvas_matches_vulkan ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;
	int32_t items = 0;

	hardware.resize ( CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4 );
	reference.resize ( CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4 );

	gpu_session session;

	if ( !gpu_begin ( "canvas_matches_vulkan", report, session ) )
		return;

	bool drawn = canvas_scene_draw ( session.device, font, hardware.data ( ), items );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the canvas is drawn on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( canvas_scene_draw ( on, font, reference.data ( ), items ), "and on the reference" );
	gpu::device_close ( on );

	int32_t wrong = 0;

	for ( int32_t i = 0; i < CANVAS_SCENE_SIZE * CANVAS_SCENE_SIZE * 4; i++ )
		wrong += stock::abs ( static_cast < int32_t > ( hardware [ i ] ) - reference [ i ] ) > 1 ? 1 : 0;

	report.same ( wrong, 0, "the canvas matches the hardware within one step" );

}

void tests::canvas_tests ( suite& into ) {

	into.add ( "canvas_keeps_order_clips_and_transforms", canvas_keeps_order_clips_and_transforms );
	into.add ( "canvas_matches_vulkan", canvas_matches_vulkan );

}