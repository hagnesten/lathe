#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_drawing_tests/gpu_drawing_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "tests/shade_gpu_tests/shade_gpu_tests.h"
#include "tests/shade_parser_tests/shade_parser_tests.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const tests::reference_scene_source =
	"struct colored_point {\n"
	"\tfloat3 position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"struct to_colored {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"vertex to_colored colored_vertex ( colored_point from ) {\n"
	"\tto_colored out;\n"
	"\tout.position = float4 ( from.position, 1 );\n"
	"\tout.color = from.color;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 colored_pixel ( to_colored from ) {\n"
	"\treturn from.color;\n"
	"}\n"
	"\n"
	"[material] texture2d checker;\n"
	"[material] sampler checker_sampler;\n"
	"\n"
	"struct textured_point {\n"
	"\tfloat4 position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"struct to_textured {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"vertex to_textured textured_vertex ( textured_point from ) {\n"
	"\tto_textured out;\n"
	"\tout.position = from.position;\n"
	"\tout.uv = from.uv;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 textured_pixel ( to_textured from ) {\n"
	"\treturn sample_level ( checker, checker_sampler, from.uv, 0 );\n"
	"}";

gpu::device tests::reference_device_open ( check& report ) {

	gpu::device_options options;
	stock::text reason;

	options.backend = gpu::backend_kind::REFERENCE;

	gpu::device made = gpu::device_open ( options, reason );

	if ( !gpu::device_valid ( made ) ) {

		stock::writer line;

		line.add ( "the reference device did not open: " ).add ( reason );
		report.expect ( false, line.get ( ) );

	}

	return made;

}

gpu::buffer tests::reference_upload_buffer ( gpu::device on, const void* data, int64_t size, uint32_t uses ) {

	( void ) data;

	gpu::buffer_desc desc;

	desc.size = size;
	desc.uses = uses | GPU_BUFFER_COPY_TARGET;

	return gpu::buffer_make ( on, desc );

}

bool tests::reference_scene_draw ( gpu::device on, int32_t scene, uint8_t* pixels ) {

	shade::result vertex_code;
	shade::result pixel_code;
	const char* entries [ 3 ] [ 2 ] = { { "colored_vertex", "colored_pixel" }, { "sprite_vertex", "sprite_pixel" }, { "textured_vertex", "textured_pixel" } };
	const char* source = scene == 1 ? shade_sprite_source : reference_scene_source;

	if ( !shade_gpu_compile ( source, entries [ scene ] [ 0 ], nullptr, 0, vertex_code ) || !shade_gpu_compile ( source, entries [ scene ] [ 1 ], nullptr, 0, pixel_code ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::bind_layout layouts [ 4 ];
	gpu::shader vertex = shade_gpu_shader ( on, vertex_code );
	gpu::shader pixel = shade_gpu_shader ( on, pixel_code );
	bool fine = shade_gpu_layouts ( on, stages, 2, layouts ) && vertex.value && pixel.value;
	gpu::pipeline_desc desc;
	gpu::texture_desc target_desc;
	gpu::texture_desc depth_desc;

	desc.vertex = vertex;
	desc.pixel = pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = layouts [ i ];

	desc.colors [ 0 ] = gpu::format::RGBA8_UNORM;
	desc.color_count = 1;
	desc.streams [ 0 ].stride = scene == 0 ? 28 : scene == 1 ? 32 : 24;
	desc.stream_count = 1;
	target_desc.width = REFERENCE_SCENE_SIZE;
	target_desc.height = REFERENCE_SCENE_SIZE;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;
	depth_desc.pixels = gpu::format::D32_FLOAT;
	depth_desc.width = REFERENCE_SCENE_SIZE;
	depth_desc.height = REFERENCE_SCENE_SIZE;
	depth_desc.uses = GPU_TEXTURE_DEPTH_TARGET;

	if ( scene == 0 ) {

		desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
		desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT4, 12 };
		desc.culling = gpu::cull::BACK;
		desc.depth = gpu::format::D32_FLOAT;
		desc.depth_test = true;
		desc.depth_write = true;
		desc.depth_compare = gpu::compare::LESS;

	} else if ( scene == 1 ) {

		desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT2, 0 };
		desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 8 };
		desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT4, 16 };
		desc.blends [ 0 ] = gpu::blend_alpha ( );

	} else {

		desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT4, 0 };
		desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 16 };

	}

	desc.attribute_count = scene == 1 ? 3 : 2;
	desc.name = "scene";

	gpu::pipeline pipe = gpu::pipeline_make ( on, desc );

	desc.shape = gpu::topology::TRIANGLE_STRIP;

	gpu::pipeline strip = scene == 0 ? gpu::pipeline_make ( on, desc ) : gpu::pipeline { };
	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::texture depth = scene == 0 ? gpu::texture_make ( on, depth_desc ) : gpu::texture { };
	gpu::buffer readback = gpu_readback_buffer ( on, REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE * 4 );
	stock::list < float > points;
	stock::list < uint8_t > texels;
	int32_t texel_size = scene == 1 ? 2 : 8;
	float view [ 20 ] = { 2.0f / 64.0f, 0, 0, 0, 0, 2.0f / 64.0f, 0, 0, 0, 0, 1, 0, -1, -1, 0, 1, 0, 0, 0, 0 };

	fine = fine && pipe.value && target.value && readback.value && ( scene != 0 || ( strip.value && depth.value ) );

	if ( scene == 0 ) {

		const float corners [ 16 ] [ 3 ] = {
			{ -0.9f, -0.9f, 0.5f }, { 0.3f, -0.9f, 0.5f }, { -0.9f, 0.6f, 0.5f },
			{ -0.5f, -0.5f, 0.25f }, { 0.8f, -0.5f, 0.25f }, { -0.5f, 0.8f, 0.25f },
			{ 0.2f, 0.2f, 0.1f }, { 0.2f, 0.9f, 0.1f }, { 0.9f, 0.2f, 0.1f },
			{ 0.0f, -0.95f, 0.75f }, { 0.95f, -0.95f, 0.75f }, { 0.0f, -0.1f, 0.75f }, { 0.95f, -0.1f, 0.75f },
			{ -1.0f, -1.0f, 0.05f }, { 3.0f, -1.0f, 0.05f }, { -1.0f, 3.0f, 0.05f } };
		const float colors [ 6 ] [ 4 ] = { { 1, 0, 0, 1 }, { 0, 1, 0, 1 }, { 0, 0, 1, 1 }, { 1, 1, 0, 1 }, { 1, 0, 1, 1 }, { 0, 0, 0, 1 } };
		const int32_t color_of [ 16 ] = { 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4 };

		for ( int32_t i = 0; i < 16; i++ ) {

			points.add ( corners [ i ], 3 );
			points.add ( colors [ color_of [ i ] ], 4 );

		}

	} else if ( scene == 1 ) {

		const float boxes [ 2 ] [ 2 ] = { { 8.0f, 8.0f }, { 24.0f, 24.0f } };
		const float spots [ 6 ] [ 2 ] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 0 }, { 1, 1 }, { 0, 1 } };

		for ( int32_t q = 0; q < 2; q++ ) {

			for ( int32_t i = 0; i < 6; i++ ) {

				const float point [ 8 ] = { boxes [ q ] [ 0 ] + spots [ i ] [ 0 ] * 32.0f, boxes [ q ] [ 1 ] + spots [ i ] [ 1 ] * 32.0f, spots [ i ] [ 0 ], spots [ i ] [ 1 ], 1.0f, 1.0f, 1.0f, q == 0 ? 1.0f : 0.5f };

				points.add ( point, 8 );

			}

		}

		const uint8_t atlas [ 16 ] = { 255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 255, 255, 255, 255 };

		texels.add ( atlas, 16 );

	} else {

		const float corners [ 4 ] [ 6 ] = { { -0.9f, -0.9f, 0.5f, 1.0f, 0.0f, 0.0f }, { 0.9f, -0.9f, 0.5f, 1.0f, 1.0f, 0.0f }, { -1.2f, 2.4f, 1.5f, 3.0f, 0.0f, 1.0f }, { 1.2f, 2.4f, 1.5f, 3.0f, 1.0f, 1.0f } };
		const int32_t order [ 6 ] = { 0, 1, 3, 0, 3, 2 };

		for ( int32_t i = 0; i < 6; i++ )
			points.add ( corners [ order [ i ] ], 6 );

		for ( int32_t y = 0; y < 8; y++ ) {

			for ( int32_t x = 0; x < 8; x++ ) {

				const uint8_t texel [ 4 ] = { static_cast < uint8_t > ( x * 32 ), static_cast < uint8_t > ( y * 32 ), static_cast < uint8_t > ( ( ( x ^ y ) & 1 ) ? 200 : 50 ), 255 };

				texels.add ( texel, 4 );

			}

		}

	}

	gpu::buffer vertices = reference_upload_buffer ( on, points.data ( ), points.count ( ) * 4, GPU_BUFFER_VERTEX );
	gpu::buffer view_buffer = scene == 1 ? reference_upload_buffer ( on, view, sizeof ( view ), GPU_BUFFER_UNIFORM ) : gpu::buffer { };
	gpu::texture picture;
	gpu::sampler filter;
	gpu::bind_set sets [ 4 ];

	if ( scene != 0 ) {

		gpu::texture_desc picture_desc;
		gpu::sampler_desc filter_desc;

		picture_desc.width = texel_size;
		picture_desc.height = texel_size;
		filter_desc.larger = scene == 1 ? gpu::filter::NEAREST : gpu::filter::LINEAR;
		filter_desc.smaller = filter_desc.larger;
		filter_desc.u = gpu::address::CLAMP;
		filter_desc.v = gpu::address::CLAMP;
		picture = gpu::texture_make ( on, picture_desc );
		filter = gpu::sampler_make ( on, filter_desc );

		gpu::bind_item items [ 2 ];
		const char* names [ 2 ] = { scene == 1 ? "atlas" : "checker", scene == 1 ? "atlas_sampler" : "checker_sampler" };

		for ( const shade::resource& each : pixel_code.reflect.resources ) {

			if ( each.name == names [ 0 ] )
				items [ 0 ].slot = each.binding;

			if ( each.name == names [ 1 ] )
				items [ 1 ].slot = each.binding;

		}

		items [ 0 ].picture = gpu::texture_view ( on, picture );
		items [ 1 ].filter = filter;
		sets [ 2 ] = gpu::bind_set_make ( on, layouts [ 2 ], items, 2 );
		fine = fine && sets [ 2 ].value;

	}

	if ( scene == 1 ) {

		gpu::bind_item item;

		for ( const shade::resource& each : vertex_code.reflect.resources )
			if ( each.name == "view" )
				item.slot = each.binding;

		item.data = view_buffer;
		sets [ 0 ] = gpu::bind_set_make ( on, layouts [ 0 ], &item, 1 );
		fine = fine && sets [ 0 ].value;

	}

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		fine = gpu::upload_to_buffer ( list, vertices, 0, points.data ( ), points.count ( ) * 4 );

		if ( scene == 1 )
			fine = fine && gpu::upload_to_buffer ( list, view_buffer, 0, view, sizeof ( view ) );

		if ( scene != 0 )
			fine = fine && gpu::upload_to_texture ( list, picture, 0, 0, texels.data ( ), texel_size * 4 );

		pass.colors [ 0 ].target = gpu::texture_view ( on, target );
		pass.colors [ 0 ].clear.real [ 2 ] = 0.25f;
		pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
		pass.color_count = 1;
		pass.width = REFERENCE_SCENE_SIZE;
		pass.height = REFERENCE_SCENE_SIZE;

		if ( scene == 0 ) {

			pass.depth.target = gpu::texture_view ( on, depth );
			pass.depth.clear.depth = 1.0f;

		}

		fine = fine && gpu::pass_begin ( list, pass ) && gpu::pipeline_set ( list, pipe ) && gpu::vertices_set ( list, 0, vertices, 0 );

		for ( int32_t s = 0; s < 3; s++ )
			if ( sets [ s ].value )
				fine = fine && gpu::bind_set_use ( list, s, sets [ s ] );

		if ( scene == 0 ) {

			fine = fine && gpu::draw ( list, 3, 1, 0 ) && gpu::draw ( list, 3, 1, 3 ) && gpu::draw ( list, 3, 1, 6 );
			fine = fine && gpu::pipeline_set ( list, strip ) && gpu::draw ( list, 4, 1, 9 );
			fine = fine && gpu::pipeline_set ( list, pipe );
			gpu::scissor_set ( list, 8, 40, 16, 16 );
			fine = fine && gpu::draw ( list, 3, 1, 13 );

		} else {

			fine = fine && gpu::draw ( list, scene == 1 ? 12 : 6 );

		}

		gpu::pass_end ( list );
		region.width = REFERENCE_SCENE_SIZE;
		region.height = REFERENCE_SCENE_SIZE;
		fine = fine && gpu::copy_to_buffer ( list, target, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, readback, ticket, 0, pixels, REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE * 4, true );

	}

	for ( int32_t s = 0; s < 4; s++ )
		gpu::bind_set_destroy ( on, sets [ s ] );

	gpu::pipeline_destroy ( on, pipe );
	gpu::pipeline_destroy ( on, strip );
	gpu::shader_destroy ( on, vertex );
	gpu::shader_destroy ( on, pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( on, layouts [ i ] );

	gpu::texture_destroy ( on, target );
	gpu::texture_destroy ( on, depth );
	gpu::texture_destroy ( on, picture );
	gpu::sampler_destroy ( on, filter );
	gpu::buffer_destroy ( on, vertices );
	gpu::buffer_destroy ( on, view_buffer );
	gpu::buffer_destroy ( on, readback );

	return fine;

}

bool tests::reference_scene_on_vulkan ( int32_t scene, uint8_t* pixels, check& report ) {

	gpu_session session;

	if ( !gpu_begin ( "reference_matches_vulkan_on_scenes", report, session ) )
		return false;

	bool drawn = reference_scene_draw ( session.device, scene, pixels );

	gpu_end ( session );

	return drawn;

}

void tests::reference_device_opens_without_hardware ( check& report ) {

	stock::list < gpu::adapter > adapters;
	stock::text reason;

	report.expect ( gpu::adapters_list ( gpu::backend_kind::REFERENCE, false, adapters, reason ) && adapters.count ( ) == 1, "the reference backend lists one adapter" );
	report.expect ( adapters.count ( ) == 1 && adapters [ 0 ].kind == gpu::adapter_kind::PROCESSOR && adapters [ 0 ].usable, "a usable processor adapter" );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( gpu::device_limits ( on ).texture_2d_most == 16384 && gpu::device_limits ( on ).draw_data_most == GPU_DRAW_DATA_MOST, "with limits like a desktop GPU" );
	report.expect ( !gpu::device_features ( on ).surfaces, "and no windows to present to" );
	report.expect ( gpu::format_usable ( on, gpu::format::RGBA8_SRGB, GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET ), "sRGB color targets are usable" );
	report.expect ( gpu::format_usable ( on, gpu::format::BC7_UNORM, GPU_TEXTURE_SAMPLED ) && !gpu::format_usable ( on, gpu::format::BC7_UNORM, GPU_TEXTURE_COLOR_TARGET ), "packed blocks can be read, but not drawn into" );
	report.expect ( gpu::format_usable ( on, gpu::format::ASTC_4X4_UNORM, GPU_TEXTURE_SAMPLED ) && !gpu::format_usable ( on, gpu::format::ASTC_8X8_UNORM, GPU_TEXTURE_SAMPLED ), "and block kinds without a reader are refused" );
	gpu::device_close ( on );

}

void tests::reference_copies_round_trip_exactly ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	gpu::texture_desc picture_desc;
	gpu::buffer_desc middle_desc;
	stock::list < uint8_t > sent;
	stock::list < uint8_t > back;

	picture_desc.pixels = gpu::format::RGBA16_FLOAT;
	picture_desc.width = 5;
	picture_desc.height = 3;
	picture_desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET | GPU_TEXTURE_COPY_SOURCE;
	middle_desc.size = 256;
	middle_desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_SOURCE | GPU_BUFFER_COPY_TARGET;

	for ( int32_t i = 0; i < 5 * 3 * 8; i++ )
		sent.push ( static_cast < uint8_t > ( i * 7 + 3 ) );

	gpu::texture picture = gpu::texture_make ( on, picture_desc );
	gpu::buffer middle = gpu::buffer_make ( on, middle_desc );
	gpu::buffer readback = gpu_readback_buffer ( on, 5 * 3 * 8 + 256 );
	gpu::texture_copy region;

	region.width = 5;
	region.height = 3;
	gpu::frame_begin ( on );

	gpu::commands list = gpu::commands_begin ( on );
	bool fine = gpu::upload_to_texture ( list, picture, 0, 0, sent.data ( ), 40 ) && gpu::copy_to_buffer ( list, picture, readback, region );

	fine = fine && gpu::fill_buffer ( list, middle, 0, 256, 0xA5A55A5Au ) && gpu::copy_buffer ( list, middle, 0, readback, 120, 256 );

	uint64_t ticket = gpu::commands_submit ( on, list );

	gpu::frame_end ( on );
	back.resize ( 5 * 3 * 8 + 256 );
	fine = fine && gpu::read ( on, readback, ticket, 0, back.data ( ), back.count ( ), true );
	report.expect ( fine, "an upload, a copy out, a fill and a buffer copy run" );

	bool same = true;

	for ( int32_t i = 0; i < 120; i++ )
		same = same && back [ i ] == sent [ i ];

	report.expect ( same, "texture bytes come back exactly as they went in" );

	bool filled = true;

	for ( int32_t i = 120; i < back.count ( ); i++ )
		filled = filled && back [ i ] == ( ( i - 120 ) % 4 < 2 ? 0x5A : 0xA5 );

	report.expect ( filled, "and the filled buffer holds the pattern" );
	gpu::texture_destroy ( on, picture );
	gpu::buffer_destroy ( on, middle );
	gpu::buffer_destroy ( on, readback );
	gpu::device_close ( on );

}

void tests::reference_draws_the_triangle_test ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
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

	report.expect ( gpu_triangle_kit_make ( on, kit, 64 ), "the hand-made triangle shaders and pipeline are made on the reference" );
	report.expect ( gpu_triangle_picture ( on, kit, corners, 64, pixels.data ( ) ), "and the triangle is drawn" );

	int32_t worst = 0;

	for ( int32_t y = 0; y < 64; y++ ) {

		for ( int32_t x = 0; x < 64; x++ ) {

			double u = ( x + 0.5 ) / 64.0;
			double v = 1.0 - ( y + 0.5 ) / 64.0;
			double wanted [ 3 ] = { 1.0 - ( u + v ) / 2.0, u / 2.0, v / 2.0 };

			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t expected = static_cast < int32_t > ( stock::round ( wanted [ c ] * 255.0 ) );
				int32_t got = pixels [ ( y * 64 + x ) * 4 + c ];

				worst = stock::max ( worst, got > expected ? got - expected : expected - got );

			}

		}

	}

	report.expect ( worst <= 1, "every pixel follows the barycentric weights within one step" );
	gpu_triangle_kit_drop ( on, kit );
	gpu::device_close ( on );

}

void tests::reference_passes_over_an_area_leave_the_rest ( check& report ) {

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	gpu_area_pass_check ( on, report );
	gpu::device_close ( on );

}

void tests::reference_matches_vulkan_on_scenes ( check& report ) {

	const char* names [ 3 ] = { "depth, culling, strips and scissor", "sprites with a uniform, a texture and alpha blending", "a perspective quad with linear filtering" };
	const int32_t room [ 3 ] = { 0, 1, 2 };

	for ( int32_t scene = 0; scene < 3; scene++ ) {

		stock::list < uint8_t > hardware;
		stock::list < uint8_t > reference;

		hardware.resize ( REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE * 4 );
		reference.resize ( REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE * 4 );

		bool hardware_drawn = reference_scene_on_vulkan ( scene, hardware.data ( ), report );

		if ( !report.expect ( hardware_drawn || !report.skipped.empty ( ), "the scene is drawn on Vulkan" ) || !hardware_drawn )
			return;

		gpu::device on = reference_device_open ( report );

		if ( !gpu::device_valid ( on ) )
			return;

		bool drawn = reference_scene_draw ( on, scene, reference.data ( ) );

		gpu::device_close ( on );

		int32_t wrong = 0;
		int32_t first = -1;

		for ( int32_t i = 0; drawn && i < REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE; i++ ) {

			bool close = true;

			for ( int32_t c = 0; c < 4; c++ )
				close = close && stock::abs ( static_cast < int32_t > ( hardware [ i * 4 + c ] ) - reference [ i * 4 + c ] ) <= room [ scene ];

			if ( !close && wrong++ == 0 )
				first = i;

		}

		stock::writer line;

		line.add ( names [ scene ] ).add ( " match the hardware pixel for pixel" );

		if ( first >= 0 ) {

			line.add ( " (first difference at " ).number ( first % REFERENCE_SCENE_SIZE ).letter ( ',' ).number ( first / REFERENCE_SCENE_SIZE ).add ( ": hardware" );

			for ( int32_t c = 0; c < 4; c++ )
				line.letter ( ' ' ).number ( hardware [ first * 4 + c ] );

			line.add ( ", reference" );

			for ( int32_t c = 0; c < 4; c++ )
				line.letter ( ' ' ).number ( reference [ first * 4 + c ] );

			line.letter ( ')' );

		}

		report.expect ( drawn, "the scene is drawn on both backends" );
		report.same ( wrong, 0, line.get ( ) );

		auto count_of = [ & ] ( int32_t r, int32_t g, int32_t b ) {

			int32_t found = 0;

			for ( int32_t i = 0; i < REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE; i++ )
				found += reference [ i * 4 ] == r && reference [ i * 4 + 1 ] == g && reference [ i * 4 + 2 ] == b ? 1 : 0;

			return found;

		};

		if ( scene == 0 ) {

			report.expect ( count_of ( 255, 0, 0 ) > 100 && count_of ( 0, 255, 0 ) > 100 && count_of ( 255, 255, 0 ) > 100, "the red, green and yellow triangles show" );
			report.same ( count_of ( 255, 0, 255 ), 16 * 16, "the scissored magenta triangle fills exactly its 16 by 16 box" );
			report.same ( count_of ( 0, 0, 255 ), 0, "the clockwise blue triangle is culled" );

		} else if ( scene == 1 ) {

			report.expect ( count_of ( 255, 0, 0 ) > 50 && count_of ( 0, 255, 0 ) > 50 && count_of ( 0, 0, 255 ) > 50, "the opaque sprite shows its atlas texels" );
			report.expect ( count_of ( 255, 128, 128 ) + count_of ( 255, 127, 127 ) > 50, "and the half-clear sprite blends its red over the white texel below" );

		} else {

			int32_t varied = 0;

			for ( int32_t i = 1; i < REFERENCE_SCENE_SIZE * REFERENCE_SCENE_SIZE; i++ )
				varied += reference [ i * 4 ] != reference [ ( i - 1 ) * 4 ] ? 1 : 0;

			report.expect ( varied > 500, "the filtered checker varies across the quad" );

		}

	}

}

void tests::uploads_start_small_and_grow ( check& report ) {

	const int64_t sizes [ 6 ] = { 65536, 1000000, 1000000, 4000000, 8000000, 40000000 };
	const int64_t totals [ 6 ] = { GPU_UPLOAD_LEAST, GPU_UPLOAD_LEAST * 3ll, GPU_UPLOAD_LEAST * 3ll, GPU_UPLOAD_LEAST * 7ll, GPU_UPLOAD_LEAST * 15ll, GPU_UPLOAD_LEAST * 15ll + 40042496 };
	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	for ( int32_t frame = 0; frame < GPU_FRAMES_IN_FLIGHT * 2; frame++ ) {

		gpu::frame_begin ( on );

		for ( int32_t i = 0; i < 6; i++ ) {

			int64_t before = gpu::memory_used ( on ).bytes [ static_cast < int32_t > ( gpu::memory_kind::UPLOAD ) ];
			gpu::upload_slice room = gpu::upload ( on, sizes [ i ] );
			int64_t now = gpu::memory_used ( on ).bytes [ static_cast < int32_t > ( gpu::memory_kind::UPLOAD ) ];

			report.expect ( room.write != nullptr, "there is room for each upload" );

			if ( frame == 0 )
				report.same ( now, totals [ i ], "a frame that sends little makes little, and more is made in growing steps" );
			else if ( frame >= GPU_FRAMES_IN_FLIGHT )
				report.same ( now, before, "and later frames use it again" );

		}

		gpu::frame_end ( on );

	}

	gpu::device_close ( on );

}

void tests::gpu_reference_tests ( suite& into ) {

	into.add ( "reference_device_opens_without_hardware", reference_device_opens_without_hardware );
	into.add ( "reference_copies_round_trip_exactly", reference_copies_round_trip_exactly );
	into.add ( "reference_draws_the_triangle_test", reference_draws_the_triangle_test );
	into.add ( "reference_passes_over_an_area_leave_the_rest", reference_passes_over_an_area_leave_the_rest );
	into.add ( "reference_matches_vulkan_on_scenes", reference_matches_vulkan_on_scenes );
	into.add ( "uploads_start_small_and_grow", uploads_start_small_and_grow );

}