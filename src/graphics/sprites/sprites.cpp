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
	"struct sprite_instance {\n"
	"\tfloat2 center;\n"
	"\tfloat2 size;\n"
	"\tfloat angle;\n"
	"\tfloat2 uv_low;\n"
	"\tfloat2 uv_high;\n"
	"\tfloat4 tint;\n"
	"}\n"
	"\n"
	"[draw] uniform sprite_camera {\n"
	"\tfloat4x4 view;\n"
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
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) );\n"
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
	"\treturn sample ( sprite_page, sprite_filter, from.uv ) * from.tint;\n"
	"}";

bool graphics::sprites_begin ( sprite_drawer& drawer, gpu::device on, gpu::format target, bool y_down, bool smooth ) {

	drawer = sprite_drawer ( );
	drawer.on = on;
	drawer.y_down = y_down;

	shade::result vertex_code;
	shade::result pixel_code;

	if ( !shaders_compile ( sprite_shader_source, "sprite_vertex", vertex_code, drawer.problem ) || !shaders_compile ( sprite_shader_source, "sprite_pixel", pixel_code, drawer.problem ) )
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

	desc.draw_data_size = 64;
	desc.streams [ 0 ].stride = SPRITE_INSTANCE_BYTES;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;
	desc.attributes [ 0 ] = gpu::vertex_attribute { 0, 0, gpu::vertex_format::FLOAT2, 0 };
	desc.attributes [ 1 ] = gpu::vertex_attribute { 1, 0, gpu::vertex_format::FLOAT2, 8 };
	desc.attributes [ 2 ] = gpu::vertex_attribute { 2, 0, gpu::vertex_format::FLOAT1, 16 };
	desc.attributes [ 3 ] = gpu::vertex_attribute { 3, 0, gpu::vertex_format::UNORM16X2, 20 };
	desc.attributes [ 4 ] = gpu::vertex_attribute { 4, 0, gpu::vertex_format::UNORM16X2, 24 };
	desc.attributes [ 5 ] = gpu::vertex_attribute { 5, 0, gpu::vertex_format::UNORM8X4, 28 };
	desc.attribute_count = 6;
	desc.shape = gpu::topology::TRIANGLE_STRIP;
	desc.colors [ 0 ] = target;
	desc.blends [ 0 ] = gpu::blend_alpha ( );
	desc.color_count = 1;
	desc.name = "sprites";
	drawer.pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.pipeline.value ) {

		drawer.problem = stock::text ( "the sprite pipeline could not be made" );

		return false;

	}

	return true;

}

void graphics::sprites_end ( sprite_drawer& drawer ) {

	for ( const sprite_page_set& each : drawer.pages )
		gpu::bind_set_destroy ( drawer.on, each.set );

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );

	for ( int32_t i = 0; i < 4; i++ )
		gpu::bind_layout_destroy ( drawer.on, drawer.layouts [ i ] );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	gpu::buffer_destroy ( drawer.on, drawer.instances );
	drawer = sprite_drawer ( );

}

void graphics::sprites_add ( sprite_drawer& drawer, const sprite& one ) {

	bool by_order = drawer.sorting == sprite_sorting::ORDER;

	if ( drawer.requests.empty ( ) )
		drawer.keyed_by_order = by_order;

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

void graphics::sprite_instance_fill ( const sprite& one, int32_t page_width, int32_t page_height, bool y_down, sprite_instance& into ) {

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
	float offset [ 2 ] = { ( 0.5f - one.pivot [ 0 ] ) * one.size [ 0 ], ( 0.5f - one.pivot [ 1 ] ) * one.size [ 1 ] };
	auto unorm16 = [ ] ( float value ) { return static_cast < uint16_t > ( stock::min ( stock::max ( value, 0.0f ), 1.0f ) * 65535.0f + 0.5f ); };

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

	for ( int32_t i = 0; i < 2; i++ ) {

		into.uv_low [ i ] = unorm16 ( low [ i ] );
		into.uv_high [ i ] = unorm16 ( high [ i ] );

	}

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

bool graphics::sprites_room ( sprite_drawer& drawer, int64_t bytes ) {

	uint64_t frame = gpu::frame_number ( drawer.on );

	if ( frame != drawer.frame ) {

		drawer.frame = frame;
		drawer.used = 0;

	}

	if ( drawer.used + bytes <= drawer.capacity )
		return true;

	gpu::buffer_desc desc;

	desc.size = stock::max < int64_t > ( stock::max < int64_t > ( drawer.capacity * 2, bytes ), SPRITE_FIRST_CAPACITY * SPRITE_INSTANCE_BYTES );
	desc.uses = GPU_BUFFER_VERTEX;
	desc.memory = gpu::memory_kind::UPLOAD;
	desc.name = "sprite instances";
	gpu::buffer_destroy ( drawer.on, drawer.instances );
	drawer.instances = gpu::buffer_make ( drawer.on, desc );
	drawer.capacity = drawer.instances.value ? desc.size : 0;
	drawer.used = 0;

	return drawer.instances.value != 0;

}

void graphics::sprites_fill_range ( sprite_drawer& drawer, const sprite_batch& batch, int32_t begin, int32_t end, uint8_t* into ) {

	const sprite* requests = drawer.requests.data ( );
	const int32_t* order = drawer.sorted.data ( );

	for ( int32_t i = begin; i < end; i++ )
		sprite_instance_fill ( requests [ order [ i ] ], batch.width, batch.height, drawer.y_down, *reinterpret_cast < sprite_instance* > ( into + static_cast < int64_t > ( i ) * SPRITE_INSTANCE_BYTES ) );

}

bool graphics::sprites_draw ( sprite_drawer& drawer, gpu::commands list, const float* camera ) {

	sprites_sort ( drawer );

	int32_t count = drawer.sorted.count ( );

	if ( count == 0 )
		return true;

	int64_t bytes = static_cast < int64_t > ( count ) * SPRITE_INSTANCE_BYTES;

	if ( !sprites_room ( drawer, bytes ) )
		return false;

	int64_t offset = drawer.used;
	uint8_t* mapped = gpu::buffer_mapped ( drawer.on, drawer.instances );

	if ( !mapped )
		return false;

	uint8_t* into = mapped + offset;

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

	drawer.used += bytes;

	bool fine = gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, camera, 64 ) && gpu::vertices_set ( list, 0, drawer.instances, offset );

	for ( const sprite_batch& batch : drawer.batches ) {

		gpu::bind_set set = sprites_page_set ( drawer, batch.page );

		fine = fine && set.value && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 4, batch.count, 0, batch.first );
		drawer.draws++;

	}

	return fine;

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