#include "graphics/sprites/sprites.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/containers/sorting/sorting.h"
#include "jobs/loops/loops.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::sprite_shader_source =
	STENCIL_PLAIN
	"struct sprite_instance {\n"
	"\tfloat2 center;\n"
	"\tfloat2 size;\n"
	"\tfloat angle;\n"
	"\tfloat2 uv_low;\n"
	"\tfloat2 uv_high;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 hull_top;\n"
	"\tfloat4 hull_upper;\n"
	"\tfloat4 hull_lower;\n"
	"\tfloat4 hull_bottom;\n"
	"}\n"
	"\n"
	"[draw] uniform sprite_camera {\n"
	"\tfloat4x4 view;\n"
	"\tfloat4 cut;\n"
	"}\n"
	"\n"
	"[material] texture2d sprite_page;\n"
	"[material] sampler sprite_filter;\n"
	"\n"
	"struct sprite_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"vertex sprite_to_pixel sprite_vertex ( sprite_instance from, uint corner_index : vertex_index ) {\n"
	"\tsprite_to_pixel out;\n"
	"\tfloat4 across = corner_index < 2u ? from.hull_top : corner_index < 4u ? from.hull_upper : corner_index < 6u ? from.hull_lower : from.hull_bottom;\n"
	"\tfloat2 corner = ( corner_index & 1u ) == 0u ? across.xy : across.zw;\n"
	"\tfloat2 local = ( corner - 0.5 ) * from.size;\n"
	"\tfloat c = cos ( from.angle );\n"
	"\tfloat s = sin ( from.angle );\n"
	"\tfloat2 turned = float2 ( local.x * c - local.y * s, local.x * s + local.y * c );\n"
	"\tout.position = sprite_camera.view * float4 ( from.center + turned, 0, 1 );\n"
	"\tout.uv = lerp ( from.uv_low, from.uv_high, corner );\n"
	"\tout.tint = from.tint;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 sprite_pixel ( sprite_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( sprite_page, sprite_filter, from.uv ) * from.tint;\n"
	"\treturn float4 ( seen.rgb, seen.a * stencil_share ( from.position.xy, sprite_camera.cut ) );\n"
	"}\n"
	"\n"
	"pixel float4 sprite_coverage_pixel ( sprite_to_pixel from ) {\n"
	"\tfloat seen = from.tint.a * sample ( sprite_page, sprite_filter, from.uv ).r;\n"
	"\treturn float4 ( from.tint.rgb, seen * stencil_share ( from.position.xy, sprite_camera.cut ) );\n"
	"}";

bool graphics::sprites_begin ( sprite_drawer& drawer, gpu::device on, gpu::format target, bool y_down, bool smooth, bool coverage, const gpu::blend_desc* blend, const char* source, const char* vertex_entry, const char* pixel_entry ) {

	drawer = sprite_drawer ( );
	drawer.on = on;
	drawer.y_down = y_down;
	drawer.instances.name = coverage ? "glyph instances" : "sprite instances";

	shade::result vertex_code;
	shade::result pixel_code;
	const char* code = source ? source : sprite_shader_source;
	const char* vertex_name = vertex_entry ? vertex_entry : "sprite_vertex";
	const char* pixel_name = pixel_entry ? pixel_entry : coverage ? "sprite_coverage_pixel" : "sprite_pixel";

	if ( !shaders_compile ( code, vertex_name, vertex_code, drawer.problem ) || !shaders_compile ( code, pixel_name, pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.page_binding = shaders_binding ( pixel_code.reflect, "sprite_page" );
	drawer.filter_binding = shaders_binding ( pixel_code.reflect, "sprite_filter" );
	filter.larger = smooth ? gpu::filter::LINEAR : gpu::filter::NEAREST;
	filter.smaller = filter.larger;
	filter.between_mips = filter.larger;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "sprites";
	drawer.filter = gpu::sampler_make ( on, filter );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the sprite shaders, layouts or sampler could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = SPRITE_DRAW_DATA;
	desc.streams [ 0 ].stride = SPRITE_DRAWN_BYTES;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT2, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 8 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT1, 16 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::UNORM16X2, 20 };
	desc.attributes [ 4 ] = gpu::vertex_attribute { 4, 0, gpu::vertex_format::UNORM16X2, 24 };
	desc.attributes [ 5 ] = gpu::vertex_attribute { 5, 0, gpu::vertex_format::UNORM8X4, 28 };
	desc.attributes [ 6 ] = gpu::vertex_attribute { 6, 0, gpu::vertex_format::UNORM8X4, 32 };
	desc.attributes [ 7 ] = gpu::vertex_attribute { 7, 0, gpu::vertex_format::UNORM8X4, 36 };
	desc.attributes [ 8 ] = gpu::vertex_attribute { 8, 0, gpu::vertex_format::UNORM8X4, 40 };
	desc.attributes [ 9 ] = gpu::vertex_attribute { 9, 0, gpu::vertex_format::UNORM8X4, 44 };
	desc.attribute_count = 10;
	desc.shape = gpu::topology::TRIANGLE_STRIP;
	desc.colors [ 0 ] = target;
	desc.blends [ 0 ] = blend ? *blend : gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.name = "sprites";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	stencils_note ( drawer.gate, desc, code, vertex_name, pixel_name );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the sprite pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::sprites_end ( sprite_drawer& drawer ) {

	for ( const sprite_page_set& each : drawer.pages )
		gpu::bind_set_destroy ( drawer.on, each.set );

	stencils_end ( drawer.gate, drawer.on );
	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	instances_drop ( drawer.on, drawer.instances );
	drawer = sprite_drawer ( );

}

void graphics::sprites_add ( sprite_drawer& drawer, const sprite& one ) {

	bool by_order = drawer.sorting == sprite_sorting::ORDER;

	if ( drawer.requests.empty ( ) )
		drawer.keyed_by_order = by_order;

	drawer.cut = drawer.cut || one.hull.cut;
	drawer.requests.push ( one );
	drawer.keys.push ( sprite_sort_key ( one, drawer.keyed_by_order ) );
	drawer.page_values.push ( one.page.value );

}

void graphics::sprites_clear ( sprite_drawer& drawer ) {

	drawer.requests.clear ( );
	drawer.keys.clear ( );
	drawer.page_values.clear ( );
	drawer.sorted.clear ( );
	drawer.batches.clear ( );
	drawer.cut = false;

}

void graphics::sprites_sort ( sprite_drawer& drawer ) {

	int32_t count = drawer.requests.count ( );
	bool by_order = drawer.sorting == sprite_sorting::ORDER;

	if ( by_order != drawer.keyed_by_order ) {

		drawer.keyed_by_order = by_order;

		for ( int32_t i = 0; i < count; i++ )
			drawer.keys [ i ] = sprite_sort_key ( drawer.requests [ i ], by_order );

	}

	drawer.sorted.resize ( count );
	drawer.batches.clear ( );

	for ( int32_t i = 0; i < count; i++ )
		drawer.sorted [ i ] = i;

	if ( !stock::keys_in_order ( drawer.keys ) ) {

		drawer.sort_keys.clear ( );
		drawer.sort_keys.add ( drawer.keys.data ( ), count );
		stock::sort_by_keys ( drawer.sort_keys, drawer.sorted );

	}

	const uint32_t* pages = drawer.page_values.data ( );
	const int32_t* order = drawer.sorted.data ( );

	for ( int32_t i = 0; i < count; i++ ) {

		uint32_t page = pages [ order [ i ] ];

		if ( drawer.batches.empty ( ) || drawer.batches.back ( ).page.value != page ) {

			sprite_batch made;

			made.first = i;
			made.page.value = page;
			drawer.batches.push ( made );

		}

		drawer.batches.back ( ).count++;

	}

}

uint64_t graphics::sprite_sort_key ( const sprite& one, bool by_order ) {

	uint64_t layer = static_cast < uint64_t > ( static_cast < uint32_t > ( one.layer + 0x8000 ) & 0xFFFFu ) << 48;

	if ( !by_order )
		return layer;

	uint32_t bits = stock::float_bits ( one.order );
	uint32_t order = ( bits & 0x80000000u ) ? ~bits : bits | 0x80000000u;

	return layer | static_cast < uint64_t > ( order ) << 16 | ( one.page.value & 0xFFFFu );

}

void graphics::sprite_ends ( const sprite& one, int32_t page_width, int32_t page_height, bool y_down, uint16_t* uv_low, uint16_t* uv_high ) {

	float source [ 4 ] = { one.source [ 0 ], one.source [ 1 ], one.source [ 2 ], one.source [ 3 ] };

	if ( source [ 2 ] <= 0.0f || source [ 3 ] <= 0.0f ) {

		source [ 0 ] = 0.0f;
		source [ 1 ] = 0.0f;
		source [ 2 ] = static_cast < float > ( page_width );
		source [ 3 ] = static_cast < float > ( page_height );

	}

	float width = static_cast < float > ( stock::max ( page_width, 1 ) );
	float height = static_cast < float > ( stock::max ( page_height, 1 ) );
	float left = source [ 0 ] / width;
	float right = ( source [ 0 ] + source [ 2 ] ) / width;
	float top = source [ 1 ] / height;
	float bottom = ( source [ 1 ] + source [ 3 ] ) / height;
	float low [ 2 ] = { one.flip_x ? right : left, ( y_down != one.flip_y ) ? top : bottom };
	float high [ 2 ] = { one.flip_x ? left : right, ( y_down != one.flip_y ) ? bottom : top };
	auto unorm16 = [ ] ( float value ) { return static_cast < uint16_t > ( stock::min ( stock::max ( value, 0.0f ), 1.0f ) * 65535.0f + 0.5f ); };

	for ( int32_t i = 0; i < 2; i++ ) {

		uv_low [ i ] = unorm16 ( low [ i ] );
		uv_high [ i ] = unorm16 ( high [ i ] );

	}

}

void graphics::sprite_instance_fill ( const sprite& one, int32_t page_width, int32_t page_height, bool y_down, sprite_instance& into ) {

	float offset [ 2 ] = { ( 0.5f - one.pivot [ 0 ] ) * one.size [ 0 ], ( 0.5f - one.pivot [ 1 ] ) * one.size [ 1 ] };

	if ( one.angle == 0.0f || ( offset [ 0 ] == 0.0f && offset [ 1 ] == 0.0f ) ) {

		into.center [ 0 ] = one.position [ 0 ] + offset [ 0 ];
		into.center [ 1 ] = one.position [ 1 ] + offset [ 1 ];

	} else {

		float c = stock::cos ( one.angle );
		float s = stock::sin ( one.angle );

		into.center [ 0 ] = one.position [ 0 ] + offset [ 0 ] * c - offset [ 1 ] * s;
		into.center [ 1 ] = one.position [ 1 ] + offset [ 0 ] * s + offset [ 1 ] * c;

	}

	into.size [ 0 ] = one.size [ 0 ];
	into.size [ 1 ] = one.size [ 1 ];
	into.angle = one.angle;
	sprite_ends ( one, page_width, page_height, y_down, into.uv_low, into.uv_high );

	for ( int32_t i = 0; i < 4; i++ )
		into.tint [ i ] = static_cast < uint8_t > ( stock::min ( stock::max ( one.tint [ i ], 0.0f ), 1.0f ) * 255.0f + 0.5f );

}

gpu::bind_set graphics::sprites_page_set ( sprite_drawer& drawer, gpu::texture page ) {

	for ( const sprite_page_set& each : drawer.pages )
		if ( each.page.value == page.value )
			return each.set;

	gpu::bind_item items [ 2 ];
	sprite_page_set made;

	items [ 0 ].slot = drawer.page_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, page );
	items [ 1 ].slot = drawer.filter_binding;
	items [ 1 ].filter = drawer.filter;
	made.page = page;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 2 );

	if ( made.set.value )
		drawer.pages.push ( made );

	return made.set;

}

void graphics::sprites_forget ( sprite_drawer& drawer, gpu::texture page ) {

	for ( int32_t i = 0; i < drawer.pages.count ( ); i++ ) {

		if ( drawer.pages [ i ].page.value != page.value )
			continue;

		gpu::bind_set_destroy ( drawer.on, drawer.pages [ i ].set );
		drawer.pages.remove ( i );

		return;

	}

}

void graphics::sprites_fill_range ( sprite_drawer& drawer, const sprite_batch& batch, int32_t begin, int32_t end, uint8_t* into ) {

	const sprite* requests = drawer.requests.data ( );
	const int32_t* order = drawer.sorted.data ( );

	for ( int32_t i = begin; i < end; i++ ) {

		const sprite& one = requests [ order [ i ] ];
		uint8_t* at = into + static_cast < int64_t > ( i ) * SPRITE_DRAWN_BYTES;

		sprite_instance_fill ( one, batch.width, batch.height, drawer.y_down, *reinterpret_cast < sprite_instance* > ( at ) );
		stock::bytes_copy ( at + SPRITE_INSTANCE_BYTES, one.hull.corners, HULLS_BYTES );

	}

}

bool graphics::sprites_draw ( sprite_drawer& drawer, gpu::commands list, const float* camera ) {

	return sprites_prepare ( drawer ) && sprites_draw_span ( drawer, list, camera, 0, drawer.sorted.count ( ) );

}

bool graphics::sprites_set ( sprite_drawer& drawer, gpu::commands list, const float* camera, const stencil_cut* cut ) {

	float constants [ SPRITE_DRAW_DATA / 4 ] = { };
	bool through = cut && stencils_use ( drawer.gate, drawer.on, list, *cut, drawer.problem );

	stock::bytes_copy ( constants, camera, 64 );

	if ( through )
		stock::bytes_copy ( constants + 16, cut->knobs, sizeof ( cut->knobs ) );

	return ( through || gpu::pipeline_set ( list, drawer.pipeline ) ) && gpu::draw_data ( list, constants, SPRITE_DRAW_DATA );

}

bool graphics::sprites_draw_span ( sprite_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, const stencil_cut* cut ) {

	if ( count <= 0 )
		return true;

	bool fine = sprites_set ( drawer, list, camera, cut ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, drawer.offset );

	for ( const sprite_batch& batch : drawer.batches ) {

		int32_t low = stock::max ( batch.first, first );
		int32_t high = stock::min ( batch.first + batch.count, first + count );

		if ( low >= high )
			continue;

		gpu::bind_set set = sprites_page_set ( drawer, batch.page );

		fine = fine && set.value && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, drawer.cut ? SPRITE_CORNERS_CUT : SPRITE_CORNERS, high - low, 0, low );
		drawer.draws++;

	}

	return fine;

}

bool graphics::sprites_draw_kept ( sprite_drawer& drawer, gpu::commands list, const float* camera, gpu::buffer instances, gpu::texture page, int32_t first, int32_t count, bool cornered, const stencil_cut* cut ) {

	gpu::bind_set set = sprites_page_set ( drawer, page );

	drawer.draws++;

	return set.value && sprites_set ( drawer, list, camera, cut ) && gpu::vertices_set ( list, 0, instances, 0 ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, cornered ? SPRITE_CORNERS_CUT : SPRITE_CORNERS, count, 0, first );

}

bool graphics::sprites_prepare ( sprite_drawer& drawer ) {

	sprites_sort ( drawer );

	int32_t count = drawer.sorted.count ( );

	if ( count == 0 )
		return true;

	int64_t offset = 0;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, static_cast < int64_t > ( count ) * SPRITE_DRAWN_BYTES, offset );

	if ( !into )
		return false;

	drawer.offset = offset;

	for ( sprite_batch& batch : drawer.batches ) {

		const gpu::texture_desc* about = gpu::texture_about ( drawer.on, batch.page );

		batch.width = about ? about->width : 1;
		batch.height = about ? about->height : 1;

		if ( drawer.workers && batch.count > SPRITE_FILL_GRAIN ) {

			jobs::parallel_for ( *drawer.workers, batch.count, SPRITE_FILL_GRAIN, [ & ] ( const jobs::piece& part ) {

				sprites_fill_range ( drawer, batch, batch.first + static_cast < int32_t > ( part.begin ), batch.first + static_cast < int32_t > ( part.end ), into );

			} );

		} else {

			sprites_fill_range ( drawer, batch, batch.first, batch.first + batch.count, into );

		}

	}

	return true;

}

void graphics::sprites_camera_pixels ( int32_t width, int32_t height, bool y_down, float* camera ) {

	for ( int32_t i = 0; i < 16; i++ )
		camera [ i ] = 0.0f;

	camera [ 0 ] = 2.0f / static_cast < float > ( stock::max ( width, 1 ) );
	camera [ 5 ] = ( y_down ? -2.0f : 2.0f ) / static_cast < float > ( stock::max ( height, 1 ) );
	camera [ 10 ] = 1.0f;
	camera [ 12 ] = -1.0f;
	camera [ 13 ] = y_down ? 1.0f : -1.0f;
	camera [ 15 ] = 1.0f;

}