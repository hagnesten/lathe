#include "graphics/shapes/shapes.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::shape_shader_source =
	STENCIL_PLAIN
	"struct shape_instance {\n"
	"\tfloat2 center;\n"
	"\tfloat2 half_size;\n"
	"\tfloat angle;\n"
	"\tfloat radius;\n"
	"\tfloat outline;\n"
	"\tuint kind;\n"
	"\tfloat4 color;\n"
	"\tfloat4 second;\n"
	"\tfloat4 gradient;\n"
	"}\n"
	"\n"
	"[draw] uniform shape_camera {\n"
	"\tfloat4x4 view;\n"
	"\tfloat4 pixel_size;\n"
	"\tfloat4 cut;\n"
	"}\n"
	"\n"
	"struct shape_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 local;\n"
	"\tfloat2 half_size;\n"
	"\tfloat radius;\n"
	"\tfloat outline;\n"
	"\tuint kind;\n"
	"\tfloat4 color;\n"
	"\tfloat4 second;\n"
	"\tfloat4 gradient;\n"
	"}\n"
	"\n"
	"vertex shape_to_pixel shape_vertex ( shape_instance from, uint corner_index : vertex_index ) {\n"
	"\tshape_to_pixel out;\n"
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) ) * 2 - 1;\n"
	"\tfloat grow = max ( shape_camera.pixel_size.x, shape_camera.pixel_size.y );\n"
	"\tfloat2 local = corner * ( from.half_size + grow );\n"
	"\tfloat c = cos ( from.angle );\n"
	"\tfloat s = sin ( from.angle );\n"
	"\tout.position = shape_camera.view * float4 ( from.center + float2 ( local.x * c - local.y * s, local.x * s + local.y * c ), 0, 1 );\n"
	"\tout.local = local;\n"
	"\tout.half_size = from.half_size;\n"
	"\tout.radius = from.radius;\n"
	"\tout.outline = from.outline;\n"
	"\tout.kind = from.kind;\n"
	"\tout.color = from.color;\n"
	"\tout.second = from.second;\n"
	"\tout.gradient = from.gradient;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float box_distance ( float2 p, float2 half_size, float radius ) {\n"
	"\tfloat2 q = abs ( p ) - half_size + radius;\n"
	"\treturn length ( max ( q, float2 ( 0 ) ) ) + min ( max ( q.x, q.y ), 0.0 ) - radius;\n"
	"}\n"
	"\n"
	"float ellipse_distance ( float2 p, float2 half_size ) {\n"
	"\tfloat2 safe = max ( half_size, float2 ( 0.00001 ) );\n"
	"\tfloat k = length ( p / safe );\n"
	"\tfloat slope = length ( p / ( safe * safe ) );\n"
	"\treturn slope > 0 ? ( k - 1 ) * k / slope : -min ( safe.x, safe.y );\n"
	"}\n"
	"\n"
	"pixel float4 shape_pixel ( shape_to_pixel from ) {\n"
	"\tuint form = from.kind & 15u;\n"
	"\tuint fill = ( from.kind >> 4u ) & 15u;\n"
	"\tfloat corner = min ( from.radius, min ( from.half_size.x, from.half_size.y ) );\n"
	"\tfloat d = form == 1u ? ellipse_distance ( from.local, from.half_size ) : box_distance ( from.local, from.half_size, corner );\n"
	"\tif ( from.outline > 0 )\n"
	"\t\td = abs ( d + from.outline * 0.5 ) - from.outline * 0.5;\n"
	"\tfloat2 step = max ( float2 ( length ( float2 ( ddx ( from.local.x ), ddy ( from.local.x ) ) ), length ( float2 ( ddx ( from.local.y ), ddy ( from.local.y ) ) ) ), float2 ( 0.00001 ) );\n"
	"\tfloat spread = max ( step.x, step.y );\n"
	"\tfloat thick = from.outline > 0 ? from.outline : min ( from.half_size.x, from.half_size.y ) * 2;\n"
	"\tfloat coverage = min ( saturate ( 0.5 - d / spread ), thick / spread );\n"
	"\tif ( form == 0u && corner <= 0 && from.outline <= 0 ) {\n"
	"\t\tfloat2 inside = min ( from.local + step * 0.5, from.half_size ) - max ( from.local - step * 0.5, -from.half_size );\n"
	"\t\tinside = saturate ( inside / step );\n"
	"\t\tcoverage = inside.x * inside.y;\n"
	"\t}\n"
	"\tfloat4 color = from.color;\n"
	"\tif ( fill == 1u ) {\n"
	"\t\tfloat2 along = from.gradient.zw - from.gradient.xy;\n"
	"\t\tfloat t = saturate ( dot ( from.local - from.gradient.xy, along ) / max ( dot ( along, along ), 0.00001 ) );\n"
	"\t\tcolor = lerp ( from.color, from.second, t );\n"
	"\t} else if ( fill == 2u ) {\n"
	"\t\tfloat t = saturate ( length ( from.local - from.gradient.xy ) / max ( from.gradient.z, 0.00001 ) );\n"
	"\t\tcolor = lerp ( from.color, from.second, t );\n"
	"\t}\n"
	"\treturn float4 ( color.rgb, color.a * coverage * stencil_share ( from.position.xy, shape_camera.cut ) );\n"
	"}";

bool graphics::shapes_begin ( shape_drawer& drawer, gpu::device on, gpu::format target ) {

	drawer = shape_drawer ( );
	drawer.on = on;
	drawer.instances.name = "shape instances";

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( shape_shader_source, "shape_vertex", vertex_code, drawer.problem ) || !shaders_compile ( shape_shader_source, "shape_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value ) {

		drawer.problem = stock::text ( "the shape shaders or layouts could not be made" );

		return false;

	}

	const gpu::vertex_format formats [ 9 ] = { gpu::vertex_format::FLOAT2, gpu::vertex_format::FLOAT2, gpu::vertex_format::FLOAT1, gpu::vertex_format::FLOAT1, gpu::vertex_format::FLOAT1, gpu::vertex_format::UINT1, gpu::vertex_format::UNORM8X4, gpu::vertex_format::UNORM8X4, gpu::vertex_format::FLOAT4 };
	const int32_t offsets [ 9 ] = { 0, 8, 16, 20, 24, 28, 32, 36, 40 };

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 1;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.draw_data_size = SHAPE_DRAW_DATA;
	desc.streams [ 0 ].stride = SHAPE_INSTANCE_BYTES;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;

	for ( int32_t i = 0; i < 9; i++ )
		desc.attributes [ i ] = gpu::vertex_attribute { i, 0, formats [ i ], offsets [ i ] };

	desc.attribute_count = 9;
	desc.shape = gpu::topology::TRIANGLE_STRIP;
	desc.colors [ 0 ] = target;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.name = "shapes";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	stencils_note ( drawer.gate, desc, shape_shader_source, "shape_vertex", "shape_pixel" );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the shape pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::shapes_end ( shape_drawer& drawer ) {

	stencils_end ( drawer.gate, drawer.on );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	instances_drop ( drawer.on, drawer.instances );
	drawer = shape_drawer ( );

}

void graphics::shapes_add ( shape_drawer& drawer, const shape& one ) {

	uint64_t key = static_cast < uint64_t > ( static_cast < uint32_t > ( one.layer + 0x8000 ) & 0xFFFFu ) << 48;

	if ( drawer.sorting == shape_sorting::ORDER ) {

		uint32_t bits = stock::float_bits ( one.order );

		key |= static_cast < uint64_t > ( ( bits & 0x80000000u ) ? ~bits : bits | 0x80000000u ) << 16;

	}

	drawer.requests.push ( one );
	drawer.keys.push ( key );

}

void graphics::shapes_clear ( shape_drawer& drawer ) {

	drawer.requests.clear ( );
	drawer.keys.clear ( );
	drawer.sorted.clear ( );

}

void graphics::shapes_sort ( shape_drawer& drawer ) {

	int32_t count = drawer.requests.count ( );

	drawer.sorted.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		drawer.sorted [ i ] = i;

	if ( !stock::keys_in_order ( drawer.keys ) ) {

		stock::list < uint64_t > keys = drawer.keys;

		stock::sort_by_keys ( keys, drawer.sorted );

	}

}

graphics::shape graphics::shape_rectangle ( float x, float y, float width, float height, const float* color ) {

	shape made;

	made.center [ 0 ] = x + width * 0.5f;
	made.center [ 1 ] = y + height * 0.5f;
	made.size [ 0 ] = width;
	made.size [ 1 ] = height;

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	return made;

}

graphics::shape graphics::shape_circle ( float x, float y, float radius, const float* color ) {

	shape made;

	made.kind = shape_kind::ELLIPSE;
	made.center [ 0 ] = x;
	made.center [ 1 ] = y;
	made.size [ 0 ] = radius * 2.0f;
	made.size [ 1 ] = radius * 2.0f;

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	return made;

}

graphics::shape graphics::shape_line ( float x0, float y0, float x1, float y1, float width, line_cap cap, const float* color ) {

	shape made;
	float dx = x1 - x0;
	float dy = y1 - y0;
	float length = stock::sqrt ( dx * dx + dy * dy );

	made.center [ 0 ] = ( x0 + x1 ) * 0.5f;
	made.center [ 1 ] = ( y0 + y1 ) * 0.5f;
	made.size [ 0 ] = length + ( cap == line_cap::BUTT ? 0.0f : width );
	made.size [ 1 ] = width;
	made.angle = length > 0.0f ? stock::atan2 ( dy, dx ) : 0.0f;
	made.radius = cap == line_cap::ROUND ? width * 0.5f : 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		made.color [ i ] = color [ i ];

	return made;

}

void graphics::shape_instance_fill ( const shape& one, shape_instance& into ) {

	auto byte = [ ] ( float value ) { return static_cast < uint8_t > ( stock::min ( stock::max ( value, 0.0f ), 1.0f ) * 255.0f + 0.5f ); };

	into.center [ 0 ] = one.center [ 0 ];
	into.center [ 1 ] = one.center [ 1 ];
	into.half_size [ 0 ] = stock::abs ( one.size [ 0 ] ) * 0.5f;
	into.half_size [ 1 ] = stock::abs ( one.size [ 1 ] ) * 0.5f;
	into.angle = one.angle;
	into.radius = one.radius;
	into.outline = one.outline;
	into.kind = static_cast < uint32_t > ( one.kind ) | static_cast < uint32_t > ( one.fill ) << 4;

	for ( int32_t i = 0; i < 4; i++ ) {

		into.color [ i ] = byte ( one.color [ i ] );
		into.second [ i ] = byte ( one.second [ i ] );
		into.gradient [ i ] = one.gradient [ i ];

	}

}

bool graphics::shapes_prepare ( shape_drawer& drawer ) {

	shapes_sort ( drawer );

	int32_t count = drawer.sorted.count ( );

	if ( count == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * SHAPE_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	drawer.offset = offset;

	for ( int32_t i = 0; i < count; i++ )
		shape_instance_fill ( drawer.requests [ drawer.sorted [ i ] ], *reinterpret_cast < shape_instance* > ( into + static_cast < int64_t > ( i ) * SHAPE_INSTANCE_BYTES ) );

	return true;

}

bool graphics::shapes_draw_span ( shape_drawer& drawer, gpu::commands list, const float* camera, float pixel_width, float pixel_height, int32_t first, int32_t count, const stencil_cut* cut ) {

	if ( count <= 0 )
		return true;

	float constants [ SHAPE_DRAW_DATA / 4 ] = { };

	for ( int32_t i = 0; i < 16; i++ )
		constants [ i ] = camera [ i ];

	constants [ 16 ] = pixel_width;
	constants [ 17 ] = pixel_height;
	drawer.draws++;

	bool through = cut && stencils_use ( drawer.gate, drawer.on, list, *cut, drawer.problem );

	if ( through )
		stock::bytes_copy ( constants + 20, cut->knobs, sizeof ( cut->knobs ) );

	return ( through || gpu::pipeline_set ( list, drawer.pipeline ) ) && gpu::draw_data ( list, constants, SHAPE_DRAW_DATA ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, drawer.offset ) && gpu::draw ( list, 4, count, 0, first );

}

bool graphics::shapes_draw ( shape_drawer& drawer, gpu::commands list, const float* camera, float pixel_width, float pixel_height ) {

	return shapes_prepare ( drawer ) && shapes_draw_span ( drawer, list, camera, pixel_width, pixel_height, 0, drawer.sorted.count ( ) );

}