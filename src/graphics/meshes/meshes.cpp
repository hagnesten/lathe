#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::mesh_shader_source =
	"struct mesh_point {\n"
	"\tfloat3 position;\n"
	"\tfloat3 normal;\n"
	"}\n"
	"\n"
	"struct mesh_instance {\n"
	"\tfloat4 across;\n"
	"\tfloat4 up;\n"
	"\tfloat4 forward;\n"
	"\tfloat4 place;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"[draw] uniform mesh_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 ambient;\n"
	"\tfloat4 eye;\n"
	"}\n"
	"\n"
	"struct mesh_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat3 normal;\n"
	"\tfloat3 world;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"vertex mesh_to_pixel mesh_vertex ( mesh_point point, mesh_instance from ) {\n"
	"\tmesh_to_pixel out;\n"
	"\tfloat4 world = from.across * point.position.x + from.up * point.position.y + from.forward * point.position.z + from.place;\n"
	"\tout.position = mesh_camera.view_projection * world;\n"
	"\tfloat4 turned = from.across * point.normal.x + from.up * point.normal.y + from.forward * point.normal.z;\n"
	"\tout.normal = turned.xyz;\n"
	"\tout.world = world.xyz;\n"
	"\tout.color = from.color;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 mesh_pixel ( mesh_to_pixel from ) {\n"
	"\tfloat3 n = normalize ( from.normal );\n"
	"\tfloat3 toward = normalize ( -mesh_camera.sun.xyz );\n"
	"\tfloat3 seen = normalize ( mesh_camera.eye.xyz - from.world );\n"
	"\tif ( dot ( n, seen ) < 0 )\n"
	"\t\tn = -n;\n"
	"\tfloat lit = max ( dot ( n, toward ), 0.0 );\n"
	"\tfloat3 half_way = normalize ( toward + seen );\n"
	"\tfloat shine = lit > 0 ? pow ( max ( dot ( n, half_way ), 0.0 ), 48.0 ) * 0.18 : 0.0;\n"
	"\tfloat sky = 0.5 + 0.5 * n.y;\n"
	"\tfloat3 color = from.color.rgb * ( mesh_camera.ambient.rgb * ( 0.6 + 0.4 * sky ) + mesh_camera.sun_color.rgb * lit ) + mesh_camera.sun_color.rgb * shine;\n"
	"\treturn float4 ( color, from.color.a );\n"
	"}";

constinit const char* const graphics::mesh_line_source =
	"struct line_point {\n"
	"\tfloat3 position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"[draw] uniform line_camera {\n"
	"\tfloat4x4 view_projection;\n"
	"}\n"
	"\n"
	"struct line_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 color;\n"
	"}\n"
	"\n"
	"vertex line_to_pixel line_vertex ( line_point point ) {\n"
	"\tline_to_pixel out;\n"
	"\tout.position = line_camera.view_projection * float4 ( point.position, 1 );\n"
	"\tout.color = point.color;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 line_pixel ( line_to_pixel from ) {\n"
	"\treturn from.color;\n"
	"}";

bool graphics::meshes_lines_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_line_source, "line_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_line_source, "line_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.line_vertex = shaders_make ( on, vertex_code );
	drawer.line_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.line_layouts ) || !drawer.line_vertex.value || !drawer.line_pixel.value ) {

		drawer.problem = stock::text ( "the line shaders or layouts could not be made" );

		return false;

	}

	desc.vertex = drawer.line_vertex;
	desc.pixel = drawer.line_pixel;
	desc.layout_count = 1;
	desc.layouts [ 0 ] = drawer.line_layouts [ 0 ];
	desc.draw_data_size = 64;
	desc.streams [ 0 ].stride = MESH_LINE_BYTES;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT4, 12 };
	desc.attribute_count = 2;
	desc.shape = gpu::topology::LINES;
	desc.colors [ 0 ] = color;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = false;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "lines";
	drawer.lines = gpu::pipeline_make ( on, desc );

	if ( !drawer.lines.value ) {

		drawer.problem = stock::text ( "the line pipeline could not be made" );

		return false;

	}

	return true;

}

bool graphics::meshes_draw_lines ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const mesh_line* lines, int32_t count ) {

	if ( count <= 0 || !drawer.lines.value )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * 2 * MESH_LINE_BYTES, offset );

	if ( !into )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		uint8_t* at = into + static_cast < int64_t > ( i ) * 2 * MESH_LINE_BYTES;

		stock::bytes_copy ( at, lines [ i ].from, 12 );
		stock::bytes_copy ( at + 12, lines [ i ].color, 16 );
		stock::bytes_copy ( at + MESH_LINE_BYTES, lines [ i ].to, 12 );
		stock::bytes_copy ( at + MESH_LINE_BYTES + 12, lines [ i ].color, 16 );

	}

	drawer.draws++;

	return gpu::pipeline_set ( list, drawer.lines ) && gpu::draw_data ( list, view_projection, 64 ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::draw ( list, count * 2 );

}

bool graphics::meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	drawer = mesh_drawer ( );
	drawer.on = on;
	drawer.instances.name = "mesh instances";

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( mesh_shader_source, "mesh_vertex", vertex_code, drawer.problem ) || !shaders_compile ( mesh_shader_source, "mesh_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value ) {

		drawer.problem = stock::text ( "the mesh shaders or layouts could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 1;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.draw_data_size = MESH_DRAW_DATA;
	desc.streams [ 0 ].stride = SOLIDS_POINT_BYTES;
	desc.streams [ 1 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 1 ].per_instance = true;
	desc.stream_count = 2;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT3, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT3, 12 };

	for ( int32_t i = 0; i < 5; i++ )
		desc.attributes [ 2 + i ] = gpu::vertex_attribute { 2 + i, 1, gpu::vertex_format::FLOAT4, i * 16 };

	desc.attribute_count = 7;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = true;
	desc.depth_write = true;
	desc.depth_compare = gpu::compare::GREATER_EQUAL;
	desc.name = "meshes";
	drawer.pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the mesh pipeline could not be made" );

		return false;

	}

	solids_build ( drawer.solids );

	gpu::buffer_desc points;
	gpu::buffer_desc indices;

	points.size = static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES;
	points.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET;
	points.name = "solid points";
	indices.size = static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4;
	indices.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET;
	indices.name = "solid indices";
	drawer.points = gpu::buffer_make ( on, points );
	drawer.indices = gpu::buffer_make ( on, indices );

	if ( !drawer.points.value || !drawer.indices.value ) {

		drawer.problem = stock::text ( "the solid buffers could not be made" );

		return false;

	}

	return meshes_lines_begin ( drawer, on, color, depth );

}

void graphics::meshes_end ( mesh_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.lines );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	gpu::shader_destroy ( drawer.on, drawer.line_vertex );
	gpu::shader_destroy ( drawer.on, drawer.line_pixel );

	for ( int32_t i = 0; i < 4; i++ ) {

		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );
		gpu::bind_layout_destroy ( drawer.on, drawer.line_layouts [ i ] );

	}

	gpu::buffer_destroy ( drawer.on, drawer.points );
	gpu::buffer_destroy ( drawer.on, drawer.indices );
	instances_drop ( drawer.on, drawer.instances );
	drawer = mesh_drawer ( );

}

bool graphics::meshes_fill ( mesh_drawer& drawer, gpu::commands list ) {

	if ( drawer.filled )
		return true;

	bool fine = gpu::upload_to_buffer ( list, drawer.points, 0, drawer.solids.points.data ( ), static_cast < int64_t > ( drawer.solids.points.count ( ) ) * SOLIDS_POINT_BYTES ) && gpu::upload_to_buffer ( list, drawer.indices, 0, drawer.solids.indices.data ( ), static_cast < int64_t > ( drawer.solids.indices.count ( ) ) * 4 );

	drawer.filled = fine;

	return fine;

}

bool graphics::meshes_draw ( mesh_drawer& drawer, gpu::commands list, const float* view_projection, const float* eye, const mesh_light& light, const mesh_item* items, int32_t count ) {

	if ( count <= 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	int32_t firsts [ SOLIDS_COUNT ] = { };
	int32_t counts [ SOLIDS_COUNT ] = { };
	int32_t written = 0;

	for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

		firsts [ shape ] = written;

		for ( int32_t i = 0; i < count; i++ ) {

			if ( static_cast < int32_t > ( items [ i ].shape ) != shape )
				continue;

			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES, items [ i ].model, 64 );
			stock::bytes_copy ( into + static_cast < int64_t > ( written ) * MESH_INSTANCE_BYTES + 64, items [ i ].color, 16 );
			written++;

		}

		counts [ shape ] = written - firsts [ shape ];

	}

	float constants [ MESH_DRAW_DATA / 4 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		constants [ i ] = view_projection [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		constants [ 16 + i ] = light.sun [ i ];
		constants [ 20 + i ] = light.sun_color [ i ];
		constants [ 24 + i ] = light.ambient [ i ];
		constants [ 28 + i ] = eye [ i ];

	}

	bool fine = gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

		if ( counts [ shape ] == 0 )
			continue;

		fine = gpu::draw_indexed ( list, drawer.solids.ranges [ shape ].index_count, counts [ shape ], drawer.solids.ranges [ shape ].first_index, 0, firsts [ shape ] );
		drawer.draws++;

	}

	return fine;

}