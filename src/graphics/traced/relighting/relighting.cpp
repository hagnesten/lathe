#include "graphics/traced/relighting/relighting.h"
#include "graphics/facings/facings.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::relighting_source =
	"[draw] uniform lend_knobs {\n"
	"\tfloat4 right;\n"
	"\tfloat4 up;\n"
	"\tfloat4 deep_by;\n"
	"\tfloat4 view;\n"
	"\tfloat4 size;\n"
	"\tfloat4 before_x;\n"
	"\tfloat4 before_y;\n"
	"\tfloat4 before_w;\n"
	"}\n"
	"\n"
	"[material] texture2d lend_light;\n"
	"[material] texture2d lend_by;\n"
	"[material] texture2d lend_old;\n"
	"[material] texture2d lend_kept;\n"
	"[material] texture2d lend_deep;\n"
	"\n"
	"struct lend_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"struct lend_shown {\n"
	"\tfloat4 light : target0;\n"
	"\tfloat4 by : target1;\n"
	"}\n"
	"\n"
	"vertex lend_to_pixel lend_vertex ( uint corner : vertex_index ) {\n"
	"\tlend_to_pixel out;\n"
	"\tout.position = float4 ( float ( ( corner << 1u ) & 2u ) * 2.0 - 1.0, 1.0 - float ( corner & 2u ) * 2.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 lend_place ( int2 at, float away ) {\n"
	"\tint2 full = int2 ( size ( lend_deep ) );\n"
	"\tfloat2 on = ( float2 ( min ( at * int ( lend_knobs.size.w ), full - 1 ) ) + 0.5 ) / float2 ( full ) * 2.0 - 1.0;\n"
	"\tfloat2 across = ( float2 ( on.x, -on.y ) - lend_knobs.view.xy ) * float2 ( lend_knobs.right.w, lend_knobs.up.w );\n"
	"\treturn float3 ( across * ( lend_knobs.view.z > 0.5 ? 1.0 : away ), -away );\n"
	"}\n"
	"\n"
	"pixel lend_shown lend_blend ( lend_to_pixel from ) {\n"
	"\tlend_shown out;\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( lend_knobs.size.xy ) - 1;\n"
	"\tfloat4 now = load ( lend_light, at, 0 );\n"
	"\tfloat4 by = load ( lend_by, at, 0 );\n"
	"\tout.light = now;\n"
	"\tout.by = by;\n"
	"\tif ( by.w <= 0.0 || lend_knobs.size.z < 0.5 )\n"
	"\t\treturn out;\n"
	"\tfloat4 place = float4 ( lend_place ( at, by.z ), 1.0 );\n"
	"\tfloat3 was = float3 ( dot ( lend_knobs.before_x, place ), dot ( lend_knobs.before_y, place ), dot ( lend_knobs.before_w, place ) );\n"
	"\tif ( was.z <= 0.0 || abs ( was.x ) >= was.z || abs ( was.y ) >= was.z )\n"
	"\t\treturn out;\n"
	"\tfloat2 full = float2 ( size ( lend_deep ) );\n"
	"\tfloat2 spot = ( ( float2 ( was.x, -was.y ) / was.z * 0.5 + 0.5 ) * full - 0.5 ) / lend_knobs.size.w;\n"
	"\tint2 first = int2 ( floor ( spot ) );\n"
	"\tfloat2 past = spot - floor ( spot );\n"
	"\tfloat expected = lend_knobs.view.z > 0.5 ? by.z : was.z;\n"
	"\tfloat3 faced = facing_flat ( by.xyz );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat turns = 0.0;\n"
	"\tfloat total = 0.0;\n"
	"\tfor ( int i = 0; i < 4; i++ ) {\n"
	"\t\tint2 off = int2 ( i % 2, i / 2 );\n"
	"\t\tint2 there = clamp ( first + off, int2 ( 0, 0 ), last );\n"
	"\t\tfloat4 kept = load ( lend_kept, there, 0 );\n"
	"\t\tif ( kept.w <= 0.0 || abs ( kept.z - expected ) > expected * 0.03 + 0.02 || dot ( faced, facing_flat ( kept.xyz ) ) < 0.9 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat share = ( off.x == 0 ? 1.0 - past.x : past.x ) * ( off.y == 0 ? 1.0 - past.y : past.y );\n"
	"\t\tsum += load ( lend_old, there, 0 ) * share;\n"
	"\t\tturns += kept.w * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\tif ( total < 0.05 )\n"
	"\t\treturn out;\n"
	"\tturns = min ( turns / total + 1.0, 32.0 );\n"
	"\tout.light = lerp ( sum / total, now, 1.0 / turns );\n"
	"\tout.by.w = turns;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 lend_smooth ( lend_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( lend_knobs.size.xy ) - 1;\n"
	"\tfloat4 by = load ( lend_by, at, 0 );\n"
	"\tif ( by.w <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tint step = int ( lend_knobs.view.w );\n"
	"\tfloat3 faced = facing_flat ( by.xyz );\n"
	"\tfloat3 n = float3 ( dot ( faced, lend_knobs.right.xyz ), dot ( faced, lend_knobs.up.xyz ), dot ( faced, cross ( lend_knobs.right.xyz, lend_knobs.up.xyz ) ) );\n"
	"\tfloat3 place = lend_place ( at, by.z );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat total = 0.0;\n"
	"\tfor ( int i = 0; i < 9; i++ ) {\n"
	"\t\tint2 off = int2 ( i % 3 - 1, i / 3 - 1 );\n"
	"\t\tint2 there = at + off * step;\n"
	"\t\tif ( there.x < 0 || there.y < 0 || there.x > last.x || there.y > last.y )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat4 other = load ( lend_by, there, 0 );\n"
	"\t\tif ( other.w <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat gap = abs ( dot ( lend_place ( there, other.z ) - place, n ) );\n"
	"\t\tfloat share = ( off.x == 0 ? 1.0 : 0.5 ) * ( off.y == 0 ? 1.0 : 0.5 ) * other.w;\n"
	"\t\tshare *= exp ( -gap / ( by.z * 0.01 + 0.005 ) ) * pow ( max ( dot ( faced, facing_flat ( other.xyz ) ), 0.0 ), 16.0 );\n"
	"\t\tsum += load ( lend_light, there, 0 ) * share;\n"
	"\t\ttotal += share;\n"
	"\t}\n"
	"\treturn total > 0.0 ? sum / total : load ( lend_light, at, 0 );\n"
	"}\n";

bool graphics::relighting_begin ( relighting_drawer& drawer, gpu::device on ) {

	const char* names [ RELIGHTING_PICTURES ] = { "lend_light", "lend_by", "lend_old", "lend_kept", "lend_deep" };
	shade::result vertex;
	shade::result blend;
	shade::result smooth;
	stock::text source = stock::writer ( ).add ( facings_source ).add ( relighting_source ).take ( );

	drawer.on = on;

	if ( !shaders_compile ( source.get ( ), "lend_vertex", vertex, drawer.problem ) || !shaders_compile ( source.get ( ), "lend_blend", blend, drawer.problem ) || !shaders_compile ( source.get ( ), "lend_smooth", smooth, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex.reflect, &blend.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex );
	drawer.blend = shaders_make ( on, blend );
	drawer.smooth = shaders_make ( on, smooth );

	bool fine = shaders_layouts ( on, stages, 2, drawer.layouts );

	for ( int32_t i = 0; i < RELIGHTING_PICTURES; i++ )
		drawer.bindings [ i ] = shaders_binding ( blend.reflect, names [ i ] );

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.blend;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = sizeof ( crease_knobs );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.colors [ 1 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 2;
	desc.name = "light in mirrors";
	drawer.blend_pipeline = gpu::pipeline_make ( on, desc );
	desc.pixel = drawer.smooth;
	desc.color_count = 1;
	desc.colors [ 1 ] = gpu::pipeline_desc ( ).colors [ 1 ];
	desc.name = "smooth light in mirrors";
	drawer.smooth_pipeline = gpu::pipeline_make ( on, desc );
	fine = fine && drawer.blend_pipeline.value && drawer.smooth_pipeline.value;

	if ( !fine )
		drawer.problem = stock::text ( "the pipelines that light mirrored places could not be made" );

	return fine;

}

void graphics::relighting_end ( relighting_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.blend_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.smooth_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.blend );
	gpu::shader_destroy ( drawer.on, drawer.smooth );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = relighting_drawer ( );

}

int32_t graphics::relighting_size ( int32_t met ) {

	return ( met + RELIGHTING_STEP - 1 ) / RELIGHTING_STEP;

}

bool graphics::relighting_make ( relighting_drawer& drawer, int32_t width, int32_t height, relighting_picture& out ) {

	gpu::texture* all [ 7 ] = { &out.fresh, &out.fresh_by, &out.light [ 0 ], &out.light [ 1 ], &out.by [ 0 ], &out.by [ 1 ], &out.smooth };
	gpu::texture_desc desc;
	bool fine = true;

	desc.width = relighting_size ( width );
	desc.height = relighting_size ( height );
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "light in mirrors";

	for ( gpu::texture* one : all ) {

		*one = gpu::texture_make ( drawer.on, desc );
		fine = fine && one->value;

	}

	out.width = desc.width;
	out.height = desc.height;

	if ( !fine )
		relighting_drop ( drawer, out );

	return fine;

}

void graphics::relighting_drop ( relighting_drawer& drawer, relighting_picture& which ) {

	const gpu::texture all [ 7 ] = { which.fresh, which.fresh_by, which.light [ 0 ], which.light [ 1 ], which.by [ 0 ], which.by [ 1 ], which.smooth };

	for ( gpu::texture one : all )
		gpu::texture_destroy ( drawer.on, one );

	which = relighting_picture ( );

}

bool graphics::relighting_draw ( relighting_drawer& drawer, gpu::commands list, const meeting_view& view, const meeting_picture& from, relighting_picture& into ) {

	tools::mark_scope marked ( "light in mirrors", tools::mark_group::PASS );
	crease_knobs knobs;
	crease_lens lens;

	into.known = into.known && into.camera == view.camera;
	creases_lens ( view.view_projection, view.eye, lens );
	creases_before ( into.before, view.light->origin, view.eye, lens, knobs );
	stock::bytes_copy ( knobs.right, lens.right, 16 );
	stock::bytes_copy ( knobs.up, lens.up, 16 );
	stock::bytes_copy ( knobs.deep_by, lens.deep_by, 16 );
	knobs.view [ 0 ] = lens.middle [ 0 ];
	knobs.view [ 1 ] = lens.middle [ 1 ];
	knobs.view [ 2 ] = lens.ahead [ 3 ];
	knobs.size [ 0 ] = static_cast < float > ( into.width );
	knobs.size [ 1 ] = static_cast < float > ( into.height );
	knobs.size [ 2 ] = into.known ? 1.0f : 0.0f;
	knobs.size [ 3 ] = static_cast < float > ( from.step * RELIGHTING_STEP );

	int32_t next = 1 - into.now;
	const gpu::texture targets [ 2 ] = { into.light [ next ], into.by [ next ] };
	const gpu::texture turns [ 2 ] = { into.fresh, into.smooth };
	gpu::texture pictures [ RELIGHTING_PICTURES ] = { into.fresh, into.fresh_by, into.light [ into.now ], into.by [ into.now ], view.surfaces->deep };
	bool fine = relighting_pass ( drawer, list, drawer.blend_pipeline, knobs, pictures, targets, 2, "light in mirrors" );

	pictures [ 0 ] = into.light [ next ];
	pictures [ 1 ] = into.by [ next ];

	for ( int32_t i = 0; fine && i < RELIGHTING_SMOOTHS; i++ ) {

		knobs.view [ 3 ] = static_cast < float > ( 1 << ( RELIGHTING_SMOOTHS - 1 - i ) );
		fine = relighting_pass ( drawer, list, drawer.smooth_pipeline, knobs, pictures, &turns [ i % 2 ], 1, "smooth light in mirrors" );
		pictures [ 0 ] = turns [ i % 2 ];

	}

	into.now = next;
	into.known = fine;
	into.camera = view.camera;
	stock::bytes_copy ( into.before.view_projection, view.view_projection, 64 );
	stock::bytes_copy ( into.before.origin, view.light->origin, 24 );

	return fine;

}

bool graphics::relighting_pass ( relighting_drawer& drawer, gpu::commands list, gpu::pipeline with, const crease_knobs& knobs, const gpu::texture* pictures, const gpu::texture* into, int32_t count, const char* name ) {

	gpu::bind_item items [ RELIGHTING_PICTURES ];
	gpu::pass_desc pass;

	for ( int32_t i = 0; i < RELIGHTING_PICTURES; i++ ) {

		items [ i ].slot = drawer.bindings [ i ];
		items [ i ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		pass.colors [ i ].target = gpu::texture_view ( drawer.on, into [ i ] );
		pass.colors [ i ].load = gpu::load_choice::DISCARD;

	}

	pass.color_count = count;
	pass.width = static_cast < int32_t > ( knobs.size [ 0 ] );
	pass.height = static_cast < int32_t > ( knobs.size [ 1 ] );
	pass.name = name;

	gpu::bind_set set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, RELIGHTING_PICTURES );
	bool fine = set.value && gpu::pass_begin ( list, pass );

	if ( fine ) {

		gpu::viewport_set ( list, 0.0f, 0.0f, knobs.size [ 0 ], knobs.size [ 1 ] );
		gpu::scissor_set ( list, 0, 0, pass.width, pass.height );
		fine = gpu::pipeline_set ( list, with ) && gpu::draw_data ( list, &knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 3 );
		gpu::pass_end ( list );

	}

	gpu::bind_set_destroy ( drawer.on, set );

	return fine;

}