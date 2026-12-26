#include "graphics/traced/creasing/creasing.h"
#include "gpu/device/device.h"
#include "graphics/creases/creases.h"
#include "graphics/facings/facings.h"
#include "graphics/shaders/shaders.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::creasing_source =
	"[pass] image2d < rgba16f > creased_open;\n"
	"\n"
	"float3 creased_way ( uint which, uint spot, float3 flat ) {\n"
	"\tfloat one = float ( which * 16u + spot );\n"
	"\tfloat turn = one * 3.88322208;\n"
	"\tfloat out = ( one + 0.5 ) / 128.0;\n"
	"\tfloat3 across = facing_across ( flat );\n"
	"\treturn normalize ( ( across * cos ( turn ) + cross ( flat, across ) * sin ( turn ) ) * sqrt ( out ) + flat * sqrt ( 1.0 - out ) );\n"
	"}\n"
	"\n"
	"compute ( 8, 8, 1 ) void creased_trace ( uint3 thread : thread_id ) {\n"
	"\tfloat4 size = met_knobs.size;\n"
	"\tif ( float ( thread.x ) >= size.x || float ( thread.y ) >= size.y )\n"
	"\t\treturn;\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tfloat depth = load ( met_deep, at, 0 ).r;\n"
	"\tfloat3 flat = facing_flat ( load ( met_facing, at, 0 ).xyz );\n"
	"\tfloat3 look = depth > 0.0 ? met_looked ( at, depth, flat, float2 ( 0.5 ) ) : float3 ( 0.0 );\n"
	"\tfloat away = length ( look );\n"
	"\tfloat share = depth > 0.0 ? clamp ( ( met_knobs.eye.w - away ) / ( met_knobs.eye.w * 0.2 ), 0.0, 1.0 ) : 0.0;\n"
	"\tif ( share <= 0.0 ) {\n"
	"\t\tstore ( creased_open, at, float4 ( 1.0, 0.0, 0.0, 0.0 ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tfloat3 start = met_knobs.eye.xyz + look + flat * ( 0.0005 + away * size.w );\n"
	"\tuint apart = thread.x ^ thread.y;\n"
	"\tuint spot = ( apart & 1u ) | ( ( thread.y & 1u ) << 1u ) | ( ( apart & 2u ) << 1u ) | ( ( thread.y & 2u ) << 2u );\n"
	"\tfloat hidden = 0.0;\n"
	"\tfor ( uint i = 0u; i < 8u; i++ ) {\n"
	"\t\tuint4 hit = met_meet ( start, 0.0, creased_way ( i, spot, flat ), size.z );\n"
	"\t\tif ( hit.y != 4294967295u )\n"
	"\t\t\thidden += clamp ( 2.0 - 2.0 * as_float ( hit.x ) / size.z, 0.0, 1.0 );\n"
	"\t}\n"
	"\tstore ( creased_open, at, float4 ( 1.0 - hidden * 0.125, share, 0.0, 0.0 ) );\n"
	"}\n";

bool graphics::creasing_begin ( creasing_drawer& drawer, gpu::device on, bool own ) {

	const char* names [ CREASING_ITEMS ] = { "met_scene", "met_deep", "met_facing", "creased_open" };
	shade::result code;
	gpu::pipeline_desc desc;
	stock::text source = stock::writer ( ).add ( facings_source ).add ( walking_source ( own ) ).add ( meeting_rays_source ).add ( creasing_source ).take ( );

	drawer.on = on;

	if ( !shaders_compile ( source.get ( ), "creased_trace", code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };

	drawer.trace = shaders_make ( on, code );

	bool fine = shaders_layouts ( on, stages, 1, drawer.layouts );

	for ( int32_t i = 0; i < CREASING_ITEMS; i++ )
		drawer.bindings [ i ] = shaders_binding ( code.reflect, names [ i ] );

	desc.compute = drawer.trace;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.layouts [ 1 ];
	desc.draw_data_size = sizeof ( meeting_knobs );
	desc.name = "crease rays";
	drawer.pipeline = gpu::pipeline_make ( on, desc );
	fine = fine && drawer.pipeline.value;

	if ( !fine )
		drawer.problem = stock::text ( "the pipeline that sends rays into creases could not be made" );

	return fine;

}

void graphics::creasing_end ( creasing_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.pipeline );
	gpu::shader_destroy ( drawer.on, drawer.trace );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = creasing_drawer ( );

}

bool graphics::creasing_make ( creasing_drawer& drawer, int32_t width, int32_t height, meeting_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.uses = GPU_TEXTURE_STORAGE | GPU_TEXTURE_SAMPLED;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.name = "traced creases";
	out.light = gpu::texture_make ( drawer.on, desc );
	out.width = width;
	out.height = height;
	out.step = 1;

	return out.light.value != 0;

}

bool graphics::creasing_draw ( creasing_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const crease_settings& settings, const meeting_picture& into ) {

	tools::mark_scope marked ( "crease rays", tools::mark_group::PASS );
	const gpu::texture pictures [ CREASING_ITEMS - 1 ] = { view.surfaces->deep, view.surfaces->facing, into.light };
	gpu::bind_item items [ CREASING_ITEMS ];
	meeting_knobs knobs;

	meeting_knobs_fill ( view, into, knobs );
	knobs.eye [ 3 ] = settings.rays_reach;
	knobs.size [ 2 ] = settings.reach;
	items [ 0 ].slot = drawer.bindings [ 0 ];
	walking_bind ( around.walk, around.scene, items [ 0 ] );

	for ( int32_t i = 0; i < CREASING_ITEMS - 1; i++ ) {

		items [ i + 1 ].slot = drawer.bindings [ i + 1 ];
		items [ i + 1 ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	}

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 1 ], items, CREASING_ITEMS );
	bool fine = set.value && gpu::pipeline_set ( list, drawer.pipeline ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, ( into.width + 7 ) / 8, ( into.height + 7 ) / 8, 1 );

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}