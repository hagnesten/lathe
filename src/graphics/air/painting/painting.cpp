#include "graphics/air/painting/painting.h"
#include "graphics/shaders/shaders.h"
#include "graphics/skies/skies.h"
#include "gpu/drawing/drawing.h"
#include "image/picture/picture.h"
#include "tools/profiler/marks/marks.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::air_source =
	"struct air_mix {\n"
	"\tfloat3 blue;\n"
	"\tfloat haze;\n"
	"\tfloat3 lost;\n"
	"}\n"
	"\n"
	"air_mix air_mixed ( float height ) {\n"
	"\tair_mix out;\n"
	"\tfloat haze = sky_camera.ground.y * exp ( -height / 1.2 );\n"
	"\tout.blue = float3 ( 0.005802, 0.013558, 0.0331 ) * ( sky_camera.ground.x * exp ( -height / 8.0 ) );\n"
	"\tout.haze = 0.003996 * haze;\n"
	"\tout.lost = out.blue + float3 ( 0.008396 * haze ) + float3 ( 0.00065, 0.001881, 0.000085 ) * ( sky_camera.ground.z * max ( 1.0 - abs ( height - 25.0 ) / 15.0, 0.0 ) );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 air_read ( float2 at ) {\n"
	"\treturn sample_level ( sky_panorama, sky_panorama_filter, at / float2 ( 128.0, 56.0 ), 0 ).rgb;\n"
	"}\n"
	"\n"
	"float3 air_sunlight ( float height, float rise ) {\n"
	"\tfloat whole = sqrt ( 100.0 * 12820.0 );\n"
	"\tfloat side = sqrt ( height * ( 12720.0 + height ) );\n"
	"\tfloat from = 6360.0 + height;\n"
	"\tfloat left = ( 100.0 - height ) * ( 12820.0 + height );\n"
	"\tfloat root = sqrt ( from * from * rise * rise + left );\n"
	"\tfloat length = rise > 0.0 ? left / ( root + from * rise ) : root - from * rise;\n"
	"\tfloat least = 100.0 - height;\n"
	"\tfloat2 at = clamp ( float2 ( ( length - least ) / ( side + whole - least ), side / whole ), float2 ( 0.0 ), float2 ( 1.0 ) );\n"
	"\treturn air_read ( at * float2 ( 127.0, 31.0 ) + 0.5 ) * smoothstep ( -0.0047, 0.0047, rise + side / from );\n"
	"}\n"
	"\n"
	"float3 air_many ( float height, float rise ) {\n"
	"\treturn air_read ( float2 ( clamp ( rise * 0.5 + 0.5, 0.0, 1.0 ), sqrt ( height * 0.01 ) ) * 23.0 + float2 ( 0.5, 32.5 ) );\n"
	"}\n"
	"\n"
	"float4 air_light ( float3 look ) {\n"
	"\tfloat height = sky_camera.horizon.w;\n"
	"\tfloat3 sun = sky_camera.sun.xyz;\n"
	"\tfloat from = 6360.0 + height;\n"
	"\tfloat facing = dot ( look, sun );\n"
	"\tfloat around = 1.0 + facing * facing;\n"
	"\tfloat bottom = 1.64 - 1.6 * facing;\n"
	"\tfloat blue = 0.0596831 * around;\n"
	"\tfloat haze = 0.0162772 * around / ( bottom * sqrt ( bottom ) );\n"
	"\tfloat below = height * ( 12720.0 + height );\n"
	"\tfloat down = from * from * look.y * look.y - below;\n"
	"\tbool ground = look.y < 0.0 && down >= 0.0;\n"
	"\tfloat left = ( 100.0 - height ) * ( 12820.0 + height );\n"
	"\tfloat root = sqrt ( from * from * look.y * look.y + left );\n"
	"\tfloat length = ground ? below / ( sqrt ( max ( down, 0.0 ) ) - from * look.y ) : look.y > 0.0 ? left / ( root + from * look.y ) : root - from * look.y;\n"
	"\tfloat3 light = float3 ( 0.0 );\n"
	"\tfloat3 view = float3 ( 1.0 );\n"
	"\tfor ( int i = 0; i < 32; i++ ) {\n"
	"\t\tfloat start = float ( i ) / 32.0;\n"
	"\t\tfloat end = float ( i + 1 ) / 32.0;\n"
	"\t\tfloat along = ( start * start + end * end ) * 0.5 * length;\n"
	"\t\tfloat more = along * along + 2.0 * from * along * look.y;\n"
	"\t\tfloat high = max ( height + more / ( sqrt ( from * from + more ) + from ), 0.0 );\n"
	"\t\tair_mix mixed = air_mixed ( high );\n"
	"\t\tfloat3 faded = exp ( mixed.lost * ( ( start * start - end * end ) * length ) );\n"
	"\t\tfloat rise = ( from * sun.y + along * facing ) / ( 6360.0 + high );\n"
	"\t\tfloat3 once = air_sunlight ( high, rise ) * ( mixed.blue * blue + mixed.haze * haze );\n"
	"\t\tlight += view * ( 1.0 - faded ) / max ( mixed.lost, float3 ( 0.000000001 ) ) * ( once + air_many ( high, rise ) * ( mixed.blue + mixed.haze ) );\n"
	"\t\tview *= faded;\n"
	"\t}\n"
	"\tif ( ground ) {\n"
	"\t\tfloat rise = ( from * sun.y + length * facing ) / 6360.0;\n"
	"\t\tlight += view * sky_camera.horizon.rgb * ( air_sunlight ( 0.0, rise ) * ( max ( rise, 0.0 ) * 0.31830989 ) + air_many ( 0.0, rise ) );\n"
	"\t}\n"
	"\treturn float4 ( light * sky_camera.top.rgb, ground ? 0.0 : 1.0 );\n"
	"}\n"
	"\n"
	"float3 air_toward ( float2 uv ) {\n"
	"\tfloat around = ( uv.x - 0.5 ) * 6.2831853;\n"
	"\tfloat down = uv.y * 3.14159265;\n"
	"\treturn float3 ( sin ( down ) * sin ( around ), cos ( down ), -sin ( down ) * cos ( around ) );\n"
	"}\n"
	"\n"
	"pixel float4 air_whole_pixel ( sky_to_pixel from ) {\n"
	"\treturn float4 ( air_light ( air_toward ( float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5 ) ).rgb, 1 );\n"
	"}\n"
	"\n"
	"pixel float4 air_smaller_pixel ( sky_to_pixel from ) {\n"
	"\treturn sample_level ( sky_panorama, sky_panorama_filter, float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5, 0 );\n"
	"}\n"
	"\n"
	"pixel float4 air_rough_pixel ( sky_to_pixel from ) {\n"
	"\tfloat3 toward = air_toward ( float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5 );\n"
	"\tfloat3 across = normalize ( float3 ( -toward.z, 0.0, toward.x ) );\n"
	"\tfloat3 up = cross ( toward, across );\n"
	"\tfloat spread = sky_camera.across.x;\n"
	"\tfloat square = spread * spread;\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int i = 0; i < 32; i++ ) {\n"
	"\t\tfloat share = ( float ( i ) + 0.5 ) / 32.0;\n"
	"\t\tfloat turn = float ( reverse_bits ( uint ( i ) ) >> 8u ) / 16777216.0 * 6.2831853;\n"
	"\t\tfloat rise = sqrt ( ( 1.0 - share ) / ( 1.0 + ( square - 1.0 ) * share ) );\n"
	"\t\tfloat out = sqrt ( max ( 1.0 - rise * rise, 0.0 ) );\n"
	"\t\tfloat light = 2.0 * rise * rise - 1.0;\n"
	"\t\tif ( light <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\tfloat3 way = across * ( 2.0 * out * cos ( turn ) * rise ) + up * ( 2.0 * out * sin ( turn ) * rise ) + toward * light;\n"
	"\t\tfloat bottom = rise * rise * ( square - 1.0 ) + 1.0;\n"
	"\t\tfloat covered = 12.5663706 * bottom * bottom / ( square * 32.0 );\n"
	"\t\tfloat level = clamp ( log2 ( covered * sky_camera.across.y ) * 0.5 + 1.0, 0.0, 7.0 );\n"
	"\t\tfloat2 at = float2 ( atan2 ( way.x, -way.z ) * 0.15915494 + 0.5, acos ( clamp ( way.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"\t\tsum += float4 ( sample_level ( sky_panorama, sky_panorama_filter, at, level ).rgb, 1.0 ) * light;\n"
	"\t}\n"
	"\treturn sum / sum.a;\n"
	"}\n"
	"\n";

bool graphics::air_brush_make ( gpu::device on, gpu::shader corners, const shade::result& vertex, const char* source, const char* entry, air_brush& out, stock::text& problem ) {

	shade::result pixel;

	if ( !shaders_compile ( source, entry, pixel, problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex.reflect, &pixel.reflect };
	gpu::pipeline_desc desc;

	out.pixel = shaders_make ( on, pixel );
	out.picture = shaders_binding ( pixel.reflect, "sky_panorama" );
	out.filter = shaders_binding ( pixel.reflect, "sky_panorama_filter" );

	if ( !out.pixel.value || !shaders_layouts ( on, stages, 2, out.layouts ) )
		return false;

	desc.vertex = corners;
	desc.pixel = out.pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = out.layouts [ 0 ];
	desc.layouts [ 1 ] = out.layouts [ 1 ];
	desc.draw_data_size = AIR_KNOBS * 4;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = gpu::format::RGBA16_FLOAT;
	desc.color_count = 1;
	desc.name = "panorama";
	out.pipeline = gpu::pipeline_make ( on, desc );

	return out.pipeline.value != 0;

}

void graphics::air_brush_end ( gpu::device on, const air_brush& which ) {

	gpu::pipeline_destroy ( on, which.pipeline );
	gpu::shader_destroy ( on, which.pixel );

	for ( gpu::bind_layout one : which.layouts )
		gpu::bind_layout_destroy ( on, one );

}

bool graphics::air_begin ( air_painter& painter, gpu::device on ) {

	const char* entries [ AIR_BRUSHES ] = { "air_whole_pixel", "air_smaller_pixel", "air_rough_pixel" };
	stock::writer source;
	shade::result vertex;
	gpu::sampler_desc filter;

	painter = air_painter ( );
	painter.on = on;
	source.add ( skies_head_source ).add ( air_source );

	if ( !shaders_compile ( source.get ( ), "sky_vertex", vertex, painter.problem ) )
		return false;

	filter.v = gpu::address::CLAMP;
	filter.name = "air";
	painter.vertex = shaders_make ( on, vertex );
	painter.filter = gpu::sampler_make ( on, filter );

	bool fine = painter.vertex.value && painter.filter.value;

	for ( int32_t i = 0; fine && i < AIR_BRUSHES; i++ )
		fine = air_brush_make ( on, painter.vertex, vertex, source.get ( ), entries [ i ], painter.brushes [ i ], painter.problem );

	fine = fine && air_pictures_make ( painter );

	if ( !fine && painter.problem.empty ( ) )
		painter.problem = stock::text ( "the pictures or shaders of the air could not be made" );

	return fine;

}

bool graphics::air_pictures_make ( air_painter& painter ) {

	gpu::texture_desc desc;

	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.width = AIR_WIDE;
	desc.height = AIR_ROWS;
	desc.name = "air tables";
	painter.atlas = gpu::texture_make ( painter.on, desc );
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.width = AIR_PANORAMA_WIDE;
	desc.height = AIR_PANORAMA_WIDE / 2;
	desc.mips = AIR_PANORAMA_MIPS;
	desc.name = "sky of air";
	painter.panorama = gpu::texture_make ( painter.on, desc );
	desc.width = AIR_ROUGH_WIDE;
	desc.height = AIR_ROUGH_WIDE / 2;
	desc.mips = AIR_ROUGH_LEVELS;
	desc.name = "rough sky of air";
	painter.rough = gpu::texture_make ( painter.on, desc );

	if ( !painter.atlas.value || !painter.panorama.value || !painter.rough.value )
		return false;

	for ( int32_t i = 0; i < AIR_PANORAMA_MIPS + AIR_ROUGH_LEVELS; i++ ) {

		bool spread = i >= AIR_PANORAMA_MIPS;
		gpu::view_desc level;
		gpu::view& made = spread ? painter.roughs [ i - AIR_PANORAMA_MIPS ] : painter.levels [ i ];

		level.of = spread ? painter.rough : painter.panorama;
		level.first_mip = spread ? i - AIR_PANORAMA_MIPS : i;
		level.mips = 1;
		made = gpu::view_make ( painter.on, level );

		if ( !made.value )
			return false;

	}

	for ( int32_t i = 0; i <= AIR_PANORAMA_MIPS; i++ ) {

		const air_brush& brush = painter.brushes [ i == 0 ? 0 : i < AIR_PANORAMA_MIPS ? 1 : 2 ];
		gpu::bind_item items [ 2 ];

		items [ 0 ].slot = brush.picture;
		items [ 0 ].picture = i == 0 ? gpu::texture_view ( painter.on, painter.atlas ) : i < AIR_PANORAMA_MIPS ? painter.levels [ i - 1 ] : gpu::texture_view ( painter.on, painter.panorama );
		items [ 1 ].slot = brush.filter;
		items [ 1 ].filter = painter.filter;
		painter.sources [ i ] = gpu::bind_set_make ( painter.on, brush.layouts [ 1 ], items, 2 );

		if ( !painter.sources [ i ].value )
			return false;

	}

	return true;

}

void graphics::air_end ( air_painter& painter ) {

	for ( gpu::bind_set one : painter.sources )
		gpu::bind_set_destroy ( painter.on, one );

	for ( gpu::view one : painter.levels )
		gpu::view_destroy ( painter.on, one );

	for ( gpu::view one : painter.roughs )
		gpu::view_destroy ( painter.on, one );

	gpu::texture_destroy ( painter.on, painter.atlas );
	gpu::texture_destroy ( painter.on, painter.panorama );
	gpu::texture_destroy ( painter.on, painter.rough );

	for ( const air_brush& brush : painter.brushes )
		air_brush_end ( painter.on, brush );

	gpu::shader_destroy ( painter.on, painter.vertex );
	gpu::sampler_destroy ( painter.on, painter.filter );
	painter = air_painter ( );

}

void graphics::air_knobs ( const air_look& look, const float* sun, float* out ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ 12 + i ] = sun [ i ];
		out [ 20 + i ] = look.sun [ i ] * stock::pi_float;
		out [ 24 + i ] = look.of.ground [ i ];

	}

	out [ 23 ] = 1.0f;
	out [ 27 ] = look.height;
	out [ 28 ] = look.of.blue;
	out [ 29 ] = look.of.haze;
	out [ 30 ] = look.of.ozone;

}

bool graphics::air_changed ( const air_painter& painter, const air_look& look, const float* sun ) {

	const air_look& shown = painter.shown;
	bool moved = !shown.on || !stock::bytes_equal ( &look.of, &shown.of, sizeof ( air_settings ) ) || stock::abs ( look.height - shown.height ) > ( shown.height + 0.1f ) * 0.02f;

	for ( int32_t i = 0; i < 3; i++ )
		moved = moved || stock::abs ( sun [ i ] - painter.sun [ i ] ) > 0.0005f || stock::abs ( look.sun [ i ] - shown.sun [ i ] ) > shown.sun [ i ] * 0.01f;

	return moved;

}

void graphics::air_lit_make ( const air_tables& from, const air_look& look, const float* sun, float* out ) {

	image::picture whole;
	stock::vector3 toward = { sun [ 0 ], sun [ 1 ], sun [ 2 ] };

	if ( !whole.create ( AIR_LIT_WIDE, AIR_LIT_WIDE / 2, image::layout::RGBA32F ) )
		return;

	for ( int32_t y = 0; y < whole.height; y++ ) {

		float down = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( whole.height ) * stock::pi_float;

		for ( int32_t x = 0; x < whole.width; x++ ) {

			float around = ( ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( whole.width ) - 0.5f ) * 2.0f * stock::pi_float;
			stock::vector3 light = air_light ( from, look.height, { stock::sin ( down ) * stock::sin ( around ), stock::cos ( down ), -stock::sin ( down ) * stock::cos ( around ) }, toward ) * stock::pi_float;
			const float color [ 4 ] = { light.x * look.sun [ 0 ], light.y * look.sun [ 1 ], light.z * look.sun [ 2 ], 1.0f };

			stock::bytes_copy ( whole.row ( y ) + x * 16, color, 16 );

		}

	}

	skies_harmonics ( whole, out );

}

void graphics::air_rough_knobs ( int32_t level, int32_t wide, float* out ) {

	float rough = stock::exp2 ( static_cast < float > ( level - AIR_ROUGH_LEVELS + 1 ) * 0.5f );

	out [ 0 ] = rough * rough;
	out [ 1 ] = static_cast < float > ( wide * wide / 2 ) / ( 4.0f * stock::pi_float );

}

bool graphics::air_brush_draw ( const air_brush& brush, gpu::commands list, gpu::view into, int32_t width, gpu::bind_set source, const float* knobs ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = into;
	pass.colors [ 0 ].load = gpu::load_choice::DISCARD;
	pass.color_count = 1;
	pass.width = width;
	pass.height = width / 2;
	pass.name = "panorama";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( width ), static_cast < float > ( width / 2 ) );
	gpu::scissor_set ( list, 0, 0, width, width / 2 );

	bool fine = gpu::pipeline_set ( list, brush.pipeline ) && gpu::draw_data ( list, knobs, AIR_KNOBS * 4 ) && gpu::bind_set_use ( list, 1, source ) && gpu::draw ( list, 3 );

	gpu::pass_end ( list );

	return fine;

}

bool graphics::air_paint ( air_painter& painter, gpu::commands list, const air_look& look, const float* sun ) {

	if ( !air_changed ( painter, look, sun ) )
		return true;

	tools::mark_scope marked ( "air", tools::mark_group::PASS );
	float knobs [ AIR_KNOBS ] = { };

	if ( !painter.shown.on || !stock::bytes_equal ( &look.of, &painter.shown.of, sizeof ( air_settings ) ) ) {

		stock::list < uint16_t > halves;

		air_tables_make ( look.of, painter.tables );
		halves.reserve ( painter.tables.cells.count ( ) );

		for ( float one : painter.tables.cells )
			halves.push ( stock::half_from_float ( one ) );

		if ( !gpu::upload_to_texture ( list, painter.atlas, 0, 0, halves.data ( ), AIR_WIDE * 8 ) )
			return false;

	}

	air_knobs ( look, sun, knobs );

	bool fine = air_brush_draw ( painter.brushes [ 0 ], list, painter.levels [ 0 ], AIR_PANORAMA_WIDE, painter.sources [ 0 ], knobs );

	for ( int32_t i = 1; fine && i < AIR_PANORAMA_MIPS; i++ )
		fine = air_brush_draw ( painter.brushes [ 1 ], list, painter.levels [ i ], AIR_PANORAMA_WIDE >> i, painter.sources [ i ], knobs );

	for ( int32_t i = 0; fine && i < AIR_ROUGH_LEVELS; i++ ) {

		air_rough_knobs ( i, AIR_PANORAMA_WIDE, knobs );
		fine = air_brush_draw ( painter.brushes [ 2 ], list, painter.roughs [ i ], AIR_ROUGH_WIDE >> i, painter.sources [ AIR_PANORAMA_MIPS ], knobs );

	}

	if ( !fine )
		return false;

	air_lit_make ( painter.tables, look, sun, painter.lit );
	painter.shown = look;
	stock::bytes_copy ( painter.sun, sun, 12 );
	painter.paints++;

	return true;

}