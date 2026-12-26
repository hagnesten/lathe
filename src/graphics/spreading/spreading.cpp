#include "graphics/spreading/spreading.h"
#include "graphics/canvas/canvas.h"
#include "graphics/creases/creases.h"
#include "graphics/materials/materials.h"
#include "graphics/meshes/meshes.h"
#include "graphics/post/post.h"
#include "graphics/shaders/shaders.h"
#include "models/materials/materials.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::spreading_shader_source =
	"const int SPREADING_TAPS = 20;\n"
	"const float SPREADING_REACH = 3.6;\n"
	"\n"
	"float3 spreading_place ( int2 at ) {\n"
	"\tfloat depth = load ( post_glow, at, 0 ).r;\n"
	"\tfloat away = ( post_knobs.a.x * depth + post_knobs.a.y ) / ( post_knobs.a.z * depth + post_knobs.a.w );\n"
	"\tfloat2 on = ( float2 ( at ) + 0.5 ) / post_knobs.c.xy * 2.0 - 1.0;\n"
	"\tfloat2 aside = ( float2 ( on.x, -on.y ) - post_knobs.b.zw ) * post_knobs.b.xy;\n"
	"\treturn float3 ( aside * ( post_knobs.c.z > 0.5 ? 1.0 : away ), away );\n"
	"}\n"
	"\n"
	"float spreading_share ( float square ) {\n"
	"\treturn exp ( square * -4.0816327 ) * 1.4285714 + exp ( square * -0.3472222 ) * 0.4166667;\n"
	"}\n"
	"\n"
	"float4 spreading_along ( int2 at, float2 way ) {\n"
	"\tfloat4 own = load ( post_source, at, 0 );\n"
	"\tif ( own.a <= 0.0 )\n"
	"\t\treturn float4 ( 0.0 );\n"
	"\tfloat3 here = spreading_place ( at );\n"
	"\tfloat2 pixels = own.a / ( post_knobs.b.xy * ( post_knobs.c.z > 0.5 ? 1.0 : here.z ) ) * post_knobs.c.xy * 0.5;\n"
	"\tfloat apart = max ( dot ( pixels, way ) * SPREADING_REACH / float ( SPREADING_TAPS ), 1.0 );\n"
	"\tfloat3 sum = own.rgb * spreading_share ( 0.0 );\n"
	"\tfloat weight = spreading_share ( 0.0 );\n"
	"\tfor ( int i = -SPREADING_TAPS; i <= SPREADING_TAPS; i++ ) {\n"
	"\t\tint2 there = at + int2 ( floor ( way * ( float ( i ) * apart ) + 0.5 ) );\n"
	"\t\tif ( i == 0 || there.x < 0 || there.y < 0 || there.x >= int ( post_knobs.c.x ) || there.y >= int ( post_knobs.c.y ) )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat4 lit = load ( post_source, there, 0 );\n"
	"\t\tif ( lit.a <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 gap = ( spreading_place ( there ) - here ) / own.a;\n"
	"\t\tfloat share = spreading_share ( dot ( gap, gap ) );\n"
	"\t\tsum += lit.rgb * share;\n"
	"\t\tweight += share;\n"
	"\t}\n"
	"\treturn float4 ( sum / weight, own.a );\n"
	"}\n"
	"\n"
	"pixel float4 spreading_across ( post_to_pixel from ) {\n"
	"\treturn spreading_along ( int2 ( from.position.xy ), float2 ( 1.0, 0.0 ) );\n"
	"}\n"
	"\n"
	"pixel float4 spreading_down ( post_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\treturn float4 ( spreading_along ( at, float2 ( 0.0, 1.0 ) ).rgb - load ( post_eye, at, 0 ).rgb, 1.0 );\n"
	"}\n"
	"\n";

bool graphics::spreading_begin ( post_drawer& drawer, const char* source ) {

	const char* names [ POST_SPREADING_PASSES ] = { "spreading_across", "spreading_down" };

	for ( int32_t i = 0; i < POST_SPREADING_PASSES; i++ ) {

		shade::result code;

		if ( !shaders_compile ( source, names [ i ], code, drawer.problem ) )
			return false;

		drawer.spreading_shaders [ i ] = shaders_make ( drawer.on, code );
		drawer.spreading_pipelines [ i ] = post_pipeline ( drawer, drawer.spreading_shaders [ i ], drawer.light, gpu::blend_desc ( ), names [ i ] );

		if ( drawer.spreading_pipelines [ i ].value )
			continue;

		drawer.problem = stock::text ( "the pipelines that spread light inside soft things could not be made" );

		return false;

	}

	return true;

}

void graphics::spreading_end ( post_drawer& drawer ) {

	for ( int32_t i = 0; i < POST_SPREADING_PASSES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.spreading_pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.spreading_shaders [ i ] );

	}

}

bool graphics::spreading_wanted ( const mesh_drawer& meshes, const scene_view& view ) {

	bool any = false;

	for ( const material_slot& one : meshes.looks )
		any = any || models::material_spreads ( one.look );

	if ( !any || view.light.output != MESH_OUTPUT_LIT )
		return false;

	for ( const mesh_item& item : view.items ) {

		const material_slot* look = materials_find ( meshes, item.material );

		if ( look && models::material_spreads ( look->look ) )
			return true;

	}

	for ( int32_t i = 0; view.standing && i < view.standing->materials.count ( ); i++ ) {

		const material_slot* look = materials_find ( meshes, view.standing->materials [ i ] );

		if ( look && models::material_spreads ( look->look ) )
			return true;

	}

	return false;

}

bool graphics::spreading_make ( gpu::device on, int32_t width, int32_t height, spread_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "soft light";
	out.light = gpu::texture_make ( on, desc );
	desc.name = "soft light across";
	out.across = gpu::texture_make ( on, desc );
	desc.name = "soft light change";
	out.change = gpu::texture_make ( on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "soft light depth";
	out.deep = gpu::texture_make ( on, desc );
	out.width = width;
	out.height = height;

	if ( out.light.value && out.across.value && out.change.value && out.deep.value )
		return true;

	spreading_drop ( on, out );

	return false;

}

void graphics::spreading_drop ( gpu::device on, spread_picture& which ) {

	gpu::texture_destroy ( on, which.light );
	gpu::texture_destroy ( on, which.deep );
	gpu::texture_destroy ( on, which.across );
	gpu::texture_destroy ( on, which.change );
	which = spread_picture ( );

}

bool graphics::spreading_surface ( gpu::commands list, gpu::device on, const spread_picture& into ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( on, into.light );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( on, into.deep );
	pass.depth.clear.depth = 0.0f;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "soft light";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
	gpu::scissor_set ( list, 0, 0, into.width, into.height );

	return true;

}

bool graphics::spreading_draw ( post_drawer& drawer, gpu::commands list, const spread_picture& of, const float* view_projection, const float* eye ) {

	tools::mark_scope marked ( "soft light", tools::mark_group::PASS );
	float knobs [ POST_KNOBS ] = { };
	crease_lens lens;

	creases_lens ( view_projection, eye, lens );

	for ( int32_t i = 0; i < 4; i++ )
		knobs [ i ] = lens.deep_by [ i ];

	knobs [ 4 ] = lens.right [ 3 ];
	knobs [ 5 ] = lens.up [ 3 ];
	knobs [ 6 ] = lens.middle [ 0 ];
	knobs [ 7 ] = lens.middle [ 1 ];
	knobs [ 8 ] = static_cast < float > ( of.width );
	knobs [ 9 ] = static_cast < float > ( of.height );
	knobs [ 10 ] = lens.ahead [ 3 ];

	const gpu::texture lit [ POST_PICTURES ] = { of.light, of.deep };
	const gpu::texture half [ POST_PICTURES ] = { of.across, of.deep, of.light };

	return post_pass ( drawer, list, drawer.spreading_pipelines [ SPREADING_ACROSS ], of.across, of.width, of.height, false, lit, knobs, "soft light" ) && post_pass ( drawer, list, drawer.spreading_pipelines [ SPREADING_DOWN ], of.change, of.width, of.height, false, half, knobs, "soft light" );

}