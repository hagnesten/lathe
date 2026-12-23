#include "tests/gpu_drawing_tests/gpu_drawing_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/window_tests/window_tests.h"
#include "gpu/frames/frames.h"
#include "gpu/surfaces/surfaces.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "gpu/keeping/keeping.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "os/window/window/window.h"
#include "stock/math/scalar/scalar.h"

bool tests::gpu_triangle_kit_make ( gpu::device on, gpu_triangle_kit& kit, int32_t size ) {

	stock::list < uint32_t > vertex_words;
	stock::list < uint32_t > pixel_words;
	gpu::shader_desc vertex_desc;
	gpu::shader_desc pixel_desc;
	gpu::pipeline_desc desc;
	gpu::texture_desc picture;

	program::triangle_vertex_words ( vertex_words );
	program::triangle_pixel_words ( pixel_words );
	vertex_desc.stage = gpu::shader_stage::VERTEX;
	vertex_desc.words = vertex_words.data ( );
	vertex_desc.word_count = vertex_words.count ( );
	pixel_desc.stage = gpu::shader_stage::PIXEL;
	pixel_desc.words = pixel_words.data ( );
	pixel_desc.word_count = pixel_words.count ( );
	kit.vertex = gpu::shader_make ( on, vertex_desc );
	kit.pixel = gpu::shader_make ( on, pixel_desc );
	desc.vertex = kit.vertex;
	desc.pixel = kit.pixel;
	desc.draw_data_size = TRIANGLE_DRAW_DATA;
	desc.colors [ 0 ] = gpu::format::RGBA8_UNORM;
	desc.color_count = 1;
	desc.name = "test triangle";
	kit.drawn = gpu::pipeline_make ( on, desc );
	picture.pixels = gpu::format::RGBA8_UNORM;
	picture.width = size;
	picture.height = size;
	picture.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	kit.target = gpu::texture_make ( on, picture );
	kit.readback = gpu_readback_buffer ( on, static_cast < int64_t > ( size ) * size * 4 );

	return kit.vertex.value && kit.pixel.value && kit.drawn.value && kit.target.value && kit.readback.value;

}

void tests::gpu_triangle_kit_drop ( gpu::device on, gpu_triangle_kit& kit ) {

	gpu::pipeline_destroy ( on, kit.drawn );
	gpu::shader_destroy ( on, kit.vertex );
	gpu::shader_destroy ( on, kit.pixel );
	gpu::texture_destroy ( on, kit.target );
	gpu::buffer_destroy ( on, kit.readback );

}

bool tests::gpu_triangle_picture ( gpu::device on, gpu_triangle_kit& kit, const program::triangle_corners& corners, int32_t size, uint8_t* pixels ) {

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	gpu::pass_desc pass;
	gpu::texture_copy region;

	pass.colors [ 0 ].target = gpu::texture_view ( on, kit.target );
	pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
	pass.color_count = 1;
	pass.width = size;
	pass.height = size;
	region.width = size;
	region.height = size;

	bool drawn = gpu::pass_begin ( list, pass ) && gpu::pipeline_set ( list, kit.drawn ) && gpu::draw_data ( list, &corners, TRIANGLE_DRAW_DATA ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );
	drawn = drawn && gpu::copy_to_buffer ( list, kit.target, kit.readback, region );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );

	return drawn && gpu::read ( on, kit.readback, ticket, 0, pixels, static_cast < int64_t > ( size ) * size * 4, true );

}

uint32_t tests::gpu_texture_layout ( gpu::texture picture ) {

	gpu::texture_record* held = gpu::devices_now.open->textures.find ( picture.value );

	return held ? static_cast < gpu::vulkan_texture_object* > ( held->native )->layout : VULKAN_LAYOUT_UNDEFINED;

}

void tests::gpu_pictures_can_be_read_before_anything_is_drawn_into_them ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_pictures_can_be_read_before_anything_is_drawn_into_them", report, session ) )
		return;

	gpu_triangle_kit kit;
	gpu::texture_desc desc;

	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.width = 16;
	desc.height = 16;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;

	gpu::texture picture = gpu::texture_make ( session.device, desc );

	if ( report.expect ( picture.value && gpu_triangle_kit_make ( session.device, kit, 16 ), "the pictures and the triangle are made" ) ) {

		program::triangle_corners corners;
		uint8_t pixels [ 16 * 16 * 4 ];

		report.expect ( gpu_triangle_picture ( session.device, kit, corners, 16, pixels ), "a pass draws into another picture" );
		report.same ( static_cast < int64_t > ( gpu_texture_layout ( picture ) ), static_cast < int64_t > ( VULKAN_LAYOUT_SHADER_READ ), "the layout of a picture nothing was drawn into, after that pass" );

	}

	gpu_triangle_kit_drop ( session.device, kit );
	gpu::texture_destroy ( session.device, picture );
	gpu_end ( session );

}

void tests::gpu_triangle_lands_with_clip_space_y_up ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_triangle_lands_with_clip_space_y_up", report, session ) )
		return;

	gpu_triangle_kit kit;
	program::triangle_corners corners;
	const float spots [ 3 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 1.0f } };
	stock::list < uint8_t > pixels;

	pixels.resize ( 64 * 64 * 4 );

	for ( int32_t i = 0; i < 3; i++ ) {

		corners.positions [ i ] [ 0 ] = spots [ i ] [ 0 ];
		corners.positions [ i ] [ 1 ] = spots [ i ] [ 1 ];
		corners.positions [ i ] [ 3 ] = 1.0f;
		corners.colors [ i ] [ 0 ] = 1.0f;
		corners.colors [ i ] [ 3 ] = 1.0f;

	}

	report.expect ( gpu_triangle_kit_make ( session.device, kit, 64 ), "shaders, a pipeline and a target are made" );
	report.expect ( gpu_triangle_picture ( session.device, kit, corners, 64, pixels.data ( ) ), "the triangle is drawn and read back" );

	auto red = [ & ] ( int32_t x, int32_t y ) { return pixels [ ( y * 64 + x ) * 4 ] == 255 && pixels [ ( y * 64 + x ) * 4 + 1 ] == 0; };
	auto black = [ & ] ( int32_t x, int32_t y ) { return pixels [ ( y * 64 + x ) * 4 ] == 0 && pixels [ ( y * 64 + x ) * 4 + 3 ] == 255; };
	int32_t covered = 0;
	int32_t right = 0;

	for ( int32_t y = 0; y < 64; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			covered += red ( x, y ) ? 1 : 0;

			if ( x != y && x != y - 1 && x != y + 1 )
				right += ( x < y ) == red ( x, y ) ? 1 : 0;

		}

	}

	report.expect ( red ( 2, 61 ) && red ( 5, 40 ), "clip-space minus one in Y is the bottom of the picture" );
	report.expect ( black ( 61, 2 ) && black ( 40, 5 ), "and the top right stays clear" );
	report.same ( right, 64 * 64 - 64 * 3 + 2, "every pixel away from the diagonal is on the right side" );
	report.expect ( covered >= 64 * 63 / 2 - 64 && covered <= 64 * 65 / 2 + 64, "about half the picture is covered" );
	gpu_triangle_kit_drop ( session.device, kit );
	gpu_end ( session );

}

void tests::gpu_vertex_colors_blend_across_the_triangle ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_vertex_colors_blend_across_the_triangle", report, session ) )
		return;

	gpu_triangle_kit kit;
	program::triangle_corners corners;
	const float spots [ 3 ] [ 2 ] = { { -1.0f, -1.0f }, { 3.0f, -1.0f }, { -1.0f, 3.0f } };
	stock::list < uint8_t > pixels;

	pixels.resize ( 64 * 64 * 4 );

	for ( int32_t i = 0; i < 3; i++ ) {

		corners.positions [ i ] [ 0 ] = spots [ i ] [ 0 ];
		corners.positions [ i ] [ 1 ] = spots [ i ] [ 1 ];
		corners.positions [ i ] [ 3 ] = 1.0f;
		corners.colors [ i ] [ i ] = 1.0f;
		corners.colors [ i ] [ 3 ] = 1.0f;

	}

	report.expect ( gpu_triangle_kit_make ( session.device, kit, 64 ), "the kit is made" );
	report.expect ( gpu_triangle_picture ( session.device, kit, corners, 64, pixels.data ( ) ), "a full-screen triangle is drawn" );

	int32_t worst = 0;

	for ( int32_t y = 0; y < 64; y += 7 ) {

		for ( int32_t x = 0; x < 64; x += 7 ) {

			double u = ( x + 0.5 ) / 64.0;
			double v = 1.0 - ( y + 0.5 ) / 64.0;
			double wanted [ 3 ] = { 1.0 - ( u + v ) / 2.0, u / 2.0, v / 2.0 };

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t expected = static_cast < int32_t > ( stock::round ( wanted [ c ] * 255.0 ) );
				int32_t got = pixels [ ( y * 64 + x ) * 4 + c ];
				int32_t miss = got > expected ? got - expected : expected - got;

				worst = miss > worst ? miss : worst;

			}

		}

	}

	report.expect ( worst <= 2, "colors follow the barycentric weights of the corners within two steps" );
	gpu_triangle_kit_drop ( session.device, kit );
	gpu_end ( session );

}

void tests::gpu_area_pass_check ( gpu::device on, check& report ) {

	gpu_triangle_kit kit;
	program::triangle_corners corners;
	const float spots [ 3 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };
	stock::list < uint8_t > pixels;
	int32_t wrong = 0;

	pixels.resize ( 32 * 32 * 4 );

	for ( int32_t i = 0; i < 3; i++ ) {

		corners.positions [ i ] [ 0 ] = spots [ i ] [ 0 ];
		corners.positions [ i ] [ 1 ] = spots [ i ] [ 1 ];
		corners.positions [ i ] [ 3 ] = 1.0f;
		corners.colors [ i ] [ 1 ] = 1.0f;
		corners.colors [ i ] [ 3 ] = 1.0f;

	}

	if ( !report.expect ( gpu_triangle_kit_make ( on, kit, 32 ), "the triangle pipeline and a 32 pixel target are made" ) )
		return;

	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	gpu::pass_desc whole;
	gpu::texture_copy region;

	whole.colors [ 0 ].target = gpu::texture_view ( on, kit.target );
	whole.colors [ 0 ].clear.real [ 0 ] = 1.0f;
	whole.color_count = 1;
	whole.width = 32;
	whole.height = 32;
	region.width = 32;
	region.height = 32;

	gpu::pass_desc area = whole;

	area.colors [ 0 ].clear.real [ 0 ] = 0.0f;
	area.colors [ 0 ].clear.real [ 2 ] = 1.0f;
	area.left = 8;
	area.top = 4;
	area.width = 16;
	area.height = 12;

	bool drawn = gpu::pass_begin ( list, whole );

	gpu::pass_end ( list );
	drawn = drawn && gpu::pass_begin ( list, area ) && gpu::pipeline_set ( list, kit.drawn ) && gpu::draw_data ( list, &corners, TRIANGLE_DRAW_DATA ) && gpu::draw ( list, 3 );
	gpu::pass_end ( list );
	drawn = drawn && gpu::copy_to_buffer ( list, kit.target, kit.readback, region );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );
	drawn = drawn && gpu::read ( on, kit.readback, ticket, 0, pixels.data ( ), pixels.count ( ), true );

	for ( int32_t y = 0; y < 32; y++ ) {

		for ( int32_t x = 0; x < 32; x++ ) {

			bool inside = x >= 8 && x < 24 && y >= 4 && y < 16;
			float across = ( static_cast < float > ( x ) - 7.5f ) / 16.0f;
			float up = 1.0f - ( static_cast < float > ( y ) - 3.5f ) / 12.0f;

			if ( inside && stock::abs ( up - across ) < 0.05f )
				continue;

			int32_t wanted = !inside ? 0 : up > across ? 1 : 2;

			for ( int32_t i = 0; i < 3; i++ )
				wrong += pixels [ ( y * 32 + x ) * 4 + i ] != ( i == wanted ? 255 : 0 ) ? 1 : 0;

		}

	}

	report.expect ( drawn && wrong == 0, "a pass over 16 by 12 pixels clears and draws there alone, with clip space spanning the area" );
	gpu_triangle_kit_drop ( on, kit );

}

void tests::gpu_passes_over_an_area_leave_the_rest ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_passes_over_an_area_leave_the_rest", report, session ) )
		return;

	gpu_area_pass_check ( session.device, report );
	gpu_end ( session );

}

void tests::gpu_drawing_refuses_misuse ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_drawing_refuses_misuse", report, session ) )
		return;

	gpu::device on = session.device;
	gpu_triangle_kit kit;
	program::triangle_corners corners;
	uint8_t too_much [ 160 ] = { };
	stock::list < uint32_t > garbage;

	report.expect ( gpu_triangle_kit_make ( on, kit, 32 ), "the kit is made" );
	garbage.resize ( 8 );

	gpu::shader_desc broken;

	broken.words = garbage.data ( );
	broken.word_count = garbage.count ( );
	report.expect ( gpu::shader_make ( on, broken ).value == 0, "words that are not SPIR-V are refused" );

	gpu::pipeline_desc lonely;

	lonely.pixel = kit.pixel;
	report.expect ( gpu::pipeline_make ( on, lonely ).value == 0, "a pipeline without a vertex shader" );
	lonely.vertex = kit.pixel;
	report.expect ( gpu::pipeline_make ( on, lonely ).value == 0, "a pixel shader in the vertex place" );
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	gpu::pass_desc pass;

	report.expect ( !gpu::draw ( list, 3 ), "a draw outside a pass" );
	pass.colors [ 0 ].target = gpu::texture_view ( on, kit.target );
	pass.color_count = 1;
	pass.width = 64;
	pass.height = 64;
	report.expect ( !gpu::pass_begin ( list, pass ), "a pass larger than its target" );
	pass.width = 32;
	pass.height = 32;
	pass.left = 1;
	report.expect ( !gpu::pass_begin ( list, pass ), "an area that runs past its target" );
	pass.left = 0;
	report.expect ( gpu::pass_begin ( list, pass ), "a pass that fits" );
	report.expect ( !gpu::pass_begin ( list, pass ), "a pass inside a pass" );
	report.expect ( !gpu::draw ( list, 3 ), "a draw before a pipeline is set" );
	report.expect ( gpu::pipeline_set ( list, kit.drawn ), "a pipeline is set" );
	report.expect ( !gpu::draw_data ( list, too_much, 160 ), "draw data larger than the pipeline takes" );
	report.expect ( !gpu::draw_data ( list, &corners, 6 ), "draw data that is not whole words" );
	report.expect ( gpu::draw_data ( list, &corners, TRIANGLE_DRAW_DATA ) && gpu::draw ( list, 3 ), "a proper draw" );
	gpu::pass_end ( list );
	report.expect ( !gpu::dispatch ( list, 1, 1, 1 ), "a dispatch with a graphics pipeline" );
	gpu::commands_submit ( on, list );
	gpu::frame_end ( on );
	gpu_triangle_kit_drop ( on, kit );
	gpu_end ( session );

}

void tests::gpu_surface_presents_frames_to_a_hidden_window ( check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "gpu_surface_presents_frames_to_a_hidden_window", report, session ) )
		return;

	gpu::device on = session.device;

	if ( !gpu::device_features ( on ).surfaces ) {

		gpu_skipped ( "gpu_surface_presents_frames_to_a_hidden_window", "this device cannot present to windows" );
		gpu_end ( session );

		return;

	}

	if ( !window_able ( report ) ) {

		gpu_end ( session );

		return;

	}

	os::window* shown = os::window_open ( window_quiet ( 320, 200 ) );
	os::window_native native = os::window_native_handle ( shown );
	gpu::surface_desc desc;

	desc.module = native.module;
	desc.window = native.handle;

	gpu::surface screen = gpu::surface_make ( on, desc );

	report.expect ( screen.value != 0, "a surface is made for the window" );
	report.expect ( gpu::surface_width ( on, screen ) == 320 && gpu::surface_height ( on, screen ) == 200, "at the window's size" );
	report.expect ( gpu::surface_format ( on, screen ) == gpu::format::BGRA8_UNORM || gpu::format_about ( gpu::surface_format ( on, screen ) ).number == gpu::format_number::SRGB, "in a format that shows the canvas's colors as written, plain BGRA when the device has it" );

	gpu_triangle_kit kit;
	int32_t presented = 0;

	gpu_triangle_kit_make ( on, kit, 32 );

	for ( int32_t frame = 0; frame < 36; frame++ ) {

		if ( frame == 18 ) {

			os::window_resize ( shown, 240, 160 );
			os::window_pump ( );

		}

		gpu::frame_begin ( on );

		gpu::texture image = gpu::surface_acquire ( on, screen );

		if ( image.value != 0 ) {

			gpu::commands list = gpu::commands_begin ( on );
			gpu::pass_desc pass;

			pass.colors [ 0 ].target = gpu::texture_view ( on, image );
			pass.colors [ 0 ].clear.real [ 2 ] = 0.5f;
			pass.color_count = 1;
			pass.width = gpu::surface_width ( on, screen );
			pass.height = gpu::surface_height ( on, screen );

			if ( gpu::pass_begin ( list, pass ) )
				presented++;

			gpu::pass_end ( list );
			gpu::commands_submit ( on, list );

		}

		gpu::frame_end ( on );

	}

	report.same ( presented, 36, "every frame got an image to draw and present" );
	report.expect ( gpu::surface_width ( on, screen ) == 240 && gpu::surface_height ( on, screen ) == 160, "the swap chain followed the window to its new size" );
	gpu_triangle_kit_drop ( on, kit );
	gpu::surface_destroy ( on, screen );
	os::window_close ( shown );
	gpu_end ( session );

}

void tests::gpu_pipelines_are_found_again ( check& report ) {

	gpu_session session;
	gpu_triangle_kit kit;
	stock::text folder;
	stock::list < uint8_t > kept;
	stock::list < uint8_t > other;
	gpu::device_options options;
	stock::text why;

	if ( !gpu_begin ( "gpu_pipelines_are_found_again", report, session ) )
		return;

	bool made = os::folder_temp_make ( "kept pipelines", folder ) == os::file_error::NONE;
	stock::text path = stock::path_join ( folder, "deep/pipelines.kept" );

	made = made && gpu_triangle_kit_make ( session.device, kit, 64 );
	report.expect ( made && gpu::pipelines_made ( session.device ) == 1, "one pipeline is made" );
	report.expect ( gpu::keeping_write ( session.device, path ) && gpu::keeping_read ( path, kept ), "what the card made of it is kept in a file" );
	gpu_triangle_kit_drop ( session.device, kit );
	gpu::device_close ( session.device );
	options.overlays_off = true;
	options.kept = &kept;
	session.device = gpu::device_open ( options, why );

	bool drawn = gpu_triangle_kit_make ( session.device, kit, 64 );

	report.expect ( drawn && gpu::pipelines_made ( session.device ) == 1, "the next run makes it again" );
	report.expect ( kept.count ( ) > GPU_TEST_KEPT_HEAD || gpu::device_adapter ( session.device ).kind == gpu::adapter_kind::PROCESSOR, "the driver kept more than the head of its file, unless it is a software one" );
	report.same ( gpu::pipelines_found ( session.device ), kept.count ( ) > GPU_TEST_KEPT_HEAD ? 1 : 0, "and the card finds it in the file instead of compiling it" );
	gpu_triangle_kit_drop ( session.device, kit );
	gpu::device_close ( session.device );
	other = kept;
	other [ 16 ] ^= 0xff;
	options.kept = &other;
	session.device = gpu::device_open ( options, why );
	drawn = gpu_triangle_kit_make ( session.device, kit, 64 );
	report.expect ( drawn, "a file of another card or driver is left out, and the pipeline is made as before" );
	gpu_triangle_kit_drop ( session.device, kit );
	os::folder_remove_tree ( folder );
	gpu_end ( session );

}

void tests::gpu_kept_pipelines_are_checked ( check& report ) {

	stock::text folder;
	stock::list < uint8_t > back;
	gpu::keeping_head head;
	stock::list < uint8_t > file;
	const uint8_t body [ 5 ] = { 1, 2, 3, 4, 5 };
	bool made = os::folder_temp_make ( "kept checks", folder ) == os::file_error::NONE;
	stock::text path = stock::path_join ( folder, GPU_KEEPING_FILE );

	head.bytes = 5;
	head.sum = 0x470b99f4u;
	file.add ( reinterpret_cast < const uint8_t* > ( &head ), sizeof ( head ) );
	file.add ( body, 5 );
	report.expect ( made && !gpu::keeping_read ( path, back ), "no file, nothing kept" );
	os::file_save ( path, file );
	report.expect ( gpu::keeping_read ( path, back ) && back.count ( ) == 5 && back [ 4 ] == 5, "a whole file is read" );
	file.back ( ) = 6;
	os::file_save ( path, file );
	report.expect ( !gpu::keeping_read ( path, back ) && back.empty ( ), "a changed byte is noticed" );
	file.resize ( file.count ( ) - 1 );
	os::file_save ( path, file );
	report.expect ( !gpu::keeping_read ( path, back ), "and so is a file cut short" );
	os::folder_remove_tree ( folder );

}

void tests::gpu_drawing_tests ( suite& into ) {

	into.add ( "gpu_pipelines_are_found_again", gpu_pipelines_are_found_again );
	into.add ( "gpu_kept_pipelines_are_checked", gpu_kept_pipelines_are_checked );
	into.add ( "gpu_pictures_can_be_read_before_anything_is_drawn_into_them", gpu_pictures_can_be_read_before_anything_is_drawn_into_them );
	into.add ( "gpu_triangle_lands_with_clip_space_y_up", gpu_triangle_lands_with_clip_space_y_up );
	into.add ( "gpu_vertex_colors_blend_across_the_triangle", gpu_vertex_colors_blend_across_the_triangle );
	into.add ( "gpu_passes_over_an_area_leave_the_rest", gpu_passes_over_an_area_leave_the_rest );
	into.add ( "gpu_drawing_refuses_misuse", gpu_drawing_refuses_misuse );
	into.add ( "gpu_surface_presents_frames_to_a_hidden_window", gpu_surface_presents_frames_to_a_hidden_window );

}