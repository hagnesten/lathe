#include "tests/shapes_tests/shapes_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "graphics/shapes/shapes.h"
#include "graphics/sprites/sprites.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::shapes_draw_once ( gpu::device on, graphics::shape_drawer& drawer, uint8_t* pixels ) {

	gpu::texture_desc target_desc;

	target_desc.width = SHAPES_SCENE_SIZE;
	target_desc.height = SHAPES_SCENE_SIZE;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer readback = gpu_readback_buffer ( on, SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4 );
	float camera [ 16 ] = { };
	bool fine = target.value && readback.value;

	graphics::sprites_camera_pixels ( SHAPES_SCENE_SIZE, SHAPES_SCENE_SIZE, true, camera );

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		pass.colors [ 0 ].target = gpu::texture_view ( on, target );
		pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
		pass.color_count = 1;
		pass.width = SHAPES_SCENE_SIZE;
		pass.height = SHAPES_SCENE_SIZE;
		fine = gpu::pass_begin ( list, pass ) && graphics::shapes_draw ( drawer, list, camera, 1.0f, 1.0f );
		gpu::pass_end ( list );
		region.width = SHAPES_SCENE_SIZE;
		region.height = SHAPES_SCENE_SIZE;
		fine = fine && gpu::copy_to_buffer ( list, target, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, readback, ticket, 0, pixels, SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4, true );

	}

	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, readback );

	return fine;

}

bool tests::shapes_scene_draw ( gpu::device on, uint8_t* pixels ) {

	graphics::shape_drawer drawer;

	if ( !graphics::shapes_begin ( drawer, on, gpu::format::RGBA8_UNORM ) )
		return false;

	const float red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
	const float green [ 4 ] = { 0.0f, 1.0f, 0.0f, 1.0f };
	const float blue [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	graphics::shapes_add ( drawer, graphics::shape_rectangle ( 8.0f, 8.0f, 16.0f, 16.0f, red ) );
	graphics::shapes_add ( drawer, graphics::shape_rectangle ( 30.5f, 8.0f, 4.0f, 4.0f, red ) );
	graphics::shapes_add ( drawer, graphics::shape_circle ( 48.0f, 16.0f, 8.0f, green ) );

	graphics::shape rounded = graphics::shape_rectangle ( 8.0f, 28.0f, 16.0f, 12.0f, blue );

	rounded.radius = 6.0f;
	graphics::shapes_add ( drawer, rounded );

	graphics::shape ring = graphics::shape_rectangle ( 28.0f, 28.0f, 12.0f, 12.0f, white );

	ring.outline = 2.0f;
	graphics::shapes_add ( drawer, ring );
	graphics::shapes_add ( drawer, graphics::shape_line ( 8.0f, 50.0f, 30.0f, 50.0f, 4.0f, graphics::line_cap::ROUND, green ) );

	graphics::shape fade = graphics::shape_rectangle ( 40.0f, 44.0f, 20.0f, 8.0f, black );

	fade.fill = graphics::shape_fill::LINEAR;
	fade.gradient [ 0 ] = -10.0f;
	fade.gradient [ 2 ] = 10.0f;

	for ( int32_t i = 0; i < 4; i++ )
		fade.second [ i ] = white [ i ];

	graphics::shapes_add ( drawer, fade );

	graphics::shape turned = graphics::shape_rectangle ( 44.0f, 26.0f, 10.0f, 10.0f, white );

	turned.angle = 0.7853981633974483f;
	graphics::shapes_add ( drawer, turned );

	bool fine = shapes_draw_once ( on, drawer, pixels );

	graphics::shapes_end ( drawer );

	return fine;

}

void tests::shape_helpers_place_lines_and_circles ( check& report ) {

	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	graphics::shape line = graphics::shape_line ( 0.0f, 0.0f, 0.0f, 10.0f, 2.0f, graphics::line_cap::BUTT, white );

	report.expect ( line.center [ 0 ] == 0.0f && line.center [ 1 ] == 5.0f && line.size [ 0 ] == 10.0f && line.size [ 1 ] == 2.0f, "a butt line is a box exactly as long as the line" );
	report.expect ( stock::abs ( line.angle - 1.5707963f ) < 1e-6f, "turned along the line" );
	line = graphics::shape_line ( 0.0f, 0.0f, 10.0f, 0.0f, 2.0f, graphics::line_cap::SQUARE, white );
	report.expect ( line.size [ 0 ] == 12.0f && line.radius == 0.0f, "square caps add half the width at each end" );
	line = graphics::shape_line ( 0.0f, 0.0f, 10.0f, 0.0f, 2.0f, graphics::line_cap::ROUND, white );
	report.expect ( line.size [ 0 ] == 12.0f && line.radius == 1.0f, "round caps add the same and round the box by half the width" );

	graphics::shape circle = graphics::shape_circle ( 3.0f, 4.0f, 5.0f, white );
	graphics::shape_instance made;

	report.expect ( circle.kind == graphics::shape_kind::ELLIPSE && circle.size [ 0 ] == 10.0f, "a circle is an ellipse as wide as its diameter" );
	circle.fill = graphics::shape_fill::RADIAL;
	graphics::shape_instance_fill ( circle, made );
	report.same ( static_cast < int64_t > ( sizeof ( graphics::shape_instance ) ), SHAPE_INSTANCE_BYTES, "an instance is 56 bytes" );
	report.expect ( made.kind == ( 1u | 2u << 4 ) && made.half_size [ 0 ] == 5.0f && made.color [ 3 ] == 255, "the instance packs kind and fill, half sizes and byte colors" );

}

void tests::shapes_resolve_edges_on_the_reference ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;

	pixels.resize ( SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4 );
	report.expect ( shapes_scene_draw ( on, pixels.data ( ) ), "the shape scene is drawn" );
	gpu::device_close ( on );

	auto channel = [ & ] ( int32_t x, int32_t y, int32_t c ) { return static_cast < int32_t > ( pixels [ ( y * SHAPES_SCENE_SIZE + x ) * 4 + c ] ); };
	auto is = [ & ] ( int32_t x, int32_t y, int32_t r, int32_t g, int32_t b, int32_t room ) { return stock::abs ( channel ( x, y, 0 ) - r ) <= room && stock::abs ( channel ( x, y, 1 ) - g ) <= room && stock::abs ( channel ( x, y, 2 ) - b ) <= room; };

	report.expect ( is ( 8, 8, 255, 0, 0, 0 ) && is ( 23, 23, 255, 0, 0, 0 ) && is ( 7, 8, 0, 0, 0, 0 ) && is ( 24, 23, 0, 0, 0, 0 ), "a box on whole pixels covers exactly its pixels with no blur" );
	report.expect ( is ( 30, 9, 128, 0, 0, 1 ) && is ( 31, 9, 255, 0, 0, 0 ), "an edge through a pixel's center covers half of it" );
	report.expect ( is ( 48, 16, 0, 255, 0, 0 ) && is ( 41, 16, 0, 255, 0, 0 ) && is ( 42, 9, 0, 0, 0, 0 ), "the circle is full inside and empty past its corner" );
	report.expect ( is ( 16, 34, 0, 0, 255, 0 ) && is ( 8, 28, 0, 0, 0, 0 ) && is ( 10, 34, 0, 0, 255, 0 ), "the rounded box loses its corners but keeps its sides" );
	report.expect ( is ( 28, 34, 255, 255, 255, 0 ) && is ( 29, 34, 255, 255, 255, 0 ) && is ( 30, 34, 0, 0, 0, 0 ) && is ( 34, 34, 0, 0, 0, 0 ), "the outline is two pixels wide on the inside of the edge, hollow in the middle" );
	report.expect ( is ( 20, 49, 0, 255, 0, 0 ) && is ( 20, 50, 0, 255, 0, 0 ) && is ( 20, 47, 0, 0, 0, 0 ) && is ( 29, 49, 0, 255, 0, 0 ) && is ( 33, 49, 0, 0, 0, 0 ), "the line is four pixels thick with a round cap" );

	bool rising = true;

	for ( int32_t x = 41; x < 59; x++ )
		rising = rising && channel ( x + 1, 48, 0 ) >= channel ( x, 48, 0 ) && channel ( x, 48, 0 ) == channel ( x, 48, 1 );

	report.expect ( rising && channel ( 40, 48, 0 ) < 20 && channel ( 59, 48, 0 ) > 235, "the linear gradient runs from black to white across the box" );
	report.expect ( is ( 49, 31, 255, 255, 255, 0 ) && is ( 49, 25, 255, 255, 255, 0 ) && is ( 44, 26, 0, 0, 0, 0 ), "the box turned an eighth reaches above its old top edge and leaves its old corner empty" );

}

void tests::shapes_match_vulkan ( check& report ) {

	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;

	hardware.resize ( SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4 );
	reference.resize ( SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4 );

	gpu_session session;

	if ( !gpu_begin ( "shapes_match_vulkan", report, session ) )
		return;

	bool drawn = shapes_scene_draw ( session.device, hardware.data ( ) );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the shape scene is drawn on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( shapes_scene_draw ( on, reference.data ( ) ), "and on the reference" );
	gpu::device_close ( on );

	int32_t wrong = 0;
	int32_t first = -1;
	int32_t worst = 0;

	for ( int32_t i = 0; i < SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE; i++ ) {

		int32_t miss = 0;

		for ( int32_t c = 0; c < 4; c++ )
			miss = stock::max ( miss, stock::abs ( static_cast < int32_t > ( hardware [ i * 4 + c ] ) - reference [ i * 4 + c ] ) );

		worst = stock::max ( worst, miss );

		if ( miss > 2 && wrong++ == 0 )
			first = i;

	}

	stock::writer line;

	line.add ( "the shapes match the hardware within two steps (worst " ).number ( worst );

	if ( first >= 0 )
		line.add ( ", first beyond at " ).number ( first % SHAPES_SCENE_SIZE ).letter ( ',' ).number ( first / SHAPES_SCENE_SIZE );

	line.letter ( ')' );
	report.same ( wrong, 0, line.get ( ) );

}

void tests::shapes_keep_thin_lines_whole ( check& report ) {

	graphics::shape_drawer drawer;
	stock::list < uint8_t > pixels;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	gpu::device on = reference_device_open ( report );
	int32_t least = 255;
	int32_t most = 0;

	if ( !gpu::device_valid ( on ) )
		return;

	pixels.resize ( SHAPES_SCENE_SIZE * SHAPES_SCENE_SIZE * 4 );

	bool fine = graphics::shapes_begin ( drawer, on, gpu::format::RGBA8_UNORM );

	for ( int32_t i = 0; i < 8; i++ ) {

		float y = static_cast < float > ( i ) * 8.125f + 3.5f;

		graphics::shapes_add ( drawer, graphics::shape_line ( 4.0f, y, 28.0f, y, 0.7f, i % 2 == 0 ? graphics::line_cap::BUTT : graphics::line_cap::ROUND, white ) );

		graphics::shape ring = graphics::shape_rectangle ( 34.0f, y - 2.0f, 26.0f, 4.0f, white );

		ring.outline = 0.7f;
		graphics::shapes_add ( drawer, ring );

	}

	fine = fine && shapes_draw_once ( on, drawer, pixels.data ( ) );

	for ( int32_t i = 0; fine && i < 16; i++ ) {

		int32_t sum = 0;

		for ( int32_t row = 0; row < 8; row++ )
			sum += pixels [ ( ( i / 2 * 65 / 8 + row ) * SHAPES_SCENE_SIZE + ( i % 2 == 0 ? 16 : 46 ) ) * 4 ];

		sum = i % 2 == 0 ? sum : sum / 2;
		least = stock::min ( least, sum );
		most = stock::max ( most, sum );

	}

	report.expect ( fine && least >= 173 && most <= 184, stock::writer ( ).add ( "lines and outlines 0.7 of a pixel thick show 179 of 255 wherever they fall between two rows: " ).number ( least ).add ( " to " ).number ( most ).take ( ).get ( ) );
	graphics::shapes_end ( drawer );
	gpu::device_close ( on );

}
void tests::shapes_tests ( suite& into ) {

	into.add ( "shapes_keep_thin_lines_whole", shapes_keep_thin_lines_whole );
	into.add ( "shape_helpers_place_lines_and_circles", shape_helpers_place_lines_and_circles );
	into.add ( "shapes_resolve_edges_on_the_reference", shapes_resolve_edges_on_the_reference );
	into.add ( "shapes_match_vulkan", shapes_match_vulkan );

}