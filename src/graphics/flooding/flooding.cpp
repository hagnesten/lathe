#include "graphics/flooding/flooding.h"
#include "graphics/lighting/lighting.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::flooding_source =
	"struct flood_quad {\n"
	"\tfloat4 place;\n"
	"\tfloat4 turn;\n"
	"\tfloat4 window;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 shine;\n"
	"}\n"
	"\n"
	"[draw] uniform flood_knobs {\n"
	"\tfloat4 a;\n"
	"\tfloat4 b;\n"
	"\tfloat4 c;\n"
	"\tfloat4 d;\n"
	"}\n"
	"\n"
	"[material] texture2d flood_one;\n"
	"[material] texture2d flood_two;\n"
	"[material] texture2d flood_three;\n"
	"[material] texture2d flood_four;\n"
	"[material] sampler flood_filter;\n"
	"\n"
	"struct flood_quad_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"\tfloat3 corner;\n"
	"\tfloat2 size;\n"
	"\tfloat4 tint;\n"
	"\tfloat4 shine;\n"
	"}\n"
	"\n"
	"struct flood_layers {\n"
	"\tfloat4 shine : target0;\n"
	"\tfloat4 skin : target1;\n"
	"}\n"
	"\n"
	"struct flood_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 uv;\n"
	"}\n"
	"\n"
	"vertex flood_quad_to_pixel flood_quad_vertex ( flood_quad from, uint corner_index : vertex_index ) {\n"
	"\tflood_quad_to_pixel out;\n"
	"\tfloat2 corner = float2 ( float ( corner_index & 1u ), float ( ( corner_index >> 1u ) & 1u ) );\n"
	"\tfloat2 local = ( corner - 0.5 ) * from.place.zw;\n"
	"\tfloat2 at = from.place.xy + float2 ( local.x * from.turn.x - local.y * from.turn.y, local.x * from.turn.y + local.y * from.turn.x );\n"
	"\tout.position = float4 ( at.x * flood_knobs.a.x * 2.0 - 1.0, 1.0 - at.y * flood_knobs.a.y * 2.0, 0, 1 );\n"
	"\tout.uv = lerp ( from.window.xy, from.window.zw, corner );\n"
	"\tout.corner = float3 ( corner - 0.5, from.turn.z );\n"
	"\tout.size = abs ( from.place.zw );\n"
	"\tout.tint = from.tint;\n"
	"\tout.shine = from.shine;\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float4 flood_seen ( flood_quad_to_pixel from ) {\n"
	"\tfloat4 seen = sample ( flood_one, flood_filter, from.uv ) * from.tint;\n"
	"\tif ( from.corner.z > 0.5 && dot ( from.corner.xy, from.corner.xy ) > 0.25 )\n"
	"\t\tseen.a = 0.0;\n"
	"\treturn seen;\n"
	"}\n"
	"\n"
	"pixel float4 flood_own ( flood_quad_to_pixel from ) {\n"
	"\tfloat2 inside = ( 0.5 - abs ( from.corner.xy ) ) * from.size;\n"
	"\tfloat edge = from.corner.z > 0.5 ? ( 0.5 - length ( from.corner.xy ) ) * min ( from.size.x, from.size.y ) : min ( inside.x, inside.y );\n"
	"\treturn float4 ( from.shine.rgb, flood_seen ( from ).a * clamp ( edge * 2.0, 0.0, 1.0 ) );\n"
	"}\n"
	"\n"
	"pixel flood_layers flood_glows ( flood_quad_to_pixel from ) {\n"
	"\tflood_layers out;\n"
	"\tfloat4 seen = flood_seen ( from );\n"
	"\tout.shine = float4 ( seen.rgb * from.shine.rgb, seen.a );\n"
	"\tout.skin = float4 ( seen.rgb * from.shine.a, seen.a );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"vertex flood_to_pixel flood_vertex ( uint corner : vertex_index ) {\n"
	"\tflood_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) );\n"
	"\tout.position = float4 ( at.x * 2.0 - 1.0, at.y * 2.0 - 1.0, 0, 1 );\n"
	"\tout.uv = float2 ( at.x, 1.0 - at.y );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"pixel float4 flood_matter ( flood_to_pixel from ) {\n"
	"\tint2 at = int2 ( floor ( from.uv * flood_knobs.a.xy ) );\n"
	"\tfloat4 shine = load ( flood_one, at, 0 );\n"
	"\tfloat4 skin = load ( flood_two, at, 0 );\n"
	"\tfloat3 light = sample_level ( flood_three, flood_filter, from.uv, 0.0 ).rgb * flood_knobs.a.z;\n"
	"\tif ( skin.a >= 0.5 )\n"
	"\t\treturn float4 ( shine.rgb + skin.rgb * light, 1 );\n"
	"\tif ( sample_level ( flood_four, flood_filter, from.uv, 0.0 ).b >= 0.5 )\n"
	"\t\treturn float4 ( light * 0.5, 1 );\n"
	"\treturn float4 ( 0, 0, 0, 0 );\n"
	"}\n"
	"\n"
	"pixel float4 flood_seed ( flood_to_pixel from ) {\n"
	"\tint2 at = int2 ( floor ( from.uv * flood_knobs.a.xy ) );\n"
	"\tfloat2 here = float2 ( at );\n"
	"\tfloat2 none = float2 ( -1.0, -1.0 );\n"
	"\treturn load ( flood_one, at, 0 ).a > 0.5 ? float4 ( here, none ) : float4 ( none, here );\n"
	"}\n"
	"\n"
	"pixel float4 flood_jump ( flood_to_pixel from ) {\n"
	"\tint2 at = int2 ( floor ( from.uv * flood_knobs.a.xy ) );\n"
	"\tint2 last = int2 ( flood_knobs.a.xy ) - int2 ( 1, 1 );\n"
	"\tint stride = int ( flood_knobs.a.z );\n"
	"\tfloat4 kept = float4 ( -1.0, -1.0, -1.0, -1.0 );\n"
	"\tfloat2 closest = float2 ( 100000000.0, 100000000.0 );\n"
	"\tfor ( int y = -1; y <= 1; y++ ) {\n"
	"\t\tfor ( int x = -1; x <= 1; x++ ) {\n"
	"\t\t\tint2 spot = at + int2 ( x, y ) * stride;\n"
	"\t\t\tif ( spot.x < 0 || spot.y < 0 || spot.x > last.x || spot.y > last.y )\n"
	"\t\t\t\tcontinue;\n"
	"\t\t\tfloat4 seen = load ( flood_one, spot, 0 );\n"
	"\t\t\tfloat2 solid = seen.xy - float2 ( at );\n"
	"\t\t\tfloat2 clear = seen.zw - float2 ( at );\n"
	"\t\t\tif ( seen.x >= 0.0 && dot ( solid, solid ) < closest.x ) {\n"
	"\t\t\t\tclosest.x = dot ( solid, solid );\n"
	"\t\t\t\tkept = float4 ( seen.xy, kept.zw );\n"
	"\t\t\t}\n"
	"\t\t\tif ( seen.z >= 0.0 && dot ( clear, clear ) < closest.y ) {\n"
	"\t\t\t\tclosest.y = dot ( clear, clear );\n"
	"\t\t\t\tkept = float4 ( kept.xy, seen.zw );\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn kept;\n"
	"}\n"
	"\n"
	"float4 flood_march ( float2 from, float2 along, float reach ) {\n"
	"\tfloat gone = 0.0;\n"
	"\tfor ( int k = 0; k < 64; k++ ) {\n"
	"\t\tif ( gone >= reach )\n"
	"\t\t\tbreak;\n"
	"\t\tfloat2 at = from + along * gone;\n"
	"\t\tif ( at.x < 0.0 || at.y < 0.0 || at.x >= flood_knobs.a.x || at.y >= flood_knobs.a.y )\n"
	"\t\t\tbreak;\n"
	"\t\tint2 texel = int2 ( floor ( at ) );\n"
	"\t\tfloat4 matter = load ( flood_one, texel, 0 );\n"
	"\t\tif ( matter.a > 0.5 )\n"
	"\t\t\treturn matter;\n"
	"\t\tfloat2 near = load ( flood_two, texel, 0 ).xy;\n"
	"\t\tif ( near.x < 0.0 )\n"
	"\t\t\tbreak;\n"
	"\t\tgone += max ( length ( near + 0.5 - at ) - 0.75, 0.5 );\n"
	"\t}\n"
	"\treturn float4 ( 0, 0, 0, 0 );\n"
	"}\n"
	"\n"
	"pixel float4 flood_rays ( flood_to_pixel from ) {\n"
	"\tint2 at = int2 ( floor ( from.uv * flood_knobs.b.zw ) );\n"
	"\tint2 probes = int2 ( flood_knobs.b.xy );\n"
	"\tint2 tile = at / probes;\n"
	"\tint across = int ( flood_knobs.a.z );\n"
	"\tfloat2 center = ( float2 ( at - tile * probes ) + 0.5 ) * flood_knobs.a.z;\n"
	"\tfloat turn = 6.283185307 / float ( across * across * 4 );\n"
	"\tfloat2 half = flood_knobs.b.xy * 0.5;\n"
	"\tfloat2 above = clamp ( center / ( flood_knobs.a.z * 2.0 ), float2 ( 0.5, 0.5 ), half - 0.5 );\n"
	"\tfloat3 sum = float3 ( 0.0 );\n"
	"\tfor ( int k = 0; k < 4; k++ ) {\n"
	"\t\tint ray = ( tile.y * across + tile.x ) * 4 + k;\n"
	"\t\tfloat angle = ( float ( ray ) + 0.5 ) * turn;\n"
	"\t\tfloat2 along = float2 ( cos ( angle ), sin ( angle ) );\n"
	"\t\tfloat4 seen = flood_march ( center + along * flood_knobs.c.x, along, flood_knobs.c.y );\n"
	"\t\tif ( seen.a > 0.5 )\n"
	"\t\t\tsum += seen.rgb;\n"
	"\t\telse if ( flood_knobs.a.w > 0.5 )\n"
	"\t\t\tsum += flood_knobs.d.rgb;\n"
	"\t\telse {\n"
	"\t\t\tint wide = across * 2;\n"
	"\t\t\tfloat2 corner = float2 ( float ( ray % wide ), float ( ray / wide ) ) * half;\n"
	"\t\t\tsum += sample_level ( flood_three, flood_filter, ( corner + above ) / flood_knobs.b.zw, 0.0 ).rgb;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn float4 ( sum * 0.25, 1 );\n"
	"}\n"
	"\n"
	"float4 flood_reaching ( float2 uv ) {\n"
	"\tfloat2 at = uv * flood_knobs.a.xy;\n"
	"\tfloat4 near = load ( flood_two, int2 ( floor ( at ) ), 0 );\n"
	"\tfloat deep = 0.0;\n"
	"\tif ( near.x == floor ( at.x ) && near.y == floor ( at.y ) ) {\n"
	"\t\tif ( near.z < 0.0 )\n"
	"\t\t\treturn float4 ( 0, 0, 0, 0 );\n"
	"\t\tfloat2 away = near.zw + 0.5 - at;\n"
	"\t\tdeep = max ( length ( away ), 0.001 );\n"
	"\t\tat = near.zw + 0.5 + away / deep;\n"
	"\t}\n"
	"\tat = clamp ( at, float2 ( 0.5, 0.5 ), flood_knobs.a.xy - 0.5 );\n"
	"\treturn float4 ( sample_level ( flood_one, flood_filter, at / flood_knobs.b.zw, 0.0 ).rgb, deep );\n"
	"}\n"
	"\n"
	"pixel float4 flood_bounce ( flood_to_pixel from ) {\n"
	"\tfloat4 skin = load ( flood_three, int2 ( floor ( from.uv * flood_knobs.a.xy ) ), 0 );\n"
	"\tfloat solid = sample_level ( flood_four, flood_filter, from.uv, 0.0 ).b >= 0.5 ? 0.5 : 0.0;\n"
	"\treturn float4 ( flood_reaching ( from.uv ).rgb * ( skin.a >= 0.5 ? skin.rgb : float3 ( solid, solid, solid ) ), 0 );\n"
	"}\n"
	"\n"
	"pixel float4 flood_light ( flood_to_pixel from ) {\n"
	"\tfloat3 light = sample_level ( flood_four, flood_filter, from.uv, 0.0 ).rgb;\n"
	"\tif ( flood_knobs.c.x > 0.0 ) {\n"
	"\t\tfloat4 seen = flood_reaching ( from.uv );\n"
	"\t\tlight += seen.rgb * flood_knobs.c.x * ( 1.0 - smoothstep ( 0.0, flood_knobs.c.y, seen.a ) );\n"
	"\t}\n"
	"\treturn float4 ( light * flood_knobs.c.z, 0 );\n"
	"}";

bool graphics::flooding_begin ( flood_drawer& drawer, gpu::device on ) {

	const char* entries [ FLOODING_PIPELINES ] = { "flood_own", "flood_glows", "flood_matter", "flood_seed", "flood_jump", "flood_rays", "flood_bounce", "flood_light" };
	const char* names [ FLOODING_PICTURES + 1 ] = { "flood_one", "flood_two", "flood_three", "flood_four", "flood_filter" };
	const int32_t matter = static_cast < int32_t > ( flood_step::MATTER );
	shade::result quad_code;
	shade::result cover_code;
	shade::result codes [ FLOODING_PIPELINES ];
	gpu::sampler_desc filter;

	drawer = flood_drawer ( );
	drawer.on = on;
	drawer.instances.name = "2d glows";

	if ( !shaders_compile ( flooding_source, "flood_quad_vertex", quad_code, drawer.problem ) || !shaders_compile ( flooding_source, "flood_vertex", cover_code, drawer.problem ) )
		return false;

	for ( int32_t i = 0; i < FLOODING_PIPELINES; i++ )
		if ( !shaders_compile ( flooding_source, entries [ i ], codes [ i ], drawer.problem ) )
			return false;

	const shade::reflection* stages [ 2 ] = { &quad_code.reflect, &codes [ matter ].reflect };

	for ( int32_t i = 0; i <= FLOODING_PICTURES; i++ )
		drawer.slots [ i ] = shaders_binding ( codes [ matter ].reflect, names [ i ] );

	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "2d glows";
	drawer.filter = gpu::sampler_make ( on, filter );
	drawer.quad_vertex = shaders_make ( on, quad_code );
	drawer.cover_vertex = shaders_make ( on, cover_code );

	bool fine = shaders_layouts ( on, stages, 2, drawer.layouts ) && drawer.filter.value;

	for ( int32_t i = 0; fine && i < FLOODING_PIPELINES; i++ ) {

		flood_step step = static_cast < flood_step > ( i );
		gpu::pipeline_desc desc;
		bool quads = step == flood_step::OWN || step == flood_step::GLOWS;

		drawer.pixels [ i ] = shaders_make ( on, codes [ i ] );
		desc.vertex = quads ? drawer.quad_vertex : drawer.cover_vertex;
		desc.pixel = drawer.pixels [ i ];
		desc.layout_count = 3;

		for ( int32_t k = 0; k < 3; k++ )
			desc.layouts [ k ] = drawer.layouts [ k ];

		desc.draw_data_size = FLOODING_KNOB_BYTES;
		desc.color_count = 1;
		desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
		desc.name = entries [ i ];

		if ( step == flood_step::BOUNCE || step == flood_step::LIGHT )
			desc.blends [ 0 ] = gpu::blend_add ( );

		if ( quads ) {

			desc.color_count = step == flood_step::OWN ? 1 : FLOODING_LAYERS;
			desc.shape = gpu::topology::TRIANGLE_STRIP;
			desc.streams [ 0 ].stride = FLOODING_QUAD_BYTES;
			desc.streams [ 0 ].per_instance = true;
			desc.stream_count = 1;
			desc.attribute_count = FLOODING_QUAD_ROWS;

			for ( int32_t k = 0; k < FLOODING_QUAD_ROWS; k++ )
				desc.attributes [ k ] = gpu::vertex_attribute { k, 0, gpu::vertex_format::FLOAT4, k * 16 };

			for ( int32_t k = 0; k < desc.color_count; k++ ) {

				desc.colors [ k ] = gpu::format::RGBA16_FLOAT;
				desc.blends [ k ] = gpu::blend_alpha ( );

			}

		}

		drawer.pipelines [ i ] = gpu::pipeline_make ( on, desc );
		fine = drawer.pipelines [ i ].value != 0;

	}

	if ( !fine )
		drawer.problem = stock::text ( "the shaders, layouts or sampler of 2D flood light could not be made" );

	return fine;

}

void graphics::flooding_end ( flood_drawer& drawer ) {

	flooding_forget ( drawer );

	for ( flood_sheet& sheet : drawer.sheets )
		flooding_sheet_drop ( drawer, sheet );

	for ( int32_t i = 0; i < FLOODING_PIPELINES; i++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.pipelines [ i ] );
		gpu::shader_destroy ( drawer.on, drawer.pixels [ i ] );

	}

	gpu::shader_destroy ( drawer.on, drawer.quad_vertex );
	gpu::shader_destroy ( drawer.on, drawer.cover_vertex );

	for ( gpu::bind_layout layout : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, layout );

	gpu::sampler_destroy ( drawer.on, drawer.filter );
	instances_drop ( drawer.on, drawer.instances );
	drawer = flood_drawer ( );

}

void graphics::flooding_clear ( flood_drawer& drawer ) {

	drawer.placed.clear ( );
	drawer.spans.clear ( );

}

void graphics::flooding_add ( flood_drawer& drawer, const flat_glow& glow, gpu::texture picture, int32_t first ) {

	float left = glow.window [ 0 ];
	float top = glow.window [ 1 ];
	float right = left + glow.window [ 2 ];
	float bottom = top + glow.window [ 3 ];
	flood_quad made = { {
		{ glow.center [ 0 ], glow.center [ 1 ], glow.size [ 0 ], glow.size [ 1 ] },
		{ stock::cos ( glow.angle ), stock::sin ( glow.angle ), glow.round ? 1.0f : 0.0f, 0.0f },
		{ glow.flip_x ? right : left, glow.flip_y ? bottom : top, glow.flip_x ? left : right, glow.flip_y ? top : bottom },
		{ glow.tint [ 0 ], glow.tint [ 1 ], glow.tint [ 2 ], glow.tint [ 3 ] },
		{ glow.shine [ 0 ], glow.shine [ 1 ], glow.shine [ 2 ], glow.bounce }
	} };

	if ( drawer.spans.count ( ) <= first || drawer.spans.back ( ).picture.value != picture.value )
		drawer.spans.push ( flood_span { picture, drawer.placed.count ( ), 0 } );

	drawer.spans.back ( ).count++;
	drawer.placed.push ( made );

}

bool graphics::flooding_prepare ( flood_drawer& drawer ) {

	if ( drawer.placed.empty ( ) )
		return true;

	int64_t bytes = static_cast < int64_t > ( drawer.placed.count ( ) ) * FLOODING_QUAD_BYTES;
	uint8_t* into = instances_take ( drawer.on, drawer.instances, bytes, drawer.offset );

	if ( !into )
		return false;

	stock::bytes_copy ( into, drawer.placed.data ( ), bytes );

	return true;

}

int32_t graphics::flooding_levels ( int32_t width, int32_t height ) {

	float across = stock::sqrt ( static_cast < float > ( width ) * static_cast < float > ( width ) + static_cast < float > ( height ) * static_cast < float > ( height ) );
	float reached = 1.0f;
	float next = 4.0f;
	int32_t levels = 1;

	while ( reached < across && levels < FLOODING_LEVELS_MOST ) {

		reached += next;
		next *= 4.0f;
		levels++;

	}

	return levels;

}

gpu::texture graphics::flooding_texture ( gpu::device on, int32_t width, int32_t height ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "2d flood light";

	return gpu::texture_make ( on, desc );

}

graphics::flood_sheet* graphics::flooding_sheet ( flood_drawer& drawer, int32_t width, int32_t height, int32_t scale, int64_t frame ) {

	flood_sheet* found = nullptr;

	for ( flood_sheet& one : drawer.sheets )
		if ( !one.taken && one.full_width == width && one.full_height == height && one.scale == scale )
			found = &one;

	if ( !found ) {

		flood_sheet made;

		made.full_width = width;
		made.full_height = height;
		made.scale = scale;
		made.own = flooding_texture ( drawer.on, width, height );

		bool fine = made.own.value && ( scale == 0 || flooding_sheet_fill ( drawer, made ) );

		if ( !fine ) {

			flooding_sheet_drop ( drawer, made );

			return nullptr;

		}

		drawer.sheets.push ( made );
		found = &drawer.sheets.back ( );

	}

	found->taken = true;
	found->used = frame;

	return found;

}

bool graphics::flooding_sheet_fill ( flood_drawer& drawer, flood_sheet& sheet ) {

	sheet.width = ( sheet.full_width + sheet.scale - 1 ) / sheet.scale;
	sheet.height = ( sheet.full_height + sheet.scale - 1 ) / sheet.scale;
	sheet.levels = flooding_levels ( sheet.width, sheet.height );

	int32_t most = 1 << ( sheet.levels - 1 );

	sheet.wide = ( sheet.width + most - 1 ) / most * most;
	sheet.high = ( sheet.height + most - 1 ) / most * most;
	sheet.matter = flooding_texture ( drawer.on, sheet.width, sheet.height );

	bool fine = sheet.matter.value != 0;

	for ( int32_t i = 0; i < 2; i++ ) {

		sheet.layers [ i ] = flooding_texture ( drawer.on, sheet.width, sheet.height );
		sheet.seeds [ i ] = flooding_texture ( drawer.on, sheet.width, sheet.height );
		sheet.rays [ i ] = flooding_texture ( drawer.on, sheet.wide, sheet.high );
		fine = fine && sheet.layers [ i ].value && sheet.seeds [ i ].value && sheet.rays [ i ].value;

	}

	return fine;

}

void graphics::flooding_sheet_drop ( flood_drawer& drawer, flood_sheet& sheet ) {

	gpu::texture_destroy ( drawer.on, sheet.own );
	gpu::texture_destroy ( drawer.on, sheet.matter );

	for ( int32_t i = 0; i < 2; i++ ) {

		gpu::texture_destroy ( drawer.on, sheet.layers [ i ] );
		gpu::texture_destroy ( drawer.on, sheet.seeds [ i ] );
		gpu::texture_destroy ( drawer.on, sheet.rays [ i ] );

	}

}

void graphics::flooding_settle ( flood_drawer& drawer, int64_t frame ) {

	for ( int32_t i = drawer.sheets.count ( ) - 1; i >= 0; i-- ) {

		drawer.sheets [ i ].taken = false;

		if ( frame - drawer.sheets [ i ].used < FLOODING_IDLE )
			continue;

		flooding_forget ( drawer );
		flooding_sheet_drop ( drawer, drawer.sheets [ i ] );
		drawer.sheets.remove ( i );

	}

}

void graphics::flooding_forget ( flood_drawer& drawer ) {

	for ( const flood_set& one : drawer.sets )
		gpu::bind_set_destroy ( drawer.on, one.set );

	drawer.sets.clear ( );

}

gpu::bind_set graphics::flooding_set ( flood_drawer& drawer, const gpu::texture* pictures ) {

	flood_set made;
	gpu::bind_item items [ FLOODING_PICTURES + 1 ];

	for ( int32_t i = 0; i < FLOODING_PICTURES; i++ )
		made.pictures [ i ] = pictures [ i ].value;

	for ( const flood_set& one : drawer.sets )
		if ( stock::bytes_equal ( one.pictures, made.pictures, sizeof ( made.pictures ) ) )
			return one.set;

	if ( drawer.sets.count ( ) >= FLOODING_SETS_MOST )
		flooding_forget ( drawer );

	for ( int32_t i = 0; i <= FLOODING_PICTURES; i++ )
		items [ i ].slot = drawer.slots [ i ];

	for ( int32_t i = 0; i < FLOODING_PICTURES; i++ )
		items [ i ].picture = gpu::texture_view ( drawer.on, pictures [ i ] );

	items [ FLOODING_PICTURES ].filter = drawer.filter;
	made.set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, FLOODING_PICTURES + 1 );

	if ( made.set.value )
		drawer.sets.push ( made );

	return made.set;

}

bool graphics::flooding_pass ( flood_drawer& drawer, gpu::commands list, flood_step step, gpu::texture into, int32_t width, int32_t height, const gpu::texture* pictures, const float* knobs ) {

	gpu::bind_set set = flooding_set ( drawer, pictures );
	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = step == flood_step::BOUNCE || step == flood_step::LIGHT ? gpu::load_choice::LOAD : gpu::load_choice::CLEAR;
	pass.color_count = 1;
	pass.width = width;
	pass.height = height;
	pass.name = "2d flood light";

	if ( !set.value || !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( height ) );
	gpu::scissor_set ( list, 0, 0, width, height );

	bool fine = gpu::pipeline_set ( list, drawer.pipelines [ static_cast < int32_t > ( step ) ] ) && gpu::draw_data ( list, knobs, FLOODING_KNOB_BYTES ) && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::flooding_quads ( flood_drawer& drawer, gpu::commands list, const flood_sheet& sheet, flood_step step, int32_t first, int32_t count ) {

	const float knobs [ FLOODING_KNOBS ] = { 1.0f / static_cast < float > ( sheet.full_width ), 1.0f / static_cast < float > ( sheet.full_height ) };
	bool own = step == flood_step::OWN;
	gpu::pass_desc pass;

	pass.color_count = own ? 1 : FLOODING_LAYERS;
	pass.width = own ? sheet.full_width : sheet.width;
	pass.height = own ? sheet.full_height : sheet.height;
	pass.name = "2d glows";

	for ( int32_t i = 0; i < pass.color_count; i++ )
		pass.colors [ i ].target = gpu::texture_view ( drawer.on, own ? sheet.own : sheet.layers [ i ] );

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( pass.width ), static_cast < float > ( pass.height ) );
	gpu::scissor_set ( list, 0, 0, pass.width, pass.height );

	bool fine = count == 0 || ( gpu::pipeline_set ( list, drawer.pipelines [ static_cast < int32_t > ( step ) ] ) && gpu::draw_data ( list, knobs, FLOODING_KNOB_BYTES ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, drawer.offset ) );

	for ( int32_t s = first; fine && s < first + count; s++ ) {

		const flood_span& span = drawer.spans [ s ];
		const gpu::texture pictures [ FLOODING_PICTURES ] = { span.picture, span.picture, span.picture, span.picture };
		gpu::bind_set set = flooding_set ( drawer, pictures );

		fine = set.value && gpu::bind_set_use ( list, 2, set ) && gpu::draw ( list, 4, span.count, 0, span.first );

	}

	gpu::pass_end ( list );

	return fine;

}

bool graphics::flooding_matter ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, gpu::texture light, gpu::texture surface ) {

	float knobs [ FLOODING_KNOBS ] = { static_cast < float > ( sheet.width ), static_cast < float > ( sheet.height ), 1.0f / LIGHTING_HELD };
	const gpu::texture lit [ FLOODING_PICTURES ] = { sheet.layers [ 0 ], sheet.layers [ 1 ], light, surface };
	const gpu::texture whole [ FLOODING_PICTURES ] = { sheet.matter, sheet.matter, sheet.matter, sheet.matter };
	bool fine = flooding_pass ( drawer, list, flood_step::MATTER, sheet.matter, sheet.width, sheet.height, lit, knobs ) && flooding_pass ( drawer, list, flood_step::SEED, sheet.seeds [ 0 ], sheet.width, sheet.height, whole, knobs );
	int32_t stride = 1;

	while ( stride * 2 < stock::max ( sheet.width, sheet.height ) )
		stride *= 2;

	for ( ; fine && stride > 0; stride /= 2 ) {

		const gpu::texture from [ FLOODING_PICTURES ] = { sheet.seeds [ 0 ], sheet.seeds [ 0 ], sheet.seeds [ 0 ], sheet.seeds [ 0 ] };

		knobs [ 2 ] = static_cast < float > ( stride );
		fine = flooding_pass ( drawer, list, flood_step::JUMP, sheet.seeds [ 1 ], sheet.width, sheet.height, from, knobs );
		stock::swap ( sheet.seeds [ 0 ], sheet.seeds [ 1 ] );

	}

	return fine;

}

bool graphics::flooding_rays ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, const float* sky ) {

	bool fine = true;

	for ( int32_t level = sheet.levels - 1; fine && level >= 0; level-- ) {

		const gpu::texture from [ FLOODING_PICTURES ] = { sheet.matter, sheet.seeds [ 0 ], sheet.rays [ 0 ], sheet.rays [ 0 ] };
		int32_t across = 1 << level;
		float reach = static_cast < float > ( 1ll << ( level * 2 ) );

		const float knobs [ FLOODING_KNOBS ] = {
			static_cast < float > ( sheet.width ), static_cast < float > ( sheet.height ), static_cast < float > ( across ), level == sheet.levels - 1 ? 1.0f : 0.0f,
			static_cast < float > ( sheet.wide / across ), static_cast < float > ( sheet.high / across ), static_cast < float > ( sheet.wide ), static_cast < float > ( sheet.high ),
			( reach - 1.0f ) / 3.0f, reach, 0.0f, 0.0f,
			sky [ 0 ], sky [ 1 ], sky [ 2 ], 0.0f
		};

		fine = flooding_pass ( drawer, list, flood_step::RAYS, sheet.rays [ 1 ], sheet.wide, sheet.high, from, knobs );
		stock::swap ( sheet.rays [ 0 ], sheet.rays [ 1 ] );

	}

	return fine;

}

bool graphics::flooding_spread ( flood_drawer& drawer, gpu::commands list, flood_sheet& sheet, const flat_flood& flood, gpu::texture light, gpu::texture surface ) {

	bool fine = flooding_matter ( drawer, list, sheet, light, surface ) && flooding_rays ( drawer, list, sheet, flood.sky );

	if ( !fine || flood.bounces < 2 )
		return fine;

	const float knobs [ FLOODING_KNOBS ] = { static_cast < float > ( sheet.width ), static_cast < float > ( sheet.height ), 0.0f, 0.0f, 0.0f, 0.0f, static_cast < float > ( sheet.wide ), static_cast < float > ( sheet.high ) };
	const gpu::texture from [ FLOODING_PICTURES ] = { sheet.rays [ 0 ], sheet.seeds [ 0 ], sheet.layers [ 1 ], surface };

	return flooding_pass ( drawer, list, flood_step::BOUNCE, sheet.matter, sheet.width, sheet.height, from, knobs ) && flooding_rays ( drawer, list, sheet, flood.sky );

}

bool graphics::flooding_render ( flood_drawer& drawer, gpu::commands list, const flat_flood& flood, gpu::texture light, gpu::texture surface, int32_t width, int32_t height, int32_t first, int32_t count, int64_t frame ) {

	tools::mark_scope marked ( "2d flood light", tools::mark_group::PASS );
	bool spread = flood.strength > 0.0f;
	int32_t scale = stock::max ( flood.pixels, ( stock::max ( width, height ) + FLOODING_SIDE_MOST - 1 ) / FLOODING_SIDE_MOST );
	flood_sheet* sheet = flooding_sheet ( drawer, width, height, spread ? scale : 0, frame );

	if ( !sheet || !flooding_quads ( drawer, list, *sheet, flood_step::OWN, first, count ) )
		return false;

	if ( spread && !( flooding_quads ( drawer, list, *sheet, flood_step::GLOWS, first, count ) && flooding_spread ( drawer, list, *sheet, flood, light, surface ) ) )
		return false;

	const float knobs [ FLOODING_KNOBS ] = {
		static_cast < float > ( sheet->width ), static_cast < float > ( sheet->height ), 0.0f, 0.0f,
		0.0f, 0.0f, static_cast < float > ( sheet->wide ), static_cast < float > ( sheet->high ),
		flood.strength, stock::max ( flood.depth / static_cast < float > ( scale ), 0.001f ), LIGHTING_HELD
	};
	const gpu::texture from [ FLOODING_PICTURES ] = { spread ? sheet->rays [ 0 ] : sheet->own, spread ? sheet->seeds [ 0 ] : sheet->own, sheet->own, sheet->own };

	return flooding_pass ( drawer, list, flood_step::LIGHT, light, width, height, from, knobs );

}