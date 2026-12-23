#include "graphics/resolving/resolving.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::resolving_shader_source =
	"struct resolving_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"[draw] uniform resolving_knobs {\n"
	"\tfloat4 a;\n"
	"}\n"
	"\n"
	"[material] texture2d_samples resolving_light;\n"
	"\n"
	"vertex resolving_to_pixel resolving_vertex ( uint corner : vertex_index ) {\n"
	"\tresolving_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 resolving_pixel ( resolving_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat total = 0.0;\n"
	"\tfor ( int i = 0; i < int ( resolving_knobs.a.x ); i++ ) {\n"
	"\t\tfloat4 one = load ( resolving_light, at, i );\n"
	"\t\tfloat share = 1.0 / ( 1.0 + max ( max ( max ( one.r, one.g ), one.b ), 0.0 ) * resolving_knobs.a.y );\n"
	"\t\tsum += one * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\treturn sum / total;\n"
	"}\n"
	"\n"
	"pixel float4 resolving_first_pixel ( resolving_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tfloat found = 0.0;\n"
	"\tfor ( int i = 0; i < int ( resolving_knobs.a.x ); i++ )\n"
	"\t\tif ( found <= 0.0 )\n"
	"\t\t\tfound = load ( resolving_light, at, i ).r;\n"
	"\treturn float4 ( found );\n"
	"}";

bool graphics::resolving_begin ( resolving_drawer& drawer, gpu::device on, gpu::format light ) {

	drawer = resolving_drawer ( );
	drawer.on = on;

	shade::result vertex_code;
	shade::result pixel_code;
	shade::result first_code;

	if ( !shaders_compile ( resolving_shader_source, "resolving_vertex", vertex_code, drawer.problem ) || !shaders_compile ( resolving_shader_source, "resolving_pixel", pixel_code, drawer.problem ) || !shaders_compile ( resolving_shader_source, "resolving_first_pixel", first_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.pixel = shaders_make ( on, pixel_code );
	drawer.first_pixel = shaders_make ( on, first_code );
	drawer.binding = shaders_binding ( pixel_code.reflect, "resolving_light" );

	if ( !shaders_layouts ( on, stages, 2, drawer.layouts ) || !drawer.vertex.value || !drawer.pixel.value || !drawer.first_pixel.value ) {

		drawer.problem = stock::text ( "the resolving shaders or layouts could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.pixel;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = RESOLVING_KNOB_BYTES;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = light;
	desc.color_count = 1;
	desc.name = "resolving";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	desc.pixel = drawer.first_pixel;
	desc.colors [ 0 ] = gpu::format::R16_FLOAT;
	desc.name = "resolving first";
	drawer.first = gpu::pipeline_make ( on, desc );

	if ( drawer.pipeline.value && drawer.first.value )
		return true;

	drawer.problem = stock::text ( "the resolving pipelines could not be made" );

	return false;

}

void graphics::resolving_end ( resolving_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.first );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.pixel );
	gpu::shader_destroy ( drawer.on, drawer.first_pixel );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = resolving_drawer ( );

}

gpu::bind_set graphics::resolving_set ( resolving_drawer& drawer, gpu::texture samples ) {

	gpu::bind_item item;

	item.slot = drawer.binding;
	item.picture = gpu::texture_view ( drawer.on, samples );

	return gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], &item, 1 );

}

bool graphics::resolving_draw ( resolving_drawer& drawer, gpu::commands list, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples, float gain ) {

	return resolving_run ( drawer, list, drawer.pipeline, from, into, width, height, samples, gain );

}

bool graphics::resolving_first ( resolving_drawer& drawer, gpu::commands list, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples ) {

	return resolving_run ( drawer, list, drawer.first, from, into, width, height, samples, 0.0f );

}

bool graphics::resolving_run ( resolving_drawer& drawer, gpu::commands list, gpu::pipeline by, gpu::bind_set from, gpu::texture into, int32_t width, int32_t height, int32_t samples, float gain ) {

	tools::mark_scope marked ( "resolve", tools::mark_group::PASS );
	const float knobs [ RESOLVING_KNOB_BYTES / 4 ] = { static_cast < float > ( samples ), gain };
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = "resolve";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, by ) && gpu::draw_data ( list, knobs, RESOLVING_KNOB_BYTES ) && gpu::bind_set_use ( list, 2, from ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}