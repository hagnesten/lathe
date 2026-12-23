#include "graphics/creases/creases.h"
#include "graphics/facings/facings.h"
#include "graphics/shaders/shaders.h"
#include "stock/math/scalar/scalar.h"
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
	"\tfloat4 ahead;\n"
	"\tfloat4 deep_by;\n"
	"\tfloat4 view;\n"
	"\tfloat4 size;\n"
	"}\n"
	"\n"
	"[material] texture2d crease_deep;\n"
	"[material] texture2d crease_facing;\n"
	"[material] texture2d crease_rough;\n"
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
	"\treturn float3 ( across * ( crease_knobs.ahead.w > 0.5 ? 1.0 : away ), -away );\n"
	"}\n"
	"\n"
	"float crease_arc ( float edge, float lean, float cos_lean ) {\n"
	"\treturn ( cos_lean + 2.0 * edge * sin ( lean ) - cos ( 2.0 * edge - lean ) ) * 0.25;\n"
	"}\n"
	"\n"
	"float3 crease_faced ( int2 at ) {\n"
	"\tfloat3 faced = facing_flat ( load ( crease_facing, at, 0 ).xyz );\n"
	"\treturn normalize ( float3 ( dot ( faced, crease_knobs.right.xyz ), dot ( faced, crease_knobs.up.xyz ), -dot ( faced, crease_knobs.ahead.xyz ) ) );\n"
	"}\n"
	"\n"
	"pixel float4 crease_trace ( crease_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 size = int2 ( crease_knobs.size.xy );\n"
	"\tfloat depth = load ( crease_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float4 ( 1.0 );\n"
	"\tfloat3 n = crease_faced ( at );\n"
	"\tfloat3 here = crease_place ( at, depth );\n"
	"\tbool level = crease_knobs.ahead.w > 0.5;\n"
	"\tfloat3 toward = level ? float3 ( 0.0, 0.0, 1.0 ) : normalize ( -here );\n"
	"\tfloat reach = crease_knobs.view.z;\n"
	"\tfloat around = reach * crease_knobs.size.y * 0.5 / ( crease_knobs.up.w * ( level ? 1.0 : -here.z ) );\n"
	"\tif ( around < 1.0 )\n"
	"\t\treturn float4 ( 1.0 );\n"
	"\taround = min ( around, crease_knobs.size.y * 0.5 );\n"
	"\tfloat turn = float ( ( ( ( at.x + at.y ) & 3 ) << 2 ) + ( at.x & 3 ) ) * 0.0625;\n"
	"\tfloat start = float ( ( at.y - at.x ) & 3 ) * 0.25;\n"
	"\tfloat open = 0.0;\n"
	"\tfloat whole = 0.0;\n"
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
	"\t\t\tfor ( int i = 0; i < 8; i++ ) {\n"
	"\t\t\t\tfloat share = ( float ( i ) + start + 0.25 ) * 0.125;\n"
	"\t\t\t\tfloat far = max ( share * share * around, float ( i ) + 1.0 );\n"
	"\t\t\t\tint2 there = int2 ( floor ( float2 ( at ) + 0.5 + float2 ( along.x, -along.y ) * ( far * sign_of ) ) );\n"
	"\t\t\t\tif ( far > around || there.x < 0 || there.y < 0 || there.x >= size.x || there.y >= size.y )\n"
	"\t\t\t\t\tbreak;\n"
	"\t\t\t\tfloat met = load ( crease_deep, there, 0 ).r;\n"
	"\t\t\t\tif ( met <= 0.0 )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat3 gap = crease_place ( there, met ) - here;\n"
	"\t\t\t\tfloat wide = max ( length ( gap ), 0.00001 );\n"
	"\t\t\t\tif ( dot ( gap, n ) > wide * 0.02 )\n"
	"\t\t\t\t\thighest = max ( highest, lerp ( low, dot ( gap, toward ) / wide, clamp ( 2.0 - 2.0 * wide / reach, 0.0, 1.0 ) ) );\n"
	"\t\t\t}\n"
	"\t\t\topen += tall * crease_arc ( sign_of * acos ( clamp ( highest, -1.0, 1.0 ) ), lean, cos_lean );\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn float4 ( pow ( clamp ( open / max ( whole, 0.0001 ), 0.0, 1.0 ), crease_knobs.view.w ) );\n"
	"}\n"
	"\n"
	"pixel float4 crease_smooth ( crease_to_pixel from ) {\n"
	"\tint2 at = int2 ( from.position.xy );\n"
	"\tint2 last = int2 ( crease_knobs.size.xy ) - 1;\n"
	"\tfloat depth = load ( crease_deep, at, 0 ).r;\n"
	"\tif ( depth <= 0.0 )\n"
	"\t\treturn float4 ( 1.0 );\n"
	"\tfloat3 here = crease_place ( at, depth );\n"
	"\tfloat3 n = crease_faced ( at );\n"
	"\tfloat sum = 0.0;\n"
	"\tfloat weight = 0.0;\n"
	"\tfor ( int i = 0; i < 16; i++ ) {\n"
	"\t\tint2 near = clamp ( at + int2 ( ( i & 3 ) - 2, ( i >> 2 ) - 2 ), int2 ( 0, 0 ), last );\n"
	"\t\tfloat met = load ( crease_deep, near, 0 ).r;\n"
	"\t\tif ( met <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat share = max ( 1.0 - abs ( dot ( crease_place ( near, met ) - here, n ) ) * 40.0 / crease_knobs.view.z, 0.0 );\n"
	"\t\tsum += load ( crease_rough, near, 0 ).r * share;\n"
	"\t\tweight += share;\n"
	"\t}\n"
	"\treturn float4 ( sum / max ( weight, 0.0001 ) );\n"
	"}";

bool graphics::creases_begin ( crease_drawer& drawer, gpu::device on ) {

	drawer = crease_drawer ( );
	drawer.on = on;

	shade::result vertex_code;
	shade::result trace_code;
	shade::result smooth_code;

	stock::writer source;

	source.add ( facings_source ).add ( creases_shader_source );

	if ( !shaders_compile ( source.get ( ), "crease_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "crease_trace", trace_code, drawer.problem ) || !shaders_compile ( source.get ( ), "crease_smooth", smooth_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 3 ] = { &vertex_code.reflect, &trace_code.reflect, &smooth_code.reflect };
	gpu::pipeline_desc desc;

	drawer.vertex = shaders_make ( on, vertex_code );
	drawer.trace = shaders_make ( on, trace_code );
	drawer.smooth = shaders_make ( on, smooth_code );
	drawer.deep_binding = shaders_binding ( trace_code.reflect, "crease_deep" );
	drawer.facing_binding = shaders_binding ( trace_code.reflect, "crease_facing" );
	drawer.rough_binding = shaders_binding ( smooth_code.reflect, "crease_rough" );

	if ( !shaders_layouts ( on, stages, 3, drawer.layouts ) || !drawer.vertex.value || !drawer.trace.value || !drawer.smooth.value ) {

		drawer.problem = stock::text ( "the shaders that darken creases could not be made" );

		return false;

	}

	desc.vertex = drawer.vertex;
	desc.pixel = drawer.trace;
	desc.layout_count = 3;

	for ( int32_t i = 0; i < 3; i++ )
		desc.layouts [ i ] = drawer.layouts [ i ];

	desc.draw_data_size = sizeof ( crease_lens );
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::R8_UNORM;
	desc.color_count = 1;
	desc.name = "creases";
	drawer.trace_pipeline = gpu::pipeline_make ( on, desc );
	desc.pixel = drawer.smooth;
	desc.name = "smooth creases";
	drawer.smooth_pipeline = gpu::pipeline_make ( on, desc );

	if ( !drawer.trace_pipeline.value || !drawer.smooth_pipeline.value )
		drawer.problem = stock::text ( "the pipelines that darken creases could not be made" );

	return drawer.trace_pipeline.value && drawer.smooth_pipeline.value;

}

void graphics::creases_end ( crease_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.trace_pipeline );
	gpu::pipeline_destroy ( drawer.on, drawer.smooth_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.vertex );
	gpu::shader_destroy ( drawer.on, drawer.trace );
	gpu::shader_destroy ( drawer.on, drawer.smooth );

	for ( gpu::bind_layout one : drawer.layouts )
		gpu::bind_layout_destroy ( drawer.on, one );

	drawer = crease_drawer ( );

}

bool graphics::creases_make ( crease_drawer& drawer, int32_t width, int32_t height, crease_picture& out ) {

	gpu::texture_desc desc;
	gpu::bind_item items [ 3 ];

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "surface facing";
	out.facing = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::R8_UNORM;
	desc.name = "rough creases";
	out.rough = gpu::texture_make ( drawer.on, desc );
	desc.name = "creases";
	out.open = gpu::texture_make ( drawer.on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "surface depth";
	out.deep = gpu::texture_make ( drawer.on, desc );
	out.width = width;
	out.height = height;

	bool fine = out.facing.value && out.rough.value && out.open.value && out.deep.value;

	if ( fine ) {

		items [ 0 ].slot = drawer.deep_binding;
		items [ 0 ].picture = gpu::texture_view ( drawer.on, out.deep );
		items [ 1 ].slot = drawer.facing_binding;
		items [ 1 ].picture = gpu::texture_view ( drawer.on, out.facing );
		items [ 2 ].slot = drawer.rough_binding;
		items [ 2 ].picture = items [ 1 ].picture;
		out.trace_set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 3 );
		items [ 2 ].picture = gpu::texture_view ( drawer.on, out.rough );
		out.smooth_set = gpu::bind_set_make ( drawer.on, drawer.layouts [ 2 ], items, 3 );
		fine = out.trace_set.value && out.smooth_set.value;

	}

	if ( !fine )
		creases_drop ( drawer, out );

	return fine;

}

void graphics::creases_drop ( crease_drawer& drawer, crease_picture& which ) {

	gpu::bind_set_destroy ( drawer.on, which.trace_set );
	gpu::bind_set_destroy ( drawer.on, which.smooth_set );
	gpu::texture_destroy ( drawer.on, which.facing );
	gpu::texture_destroy ( drawer.on, which.deep );
	gpu::texture_destroy ( drawer.on, which.rough );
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
	out [ 7 ] = of.traced ? 1.0f : 0.0f;

}
bool graphics::creases_surface ( gpu::commands list, crease_drawer& drawer, const crease_picture& into ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, into.facing );
	pass.color_count = 1;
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

bool graphics::creases_pass ( gpu::commands list, crease_drawer& drawer, const crease_picture& of, const crease_lens& lens, bool smoothing ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, smoothing ? of.open : of.rough );
	pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
	pass.color_count = 1;
	pass.width = of.width;
	pass.height = of.height;
	pass.name = smoothing ? "smooth creases" : "creases";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( of.width ), static_cast < float > ( of.height ) );
	gpu::scissor_set ( list, 0, 0, of.width, of.height );

	bool fine = gpu::pipeline_set ( list, smoothing ? drawer.smooth_pipeline : drawer.trace_pipeline ) && gpu::draw_data ( list, &lens, sizeof ( crease_lens ) ) && gpu::bind_set_use ( list, 2, smoothing ? of.smooth_set : of.trace_set ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::creases_draw ( gpu::commands list, crease_drawer& drawer, crease_picture& of, const float* view_projection, const float* eye, const crease_settings& settings ) {

	tools::mark_scope marked ( "creases", tools::mark_group::PASS );
	crease_lens lens;

	creases_lens ( view_projection, eye, lens );
	lens.reach = settings.reach;
	lens.strength = settings.strength;
	lens.size [ 0 ] = static_cast < float > ( of.width );
	lens.size [ 1 ] = static_cast < float > ( of.height );
	of.traced = creases_pass ( list, drawer, of, lens, false ) && creases_pass ( list, drawer, of, lens, true );

	return of.traced;

}