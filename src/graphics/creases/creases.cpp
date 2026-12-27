#include "graphics/creases/creases.h"
#include "graphics/facings/facings.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::creases_shader_source =
	"struct crease_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"}\n"
	"\n"
	"[draw] uniform crease_knobs {\n"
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
	"[material] texture2d crease_deep;\n"
	"[material] texture2d crease_facing;\n"
	"[material] texture2d crease_rough;\n"
	"[material] texture2d crease_before;\n"
	"[material] sampler crease_filter;\n"
	"\n"
	"vertex crease_to_pixel crease_vertex ( uint corner : vertex_index ) {\n"
	"\tcrease_to_pixel out;\n"
	"\tout.position = float4 ( float ( ( corner << 1u ) & 2u ) * 2.0 - 1.0, 1.0 - float ( corner & 2u ) * 2.0, 0, 1 );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float crease_away ( float depth ) {\n"
	"\tfloat4 by = crease_knobs.deep_by;\n"
	"\treturn ( by.x * depth + by.y ) / ( by.z * depth + by.w );\n"
	"}\n"
	"\n"
	"float3 crease_place ( int2 at, float depth ) {\n"
	"\tfloat away = crease_away ( depth );\n"
	"\tfloat2 on = ( float2 ( at ) + 0.5 ) / crease_knobs.size.xy * 2.0 - 1.0;\n"
	"\tfloat2 across = ( float2 ( on.x, -on.y ) - crease_knobs.view.xy ) * float2 ( crease_knobs.right.w, crease_knobs.up.w );\n"
	"\treturn float3 ( across * ( crease_knobs.size.z > 0.5 ? 1.0 : away ), -away );\n"
	"}\n"
	"\n"
	"float crease_arc ( float edge, float lean, float cos_lean ) {\n"
	"\treturn ( cos_lean + 2.0 * edge * sin ( lean ) - cos ( 2.0 * edge - lean ) ) * 0.25;\n"
	"}\n"
	"\n"
	"float3 crease_faced ( int2 at ) {\n"
	"\tfloat3 faced = facing_flat ( load ( crease_facing, at, 0 ).xyz );\n"
	"\treturn normalize ( float3 ( dot ( faced, crease_knobs.right.xyz ), dot ( faced, crease_knobs.up.xyz ), dot ( faced, cross ( crease_knobs.right.xyz, crease_knobs.up.xyz ) ) ) );\n"
	"}\n"
	"\n"
	"float3 crease_lit ( float3 place, float far ) {\n"
	"\tfloat4 spot = float4 ( place, 1.0 );\n"
	"\tfloat3 seen = float3 ( dot ( crease_knobs.before_x, spot ), dot ( crease_knobs.before_y, spot ), dot ( crease_knobs.before_w, spot ) );\n"
	"\tif ( seen.z <= 0.0 || abs ( seen.x ) >= seen.z || abs ( seen.y ) >= seen.z )\n"
	"\t\treturn float3 ( 0.0 );\n"
	"\treturn sample_level ( crease_before, crease_filter, seen.xy / seen.z * float2 ( 0.5, -0.5 ) + 0.5, log2 ( max ( far * 0.125, 1.0 ) ) ).rgb;\n"
	"}\n"
	"\n"
	"float4 crease_gather ( int2 at, bool lit ) {\n"
	"\tint2 size = int2 ( crease_knobs.size.xy );\n"
	"\tfloat depth = load ( crease_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float4 ( 1.0, 0.0, 0.0, 0.0 );\n"
	"\tfloat3 n = crease_faced ( at );\n"
	"\tfloat3 here = crease_place ( at, depth );\n"
	"\tbool level = crease_knobs.size.z > 0.5;\n"
	"\tfloat3 toward = level ? float3 ( 0.0, 0.0, 1.0 ) : normalize ( -here );\n"
	"\tfloat reach = crease_knobs.view.z;\n"
	"\tfloat2 rayed = load ( crease_rough, at, 0 ).xy;\n"
	"\tif ( !lit && rayed.y >= 1.0 )\n"
	"\t\treturn float4 ( pow ( rayed.x, crease_knobs.view.w ), 0.0, 0.0, 0.0 );\n"
	"\tfloat around = reach * crease_knobs.size.y * 0.5 / ( crease_knobs.up.w * ( level ? 1.0 : -here.z ) );\n"
	"\tif ( around < 1.0 )\n"
	"\t\treturn float4 ( 1.0, 0.0, 0.0, 0.0 );\n"
	"\taround = min ( around, crease_knobs.size.y * ( lit ? 0.75 : 0.5 ) );\n"
	"\tint steps = lit ? 16 : 8;\n"
	"\tfloat turn = float ( ( ( ( at.x + at.y ) & 3 ) << 2 ) + ( at.x & 3 ) ) * 0.0625;\n"
	"\tfloat start = float ( ( at.y - at.x ) & 3 ) * 0.25;\n"
	"\tfloat open = 0.0;\n"
	"\tfloat whole = 0.0;\n"
	"\tfloat3 light = float3 ( 0.0 );\n"
	"\tfor ( int s = 0; s < 2; s++ ) {\n"
	"\t\tfloat angle = ( float ( s ) + turn ) * 1.57079633;\n"
	"\t\tfloat3 along = float3 ( cos ( angle ), sin ( angle ), 0.0 );\n"
	"\t\tfloat3 axis = normalize ( cross ( along, toward ) );\n"
	"\t\tfloat3 cast = n - axis * dot ( n, axis );\n"
	"\t\tfloat tall = max ( length ( cast ), 0.0001 );\n"
	"\t\tfloat cos_lean = clamp ( dot ( cast, toward ) / tall, 0.0, 1.0 );\n"
	"\t\tfloat lean = acos ( cos_lean ) * ( dot ( along - toward * dot ( along, toward ), cast ) < 0.0 ? -1.0 : 1.0 );\n"
	"\t\twhole += tall * ( cos_lean + lean * sin ( lean ) );\n"
	"\t\tfor ( int side = 0; side < 2; side++ ) {\n"
	"\t\t\tfloat sign_of = side == 0 ? 1.0 : -1.0;\n"
	"\t\t\tfloat low = cos ( lean + sign_of * 1.57079633 );\n"
	"\t\t\tfloat highest = low;\n"
	"\t\t\tfor ( int i = 0; i < steps; i++ ) {\n"
	"\t\t\t\tfloat share = ( float ( i ) + start + 0.25 ) / float ( steps );\n"
	"\t\t\t\tfloat far = max ( share * share * around, float ( i ) + 1.0 );\n"
	"\t\t\t\tint2 there = int2 ( floor ( float2 ( at ) + 0.5 + float2 ( along.x, -along.y ) * ( far * sign_of ) ) );\n"
	"\t\t\t\tif ( far > around || there.x < 0 || there.y < 0 || there.x >= size.x || there.y >= size.y )\n"
	"\t\t\t\t\tbreak;\n"
	"\t\t\t\tfloat met = load ( crease_deep, there, 0 ).r;\n"
	"\t\t\t\tif ( met <= 0.0 )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat3 gap = crease_place ( there, met ) - here;\n"
	"\t\t\t\tfloat wide = max ( length ( gap ), 0.00001 );\n"
	"\t\t\t\tif ( dot ( gap, n ) <= wide * 0.02 )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat risen = max ( highest, lerp ( low, dot ( gap, toward ) / wide, clamp ( 2.0 - 2.0 * wide / reach, 0.0, 1.0 ) ) );\n"
	"\t\t\t\tif ( lit && risen > highest && dot ( crease_faced ( there ), gap ) < 0.0 )\n"
	"\t\t\t\t\tlight += crease_lit ( here + gap, far ) * ( tall * ( crease_arc ( sign_of * acos ( clamp ( highest, -1.0, 1.0 ) ), lean, cos_lean ) - crease_arc ( sign_of * acos ( clamp ( risen, -1.0, 1.0 ) ), lean, cos_lean ) ) );\n"
	"\t\t\t\thighest = risen;\n"
	"\t\t\t}\n"
	"\t\t\topen += tall * crease_arc ( sign_of * acos ( clamp ( highest, -1.0, 1.0 ) ), lean, cos_lean );\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn float4 ( pow ( lerp ( clamp ( open / max ( whole, 0.0001 ), 0.0, 1.0 ), rayed.x, rayed.y ), crease_knobs.view.w ), light * ( crease_knobs.size.w / max ( whole, 0.0001 ) ) );\n"
	"}\n"
	"\n"
	"pixel float4 crease_trace ( crease_to_pixel from ) {\n"
	"\treturn crease_gather ( int2 ( from.position.xy ), false );\n"
	"}\n"
	"\n"
	"pixel float4 crease_trace_lit ( crease_to_pixel from ) {\n"
	"\treturn crease_gather ( int2 ( from.position.xy ), true );\n"
	"}\n"
	"\n"
	"pixel float4 crease_smooth ( crease_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( crease_knobs.size.xy ) - 1;\n"
	"\tfloat depth = load ( crease_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float4 ( 1.0, 0.0, 0.0, 0.0 );\n"
	"\tfloat3 here = crease_place ( at, depth );\n"
	"\tfloat3 n = crease_faced ( at );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfloat weight = 0.0;\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tint2 near = clamp ( at + int2 ( ( i & 3 ) - 2, ( i >> 2 ) - 2 ), int2 ( 0, 0 ), last );\n"
	"\t\tfloat met = load ( crease_deep, near, 0 ).r;\n"
	"\t\tif ( met <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat share = max ( 1.0 - abs ( dot ( crease_place ( near, met ) - here, n ) ) * 40.0 / crease_knobs.view.z, 0.0 );\n"
	"\t\tsum += load ( crease_rough, near, 0 ) * share;\n"
	"\t\tweight += share;\n"
	"\t}\n"
	"\treturn sum / max ( weight, 0.0001 );\n"
	"}\n"
	"\n"
	"pixel float4 crease_spread ( crease_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( crease_knobs.size.xy ) - 1;\n"
	"\tfloat depth = load ( crease_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float4 ( 1.0, 0.0, 0.0, 0.0 );\n"
	"\tfloat3 here = crease_place ( at, depth );\n"
	"\tfloat3 n = crease_faced ( at );\n"
	"\tint step = clamp ( int ( crease_knobs.size.y / 128.0 ), 1, 8 );\n"
	"\tfloat3 light = float3 ( 0.0 );\n"
	"\tfloat weight = 0.0;\n"
	"\tfor ( int i = 0; i < 25; i++ ) {\n"
	"\t\tint2 near = clamp ( at + int2 ( i % 5 - 2, i / 5 - 2 ) * step, int2 ( 0, 0 ), last );\n"
	"\t\tfloat met = load ( crease_deep, near, 0 ).r;\n"
	"\t\tif ( met <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat share = max ( 1.0 - abs ( dot ( crease_place ( near, met ) - here, n ) ) * 40.0 / crease_knobs.view.z, 0.0 ) * max ( dot ( crease_faced ( near ), n ), 0.0 );\n"
	"\t\tlight += load ( crease_rough, near, 0 ).gba * share;\n"
	"\t\tweight += share;\n"
	"\t}\n"
	"\treturn float4 ( load ( crease_rough, at, 0 ).r, light / max ( weight, 0.0001 ) );\n"
	"}";

bool graphics::creases_begin ( crease_drawer& drawer, gpu::device on ) {

	const char* names [ 5 ] = { "crease_vertex", "crease_trace", "crease_trace_lit", "crease_smooth", "crease_spread" };
	shade::result codes [ 5 ];
	const shade::reflection* stages [ 5 ] = { };
	gpu::shader* shaders [ 5 ] = { &drawer.vertex, &drawer.trace [ 0 ], &drawer.trace [ 1 ], &drawer.smooth, &drawer.spread };
	stock::writer source;
	gpu::sampler_desc filter;
	gpu::pipeline_desc desc;

	drawer = crease_drawer ( );
	drawer.on = on;
	source.add ( facings_source ).add ( creases_shader_source );

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( !shaders_compile ( source.get ( ), names [ i ], codes [ i ], drawer.problem ) )
			return false;

		*shaders [ i ] = shaders_make ( on, codes [ i ] );
		stages [ i ] = &codes [ i ].reflect;

	}

	filter.u = gpu::address::CLAMP;
	filter.v = gpu::address::CLAMP;
	filter.name = "creases";
	drawer.filter = gpu::sampler_make ( on, filter );
	drawer.deep_binding = shaders_binding ( codes [ 1 ].reflect, "crease_deep" );
	drawer.facing_binding = shaders_binding ( codes [ 1 ].reflect, "crease_facing" );
	drawer.rough_binding = shaders_binding ( codes [ 3 ].reflect, "crease_rough" );
	drawer.before_binding = shaders_binding ( codes [ 2 ].reflect, "crease_before" );
	drawer.filter_binding = shaders_binding ( codes [ 2 ].reflect, "crease_filter" );

	if ( !shaders_layouts ( on, stages, 5, drawer.layouts ) || !drawer.vertex.value || !drawer.trace [ 0 ].value || !drawer.trace [ 1 ].value || !drawer.smooth.value || !drawer.spread.value || !drawer.filter.value ) {

		drawer.problem = stock::text ( "the shaders that darken creases could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = sizeof ( crease_knobs );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.color_count = 1;

	for ( int32_t lit = 0; lit < 2; lit++ ) {

		desc.colors [ 0 ] = lit ? gpu::format::RGBA16_FLOAT : gpu::format::R8_UNORM;
		desc.pixel = drawer.trace [ lit ];
		desc.name = lit ? "creases with light" : "creases";
		drawer.trace_pipelines [ lit ] = gpu::pipeline_make ( on, desc );
		desc.pixel = drawer.smooth;
		desc.name = lit ? "smooth creases with light" : "smooth creases";
		drawer.smooth_pipelines [ lit ] = gpu::pipeline_make ( on, desc );

		if ( !drawer.trace_pipelines [ lit ].value || !drawer.smooth_pipelines [ lit ].value )
			drawer.problem = stock::text ( "the pipelines that darken creases could not be made" );

	}

	desc.pixel = drawer.spread;
	desc.name = "spread light of creases";
	drawer.spread_pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.spread_pipeline.value )
		drawer.problem = stock::text ( "the pipelines that darken creases could not be made" );

	return drawer.problem.empty ( );

}

void graphics::creases_end ( crease_drawer& drawer ) {

	for ( int32_t lit = 0; lit < 2; lit++ ) {

		gpu::pipeline_destroy ( drawer.on, drawer.trace_pipelines [ lit ] );
		gpu::pipeline_destroy ( drawer.on, drawer.smooth_pipelines [ lit ] );
		gpu::shader_destroy ( drawer.on, drawer.trace [ lit ] );

	}

	gpu::pipeline_destroy ( drawer.on, drawer.spread_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.smooth );
	gpu::shader_destroy ( drawer.on, drawer.spread );
	gpu::sampler_destroy ( drawer.on, drawer.filter );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = crease_drawer ( );

}

bool graphics::creases_make ( crease_drawer& drawer, int32_t width, int32_t height, bool lit, crease_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "surface facing";
	out.facing = gpu::texture_make ( drawer.on, desc );
	desc.pixels = lit ? gpu::format::RGBA16_FLOAT : gpu::format::R8_UNORM;
	desc.name = "rough creases";
	out.rough = gpu::texture_make ( drawer.on, desc );
	desc.name = "creases";
	out.open = gpu::texture_make ( drawer.on, desc );
	desc.name = "even creases";
	out.even = lit ? gpu::texture_make ( drawer.on, desc ) : gpu::texture ( );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "surface depth";
	out.deep = gpu::texture_make ( drawer.on, desc );
	out.width = width;
	out.height = height;
	out.lit = lit;

	bool fine = out.facing.value && out.rough.value && out.open.value && ( !lit || out.even.value ) && out.deep.value && creases_sets ( drawer, out.facing, out );

	if ( !fine )
		creases_drop ( drawer, out );

	return fine;

}

bool graphics::creases_sets ( crease_drawer& drawer, gpu::texture before, crease_picture& of ) {

	gpu::bind_item items [ 5 ];

	gpu::bind_set_destroy ( drawer.on, of.trace_set );
	gpu::bind_set_destroy ( drawer.on, of.smooth_set );
	gpu::bind_set_destroy ( drawer.on, of.spread_set );
	of.spread_set = gpu::bind_set ( );
	items [ 0 ].slot = drawer.deep_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, of.deep );
	items [ 1 ].slot = drawer.facing_binding;
	items [ 1 ].picture = gpu::texture_view ( drawer.on, of.facing );
	items [ 2 ].slot = drawer.rough_binding;
	items [ 2 ].picture = gpu::texture_view ( drawer.on, of.rayed.value ? of.rayed : of.deep );
	items [ 3 ].slot = drawer.before_binding;
	items [ 3 ].picture = gpu::texture_view ( drawer.on, before );
	items [ 4 ].slot = drawer.filter_binding;
	items [ 4 ].filter = drawer.filter;
	of.trace_set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 5 );
	items [ 2 ].picture = gpu::texture_view ( drawer.on, of.rough );
	of.smooth_set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 5 );
	of.before = before;
	of.bound = of.rayed;

	if ( of.lit ) {

		items [ 2 ].picture = gpu::texture_view ( drawer.on, of.even );
		of.spread_set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 5 );

	}

	return of.trace_set.value && of.smooth_set.value && ( !of.lit || of.spread_set.value );

}
void graphics::creases_drop ( crease_drawer& drawer, crease_picture& which ) {

	gpu::bind_set_destroy ( drawer.on, which.trace_set );
	gpu::bind_set_destroy ( drawer.on, which.smooth_set );
	gpu::bind_set_destroy ( drawer.on, which.spread_set );
	gpu::texture_destroy ( drawer.on, which.facing );
	gpu::texture_destroy ( drawer.on, which.deep );
	gpu::texture_destroy ( drawer.on, which.rough );
	gpu::texture_destroy ( drawer.on, which.even );
	gpu::texture_destroy ( drawer.on, which.open );
	which = crease_picture ( );

}

void graphics::creases_lens ( const float* view_projection, const float* eye, crease_lens& out ) {

	float rows [ 4 ] [ 4 ];

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			rows [ r ] [ c ] = view_projection [ c * 4 + r ];

	const float* from = rows [ 3 ];
	bool flat = from [ 0 ] * from [ 0 ] + from [ 1 ] * from [ 1 ] + from [ 2 ] * from [ 2 ] < 0.000000000001f;
	float turned = flat ? -1.0f : 1.0f;

	if ( flat )
		from = rows [ 2 ];

	float length = stock::sqrt ( from [ 0 ] * from [ 0 ] + from [ 1 ] * from [ 1 ] + from [ 2 ] * from [ 2 ] );
	float* sides [ 2 ] = { out.right, out.up };
	float nearing = 0.0f;
	float started = rows [ 2 ] [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		out.ahead [ i ] = from [ i ] * turned / length;
		nearing += rows [ 2 ] [ i ] * out.ahead [ i ];
		started += rows [ 2 ] [ i ] * eye [ i ];

	}

	out.ahead [ 3 ] = flat ? 1.0f : 0.0f;

	for ( int32_t s = 0; s < 2; s++ ) {

		float middle = 0.0f;
		float wide = 0.0f;

		for ( int32_t i = 0; i < 3; i++ )
			middle += rows [ s ] [ i ] * ( flat ? eye [ i ] : out.ahead [ i ] );

		out.middle [ s ] = flat ? middle + rows [ s ] [ 3 ] : middle;

		for ( int32_t i = 0; i < 3; i++ ) {

			sides [ s ] [ i ] = flat ? rows [ s ] [ i ] : rows [ s ] [ i ] - middle * out.ahead [ i ];
			wide += sides [ s ] [ i ] * sides [ s ] [ i ];

		}

		wide = stock::sqrt ( wide );

		for ( int32_t i = 0; i < 3; i++ )
			sides [ s ] [ i ] /= wide;

		sides [ s ] [ 3 ] = 1.0f / wide;

	}

	out.deep_by [ 0 ] = flat ? 1.0f : 0.0f;
	out.deep_by [ 1 ] = flat ? -started : started;
	out.deep_by [ 2 ] = flat ? 0.0f : 1.0f;
	out.deep_by [ 3 ] = flat ? nearing : -nearing;

}

void graphics::creases_head ( const crease_picture& of, const float* view_projection, const float* eye, float sun_contact, float* out ) {

	crease_lens lens;

	creases_lens ( view_projection, eye, lens );

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = lens.deep_by [ i ];

	out [ 4 ] = static_cast < float > ( of.width );
	out [ 5 ] = static_cast < float > ( of.height );
	out [ 6 ] = sun_contact;
	out [ 7 ] = !of.traced ? 0.0f : of.lit ? 2.0f : 1.0f;

}
bool graphics::creases_surface ( gpu::commands list, crease_drawer& drawer, const crease_picture& into, gpu::texture gloss ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.facing );
	pass.colors [ 1 ].target = gpu::texture_view ( drawer.on, gloss );
	pass.color_count = gloss.value ? 2 : 1;
	pass.depth.target = gpu::texture_view ( drawer.on, into.deep );
	pass.depth.clear.depth = 0.0f;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "surfaces";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
	gpu::scissor_set ( list, 0, 0, into.width, into.height );

	return true;

}

bool graphics::creases_pass ( gpu::commands list, crease_drawer& drawer, const crease_picture& of, const crease_knobs& knobs, gpu::texture into, gpu::pipeline with, gpu::bind_set from, const char* name ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into );
	pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
	pass.color_count = 1;
	pass.width = of.width;
	pass.height = of.height;
	pass.name = name;

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( of.width ), static_cast < float > ( of.height ) );
	gpu::scissor_set ( list, 0, 0, of.width, of.height );

	bool fine = gpu::pipeline_set ( list, with ) && gpu::draw_data ( list, &knobs, sizeof ( crease_knobs ) ) && gpu::bind_set_use ( list, 2, from ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

void graphics::creases_before ( const mirror_picture& before, const double* origin, const float* eye, const crease_lens& lens, crease_knobs& out ) {

	float back [ 16 ];

	mirrors_back ( before, origin, back );

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t row = i == 2 ? 3 : i;

		for ( int32_t c = 0; c < 3; c++ ) {

			float along = back [ c * 4 + row ];

			out.before [ i ] [ 0 ] += along * lens.right [ c ];
			out.before [ i ] [ 1 ] += along * lens.up [ c ];
			out.before [ i ] [ 2 ] -= along * lens.ahead [ c ];
			out.before [ i ] [ 3 ] += along * eye [ c ];

		}

		out.before [ i ] [ 3 ] += back [ 12 + row ];

	}

}

bool graphics::creases_draw ( gpu::commands list, crease_drawer& drawer, crease_picture& of, const float* view_projection, const float* eye, const crease_settings& settings, const mirror_picture* before, const double* origin ) {

	tools::mark_scope marked ( "creases", tools::mark_group::PASS );
	crease_lens lens;
	crease_knobs knobs;

	gpu::texture last = before ? before->light.picture : of.facing;

	if ( ( ( before && of.before.value != last.value ) || of.bound.value != of.rayed.value ) && !creases_sets ( drawer, last, of ) )
		return false;

	creases_lens ( view_projection, eye, lens );
	stock::bytes_copy ( knobs.right, lens.right, 16 );
	stock::bytes_copy ( knobs.up, lens.up, 16 );
	stock::bytes_copy ( knobs.deep_by, lens.deep_by, 16 );
	knobs.view [ 0 ] = lens.middle [ 0 ];
	knobs.view [ 1 ] = lens.middle [ 1 ];
	knobs.view [ 2 ] = settings.reach;
	knobs.view [ 3 ] = settings.strength;
	knobs.size [ 0 ] = static_cast < float > ( of.width );
	knobs.size [ 1 ] = static_cast < float > ( of.height );
	knobs.size [ 2 ] = lens.ahead [ 3 ];
	knobs.size [ 3 ] = settings.bounce;

	if ( before )
		creases_before ( *before, origin, eye, lens, knobs );

	of.traced = creases_pass ( list, drawer, of, knobs, of.rough, drawer.trace_pipelines [ of.lit ], of.trace_set, "creases" ) && creases_pass ( list, drawer, of, knobs, of.lit ? of.even : of.open, drawer.smooth_pipelines [ of.lit ], of.smooth_set, "smooth creases" ) && ( !of.lit || creases_pass ( list, drawer, of, knobs, of.open, drawer.spread_pipeline, of.spread_set, "spread light of creases" ) );

	return of.traced;

}