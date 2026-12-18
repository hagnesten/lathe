#include "program/capture/capture.h"
#include "program/commands/commands.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "graphics/offscreen/offscreen.h"
#include "image/png/png.h"
#include "fonts/text/layout/layout.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "os/files/files/files.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"

bool program::capture_size ( const char* given, int32_t& width, int32_t& height ) {

	if ( !given )
		return true;

	int32_t length = stock::length ( given );
	uint32_t wide = 0;
	uint32_t high = 0;
	stock::scanned first = stock::scan_natural ( given, length, wide );

	if ( !first.fine || first.used >= length || ( given [ first.used ] != 'x' && given [ first.used ] != 'X' ) )
		return false;

	stock::scanned second = stock::scan_natural ( given + first.used + 1, length - first.used - 1, high );

	if ( !second.fine || first.used + 1 + second.used != length || wide < 16 || high < 16 || wide > 8192 || high > 8192 )
		return false;

	width = static_cast < int32_t > ( wide );
	height = static_cast < int32_t > ( high );

	return true;

}

void program::capture_page_pixels ( stock::list < uint8_t >& out ) {

	out.fill ( CAPTURE_PAGE * CAPTURE_PAGE * 4, 0 );

	for ( int32_t y = 0; y < CAPTURE_PAGE; y++ ) {

		for ( int32_t x = 0; x < CAPTURE_PAGE; x++ ) {

			uint8_t* texel = out.data ( ) + ( y * CAPTURE_PAGE + x ) * 4;
			bool tile = ( ( x / 8 ) + ( y / 8 ) ) % 2 == 0;
			bool edge = x == 0 || y == 0 || x == CAPTURE_PAGE - 1 || y == CAPTURE_PAGE - 1;
			float light = 0.55f + 0.45f * static_cast < float > ( x + y ) / static_cast < float > ( CAPTURE_PAGE * 2 );
			const float base [ 2 ] [ 3 ] = { { 0.18f, 0.75f, 0.68f }, { 0.24f, 0.55f, 0.99f } };

			for ( int32_t c = 0; c < 3; c++ )
				texel [ c ] = static_cast < uint8_t > ( stock::min ( 1.0f, edge ? 0.95f : base [ tile ? 0 : 1 ] [ c ] * light ) * 255.0f + 0.5f );

			texel [ 3 ] = 255;

		}

	}

}

void program::capture_showcase ( graphics::canvas& paint, gpu::texture page, const fonts::face* font, int32_t width, int32_t height ) {

	const float panel [ 4 ] = { 0.105f, 0.118f, 0.137f, 1.0f };
	const float rim [ 4 ] = { 0.165f, 0.184f, 0.212f, 1.0f };
	const float blue [ 4 ] = { 0.24f, 0.55f, 0.99f, 1.0f };
	const float teal [ 4 ] = { 0.18f, 0.75f, 0.68f, 1.0f };
	const float amber [ 4 ] = { 0.98f, 0.71f, 0.2f, 1.0f };
	const float rose [ 4 ] = { 0.94f, 0.35f, 0.42f, 1.0f };
	const float violet [ 4 ] = { 0.55f, 0.42f, 0.95f, 1.0f };
	const float pale [ 4 ] = { 0.85f, 0.87f, 0.9f, 1.0f };
	const float* colors [ 5 ] = { blue, teal, amber, rose, violet };
	const float scale [ 6 ] = { static_cast < float > ( width ) / CAPTURE_WIDTH, 0.0f, 0.0f, static_cast < float > ( height ) / CAPTURE_HEIGHT, 0.0f, 0.0f };
	const char* titles [ 3 ] = { "Shapes", "Gradients", "Sprites" };

	graphics::canvas_transform_push ( paint, scale );
	graphics::canvas_rectangle ( paint, 80, 64, 48, 6, blue );
	graphics::canvas_rectangle ( paint, 136, 64, 24, 6, teal );
	graphics::canvas_rectangle ( paint, 168, 64, 12, 6, amber );

	for ( int32_t p = 0; p < 3; p++ ) {

		float left = 80.0f + static_cast < float > ( p ) * 600.0f;

		graphics::canvas_rounded ( paint, left, 120, 560, 880, 4, panel );
		graphics::canvas_frame ( paint, left, 120, 560, 880, 4, 1, rim );

		if ( font ) {

			fonts::text_layout layout;
			fonts::text_style style;

			style.size = 24.0f * static_cast < float > ( stock::max ( 1, width / CAPTURE_WIDTH ) );
			fonts::layout_text ( *font, titles [ p ], stock::length ( titles [ p ] ), style, layout );
			graphics::canvas_text ( paint, *font, 1, style.size, layout, left + 28, 148, pale );

		}

	}

	for ( int32_t row = 0; row < 3; row++ ) {

		for ( int32_t column = 0; column < 5; column++ ) {

			float x = 140.0f + static_cast < float > ( column ) * 104.0f;
			float y = 240.0f + static_cast < float > ( row ) * 104.0f;
			const float* color = colors [ ( row + column ) % 5 ];

			if ( row == 0 )
				graphics::canvas_circle ( paint, x, y, 12.0f + static_cast < float > ( column ) * 6.0f, color );
			else if ( row == 1 )
				graphics::canvas_rounded ( paint, x - 36, y - 30, 72, 60, static_cast < float > ( column ) * 7.0f, color );
			else
				graphics::canvas_frame ( paint, x - 36, y - 36, 72, 72, static_cast < float > ( column ) * 9.0f, 2.0f + static_cast < float > ( column ), color );

		}

	}

	for ( int32_t i = 0; i < 9; i++ ) {

		float turn = static_cast < float > ( i ) * 0.19635f;
		float length = 380.0f;
		float x0 = 140.0f;
		float y0 = 920.0f;
		graphics::shape line = graphics::shape_line ( x0, y0, x0 + length * stock::cos ( turn ), y0 - length * stock::sin ( turn ), 1.0f + static_cast < float > ( i ), i % 3 == 0 ? graphics::line_cap::ROUND : i % 3 == 1 ? graphics::line_cap::SQUARE : graphics::line_cap::BUTT, colors [ i % 5 ] );

		graphics::canvas_shape ( paint, line );

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		graphics::shape fade = graphics::shape_rectangle ( 740, 220.0f + static_cast < float > ( i ) * 96.0f, 440, 64, colors [ i ] );

		fade.radius = 4.0f;
		fade.fill = graphics::shape_fill::LINEAR;
		fade.gradient [ 0 ] = -220.0f;
		fade.gradient [ 2 ] = 220.0f;

		for ( int32_t c = 0; c < 4; c++ )
			fade.second [ c ] = colors [ ( i + 2 ) % 5 ] [ c ];

		graphics::canvas_shape ( paint, fade );

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		graphics::shape glow = graphics::shape_circle ( 820.0f + static_cast < float > ( i ) * 150.0f, 690.0f, 62.0f, pale );

		glow.fill = graphics::shape_fill::RADIAL;
		glow.gradient [ 2 ] = 62.0f;

		for ( int32_t c = 0; c < 4; c++ )
			glow.second [ c ] = colors [ i + 1 ] [ c ];

		glow.second [ 3 ] = 0.0f;
		graphics::canvas_shape ( paint, glow );

	}

	for ( int32_t i = 0; i < 5; i++ ) {

		graphics::shape turned = graphics::shape_rectangle ( 760.0f + static_cast < float > ( i ) * 88.0f, 840, 48, 48, colors [ i ] );

		turned.angle = static_cast < float > ( i ) * 0.19635f;
		turned.radius = 6.0f;
		graphics::canvas_shape ( paint, turned );

	}

	const float tints [ 3 ] [ 4 ] = { { 1, 1, 1, 1 }, { 1, 0.8f, 0.6f, 1 }, { 0.7f, 0.8f, 1, 0.6f } };

	for ( int32_t i = 0; i < 3; i++ )
		graphics::canvas_sprite ( paint, page, nullptr, 1350.0f + static_cast < float > ( i ) * 148.0f, 220, 128, 128, tints [ i ] );

	const float quarter [ 4 ] = { 0, 0, 32, 32 };

	for ( int32_t i = 0; i < 6; i++ ) {

		float turn = static_cast < float > ( i ) * 0.2618f;
		const float spin [ 6 ] = { stock::cos ( turn ), stock::sin ( turn ), -stock::sin ( turn ), stock::cos ( turn ), 1400.0f + static_cast < float > ( i % 3 ) * 140.0f, 470.0f + static_cast < float > ( i / 3 ) * 150.0f };

		graphics::canvas_transform_push ( paint, spin );
		graphics::canvas_sprite ( paint, page, quarter, -40, -40, 80, 80, nullptr );
		graphics::canvas_transform_pop ( paint );

	}

	graphics::canvas_clip_push ( paint, 1340, 700, 460, 240 );

	for ( int32_t i = 0; i < 12; i++ )
		graphics::canvas_sprite ( paint, page, nullptr, 1300.0f + static_cast < float > ( i ) * 64.0f, 680.0f + static_cast < float > ( i % 4 ) * 50.0f, 96, 96, tints [ i % 3 ] );

	graphics::canvas_clip_pop ( paint );
	graphics::canvas_frame ( paint, 1340, 700, 460, 240, 4, 1, rim );
	graphics::canvas_transform_pop ( paint );

}

bool program::capture_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	capture_scene* scene = static_cast < capture_scene* > ( given );

	capture_showcase ( paint, scene->page, scene->font, scene->width, scene->height );

	return gpu::upload_to_texture ( list, scene->page, 0, 0, scene->page_pixels.data ( ), CAPTURE_PAGE * 4 );

}

bool program::capture_frame ( gpu::device on, int32_t width, int32_t height, const fonts::face* font, stock::list < uint8_t >& pixels, stock::text& why ) {

	capture_scene scene;
	gpu::texture_desc page_desc;
	const float clear [ 4 ] = { 0.071f, 0.078f, 0.09f, 1.0f };

	page_desc.width = CAPTURE_PAGE;
	page_desc.height = CAPTURE_PAGE;
	page_desc.name = "capture page";
	capture_page_pixels ( scene.page_pixels );
	scene.page = gpu::texture_make ( on, page_desc );
	scene.font = font;
	scene.width = width;
	scene.height = height;

	if ( !scene.page.value ) {

		why = stock::text ( "the sprite page could not be made" );

		return false;

	}

	bool fine = graphics::offscreen_draw ( on, width, height, clear, capture_fill, &scene, pixels, why );

	gpu::texture_destroy ( on, scene.page );

	return fine;

}

bool program::capture_save ( const char* file, int32_t width, int32_t height, const stock::list < uint8_t >& pixels ) {

	image::picture shot;
	stock::list < uint8_t > encoded;

	if ( width <= 0 || height <= 0 || pixels.count ( ) < static_cast < int64_t > ( width ) * height * 4 )
		return false;

	shot.create ( width, height, image::layout::RGBA8 );
	stock::bytes_copy ( shot.pixels, pixels.data ( ), shot.bytes ( ) );

	return image::png_write ( shot, encoded ) && os::file_save ( stock::text ( file ), encoded ) == os::file_error::NONE;

}

int32_t program::capture_run ( const stock::list < stock::text >& arguments ) {

	stock::writer out;
	const char* file = option_value ( arguments, "--capture" );
	const char* font_path = option_value ( arguments, "--font" );
	int32_t width = CAPTURE_WIDTH;
	int32_t height = CAPTURE_HEIGHT;

	if ( !file || !capture_size ( option_value ( arguments, "--size" ), width, height ) ) {

		out.add ( "usage: lathe --capture <file.png> [--size WIDTHxHEIGHT] [--reference] [--font file]\n" );
		os::console_write ( out.get ( ), out.size ( ) );

		return 2;

	}

	stock::list < uint8_t > font_bytes;
	fonts::face font;
	bool with_font = font_path ? os::file_load ( stock::text ( font_path ), font_bytes ) == os::file_error::NONE && fonts::face_open ( fonts::view { font_bytes.data ( ), font_bytes.count ( ) }, 0, font ) : fonts::pixel_font_open ( font_bytes, font );

	if ( !with_font ) {

		out.add ( "cannot open the font " ).add ( font_path ? font_path : "Lathe Pixel" ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	gpu::device_options options;
	stock::text why;

	options.overlays_off = true;
	options.backend = option_given ( arguments, "--reference" ) ? gpu::backend_kind::REFERENCE : gpu::backend_kind::VULKAN;

	gpu::device on = gpu::device_open ( options, why );

	if ( !gpu::device_valid ( on ) ) {

		out.add ( "no device: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	int64_t began = os::clock_now ( );
	stock::list < uint8_t > pixels;
	bool drawn = capture_frame ( on, width, height, with_font ? &font : nullptr, pixels, why );
	int64_t taken = os::clock_now ( ) - began;
	stock::text adapter = gpu::device_adapter ( on ).name;

	gpu::device_close ( on );

	if ( !drawn ) {

		out.add ( "the capture failed: " ).add ( why ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	if ( !capture_save ( file, width, height, pixels ) ) {

		out.add ( "cannot write " ).add ( file ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		return 1;

	}

	out.add ( "wrote " ).add ( file ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).add ( " on " ).add ( adapter ).add ( " in " ).fixed ( static_cast < double > ( taken ) / 1000000.0, 1 ).add ( " ms\n" );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}