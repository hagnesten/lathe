#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "gpu/device/device.h"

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
	"[pass] buffer < float4 > mesh_lamps;\n"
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
	"\tuint count = uint ( mesh_camera.eye.w );\n"
	"\tfor ( uint k = 0u; k < count; k++ ) {\n"
	"\t\tfloat4 place = mesh_lamps [ k * 4u ];\n"
	"\t\tfloat4 tint = mesh_lamps [ k * 4u + 1u ];\n"
	"\t\tfloat4 aim = mesh_lamps [ k * 4u + 2u ];\n"
	"\t\tfloat4 edge = mesh_lamps [ k * 4u + 3u ];\n"
	"\t\tfloat3 to_lamp = place.xyz - from.world;\n"
	"\t\tfloat gap = length ( to_lamp );\n"
	"\t\tif ( gap >= place.w )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 l = to_lamp / max ( gap, 0.0001 );\n"
	"\t\tfloat reach = gap / place.w;\n"
	"\t\tfloat window = clamp ( 1.0 - reach * reach * reach * reach, 0.0, 1.0 );\n"
	"\t\tfloat fade = window * window / ( 1.0 + 8.0 * reach * reach );\n"
	"\t\tif ( tint.w > 0.5 )\n"
	"\t\t\tfade = fade * smoothstep ( aim.w, edge.x, dot ( -l, aim.xyz ) );\n"
	"\t\tfloat facing = max ( dot ( n, l ), 0.0 );\n"
	"\t\tfloat3 lamp_half = normalize ( l + seen );\n"
	"\t\tfloat lamp_shine = facing > 0 ? pow ( max ( dot ( n, lamp_half ), 0.0 ), 48.0 ) * 0.18 : 0.0;\n"
	"\t\tcolor += ( from.color.rgb * facing + lamp_shine ) * tint.rgb * fade;\n"
	"\t}\n"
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

gpu::bind_set graphics::meshes_lamp_set ( mesh_drawer& drawer, int64_t offset ) {

	uint32_t buffer = drawer.lamp_memory.buffer.value;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		if ( one.buffer == buffer && one.offset == offset )
			return one.set;

	bool stale = false;

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		stale = stale || one.buffer != buffer;

	if ( stale || drawer.lamp_sets.count ( ) >= MESH_LAMP_SETS_MOST ) {

		for ( const mesh_lamp_set& one : drawer.lamp_sets )
			gpu::bind_set_destroy ( drawer.on, one.set );

		drawer.lamp_sets.clear ( );

	}

	gpu::bind_item item;
	mesh_lamp_set made;

	item.slot = drawer.lamp_binding;
	item.data = drawer.lamp_memory.buffer;
	item.offset = offset;
	item.size = static_cast < int64_t > ( MESH_LAMPS_MOST ) * MESH_LAMP_BYTES;
	made.buffer = buffer;
	made.offset = offset;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], &item, 1 );

	if ( made.set.value )
		drawer.lamp_sets.push ( made );

	return made.set;

}

void graphics::meshes_lamp_write ( const mesh_lamp& lamp, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ i ] = lamp.position [ i ];
		out [ 4 + i ] = lamp.color [ i ];
		out [ 8 + i ] = lamp.toward [ i ];

	}

	out [ 3 ] = lamp.range > 0.0f ? lamp.range : 0.0001f;
	out [ 7 ] = lamp.spot ? 1.0f : 0.0f;
	out [ 11 ] = lamp.outer;
	out [ 12 ] = lamp.inner > lamp.outer ? lamp.inner : lamp.outer + 0.0001f;

}

bool graphics::meshes_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	drawer = mesh_drawer ( );
	drawer.on = on;
	drawer.instances.name = "mesh instances";
	drawer.lamp_memory.name = "mesh lamps";
	drawer.lamp_memory.uses = GPU_BUFFER_STORAGE;
	drawer.lamp_memory.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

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

	drawer.lamp_binding = shaders_binding ( pixel_code.reflect, "mesh_lamps" );
	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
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

	for ( const mesh_lamp_set& one : drawer.lamp_sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	gpu::buffer_destroy ( drawer.on, drawer.points );
	gpu::buffer_destroy ( drawer.on, drawer.indices );
	instances_drop ( drawer.on, drawer.instances );
	instances_drop ( drawer.on, drawer.lamp_memory );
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
	int32_t lamps = stock::clamp ( light.lamp_count, 0, MESH_LAMPS_MOST );
	int64_t lamp_offset = 0;
	uint8_t* lamp_into = instances_take ( drawer.on, drawer.lamp_memory, static_cast < int64_t > ( MESH_LAMPS_MOST ) * MESH_LAMP_BYTES, lamp_offset );

	if ( !lamp_into )
		return false;

	for ( int32_t i = 0; i < lamps; i++ ) {

		float written [ MESH_LAMP_BYTES / 4 ] = { };

		meshes_lamp_write ( light.lamps [ i ], written );
		stock::bytes_copy ( lamp_into + static_cast < int64_t > ( i ) * MESH_LAMP_BYTES, written, MESH_LAMP_BYTES );

	}

	gpu::bind_set lamp_set = meshes_lamp_set ( drawer, lamp_offset );

	for ( int32_t i = 0; i < 16; i++ )
		constants [ i ] = view_projection [ i ];

	for ( int32_t i = 0; i < 3; i++ ) {

		constants [ 16 + i ] = light.sun [ i ];
		constants [ 20 + i ] = light.sun_color [ i ];
		constants [ 24 + i ] = light.ambient [ i ];
		constants [ 28 + i ] = eye [ i ];

	}

	constants [ 31 ] = static_cast < float > ( lamps );

	bool fine = lamp_set.value && gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamp_set ) && gpu::vertices_set ( list, 0, drawer.points, 0 ) && gpu::vertices_set ( list, 1, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.indices, 0, true );

	for ( int32_t shape = 0; fine && shape < SOLIDS_COUNT; shape++ ) {

		if ( counts [ shape ] == 0 )
			continue;

		fine = gpu::draw_indexed ( list, drawer.solids.ranges [ shape ].index_count, counts [ shape ], drawer.solids.ranges [ shape ].first_index, 0, firsts [ shape ] );
		drawer.draws++;

	}

	return fine;

}