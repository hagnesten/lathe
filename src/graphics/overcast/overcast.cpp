#include "graphics/overcast/overcast.h"
#include "graphics/canvas/canvas.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/skies/skies.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::overcast_source =
	"pixel float4 overcast_even_pixel ( sky_to_pixel from ) {\n"
	"\tfloat3 toward = air_toward ( float2 ( from.at.x, -from.at.y ) * 0.5 + 0.5 );\n"
	"\tfloat4 sum = float4 ( 0.0 );\n"
	"\tfor ( int y = 0; y < 8; y++ ) {\n"
	"\t\tfloat wide = sin ( ( float ( y ) + 0.5 ) * 0.39269908 );\n"
	"\t\tfor ( int x = 0; x < 16; x++ ) {\n"
	"\t\t\tfloat2 at = float2 ( float ( x ) + 0.5, float ( y ) + 0.5 ) / float2 ( 16.0, 8.0 );\n"
	"\t\t\tfloat share = max ( dot ( air_toward ( at ), toward ), 0.0 ) * wide;\n"
	"\t\t\tsum += float4 ( sample_level ( sky_panorama, sky_panorama_filter, at, sky_camera.across.x ).rgb, 1.0 ) * share;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn sum / sum.a;\n"
	"}\n";

bool graphics::overcast_begin ( overcast_sky& sky, gpu::device on ) {

	const char* entries [ OVERCAST_BRUSHES ] = { "air_smaller_pixel", "air_rough_pixel", "overcast_even_pixel" };
	stock::writer source;
	shade::result vertex;
	gpu::sampler_desc filter;

	sky = overcast_sky ( );
	sky.on = on;
	source.add ( skies_head_source ).add ( air_source ).add ( overcast_source );

	if ( !shaders_compile ( source.get ( ), "sky_vertex", vertex, sky.problem ) )
		return false;

	filter.v = gpu::address::CLAMP;
	filter.name = "sky with clouds";
	sky.vertex = shaders_make ( on, vertex );
	sky.filter = gpu::sampler_make ( on, filter );

	bool fine = sky.vertex.value && sky.filter.value;

	for ( int32_t i = 0; fine && i < OVERCAST_BRUSHES; i++ )
		fine = air_brush_make ( on, sky.vertex, vertex, source.get ( ), entries [ i ], sky.brushes [ i ], sky.problem );

	fine = fine && overcast_pictures_make ( sky );

	if ( !fine && sky.problem.empty ( ) )
		sky.problem = stock::text ( "the pictures or shaders of the sky with clouds could not be made" );

	return fine;

}

bool graphics::overcast_pictures_make ( overcast_sky& sky ) {

	gpu::texture_desc desc;

	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COLOR_TARGET;
	desc.width = OVERCAST_WIDE;
	desc.height = OVERCAST_WIDE / 2;
	desc.mips = OVERCAST_MIPS;
	desc.name = "sky with clouds";
	sky.panorama = gpu::texture_make ( sky.on, desc );
	desc.width = AIR_ROUGH_WIDE;
	desc.height = AIR_ROUGH_WIDE / 2;
	desc.mips = AIR_ROUGH_LEVELS;
	desc.name = "rough sky with clouds";
	sky.rough = gpu::texture_make ( sky.on, desc );
	desc.width = OVERCAST_EVEN_WIDE;
	desc.height = OVERCAST_EVEN_WIDE / 2;
	desc.mips = 1;
	desc.name = "light of the sky with clouds";
	sky.even = gpu::texture_make ( sky.on, desc );

	if ( !sky.panorama.value || !sky.rough.value || !sky.even.value )
		return false;

	for ( int32_t i = 0; i < OVERCAST_MIPS + AIR_ROUGH_LEVELS; i++ ) {

		bool spread = i >= OVERCAST_MIPS;
		gpu::view_desc level;
		gpu::view& made = spread ? sky.roughs [ i - OVERCAST_MIPS ] : sky.levels [ i ];

		level.of = spread ? sky.rough : sky.panorama;
		level.first_mip = spread ? i - OVERCAST_MIPS : i;
		level.mips = 1;
		made = gpu::view_make ( sky.on, level );

		if ( !made.value )
			return false;

	}

	for ( int32_t i = 0; i < OVERCAST_SOURCES; i++ ) {

		bool smaller = i < OVERCAST_MIPS - 1;
		const air_brush& brush = sky.brushes [ smaller ? 0 : i - OVERCAST_MIPS + 2 ];
		gpu::bind_item items [ 2 ];

		items [ 0 ].slot = brush.picture;
		items [ 0 ].picture = smaller ? sky.levels [ i ] : gpu::texture_view ( sky.on, sky.panorama );
		items [ 1 ].slot = brush.filter;
		items [ 1 ].filter = sky.filter;
		sky.sources [ i ] = gpu::bind_set_make ( sky.on, brush.layouts [ 1 ], items, 2 );

		if ( !sky.sources [ i ].value )
			return false;

	}

	return true;

}

void graphics::overcast_end ( overcast_sky& sky ) {

	for ( gpu::bind_set one : sky.sources )
		gpu::bind_set_destroy ( sky.on, one );

	for ( gpu::view one : sky.levels )
		gpu::view_destroy ( sky.on, one );

	for ( gpu::view one : sky.roughs )
		gpu::view_destroy ( sky.on, one );

	gpu::texture_destroy ( sky.on, sky.panorama );
	gpu::texture_destroy ( sky.on, sky.rough );
	gpu::texture_destroy ( sky.on, sky.even );

	for ( const air_brush& brush : sky.brushes )
		air_brush_end ( sky.on, brush );

	gpu::shader_destroy ( sky.on, sky.vertex );
	gpu::sampler_destroy ( sky.on, sky.filter );
	sky = overcast_sky ( );

}

bool graphics::overcast_wanted ( const scene_view& view ) {

	return clouds_wanted ( view ) && view.clouds.mirrored && view.light.sky;

}

void graphics::overcast_read ( const mesh_drawer& meshes, const scene_view& view, overcast_look& out ) {

	const mesh_light& light = view.light;
	stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );

	out = overcast_look ( );
	out.clouds = view.clouds;
	out.picture = light.sky_picture;
	out.air = light.air.on ? meshes.air.paints : -1;

	for ( int32_t i = 0; i < 3; i++ ) {

		out.toward [ i ] = ( &toward.x ) [ i ];
		out.colors [ i ] = light.sun_color [ i ];
		out.colors [ 3 + i ] = light.sky_top [ i ];
		out.colors [ 6 + i ] = light.sky_horizon [ i ];
		out.colors [ 9 + i ] = light.sky_ground [ i ];

	}

	out.colors [ 12 ] = light.sky_intensity;
	out.colors [ 13 ] = light.sky_light;
	out.colors [ 14 ] = light.sky_turn;

}

bool graphics::overcast_changed ( const overcast_look& a, const overcast_look& b ) {

	const cloud_layer& one = a.clouds;
	const cloud_layer& two = b.clouds;
	bool changed = !( a.picture == b.picture ) || a.air != b.air || one.on != two.on || one.cover != two.cover || one.uneven != two.uneven || one.density != two.density || one.ragged != two.ragged || one.thick != two.thick || one.size != two.size || one.reach != two.reach || one.steps != two.steps;
	float away = one.low > 0.0f ? one.low : -one.low - one.thick;
	float most = stock::max ( away, one.thick * OVERCAST_NEAREST ) * OVERCAST_MOVED;

	changed = changed || stock::abs ( one.low - two.low ) > most;

	for ( int32_t i = 0; i < 2; i++ )
		changed = changed || stock::abs ( one.place [ i ] - two.place [ i ] ) * one.size * CLOUDS_TILE > most;

	for ( int32_t i = 0; i < 3; i++ )
		changed = changed || one.color [ i ] != two.color [ i ] || stock::abs ( a.toward [ i ] - b.toward [ i ] ) > OVERCAST_MOVED;

	for ( int32_t i = 0; i < OVERCAST_COLORS; i++ )
		changed = changed || stock::abs ( a.colors [ i ] - b.colors [ i ] ) > stock::abs ( a.colors [ i ] ) * 0.01f;

	return changed;

}

bool graphics::overcast_spread ( overcast_sky& sky, gpu::commands list ) {

	float knobs [ AIR_KNOBS ] = { };
	bool fine = true;

	for ( int32_t i = 1; fine && i < OVERCAST_MIPS; i++ )
		fine = air_brush_draw ( sky.brushes [ 0 ], list, sky.levels [ i ], OVERCAST_WIDE >> i, sky.sources [ i - 1 ], knobs );

	for ( int32_t i = 0; fine && i < AIR_ROUGH_LEVELS; i++ ) {

		air_rough_knobs ( i, OVERCAST_WIDE, knobs );
		fine = air_brush_draw ( sky.brushes [ 1 ], list, sky.roughs [ i ], AIR_ROUGH_WIDE >> i, sky.sources [ OVERCAST_MIPS - 1 ], knobs );

	}

	knobs [ 0 ] = static_cast < float > ( OVERCAST_EVEN_LEVEL );

	return fine && air_brush_draw ( sky.brushes [ 2 ], list, gpu::texture_view ( sky.on, sky.even ), OVERCAST_EVEN_WIDE, sky.sources [ OVERCAST_MIPS ], knobs );

}

bool graphics::overcast_paint ( overcast_sky& sky, cloud_drawer& clouds, mesh_drawer& meshes, gpu::commands list, scene_view& view ) {

	overcast_look look;

	if ( !gpu::device_valid ( sky.on ) && !overcast_begin ( sky, meshes.on ) )
		return false;

	overcast_read ( meshes, view, look );

	if ( !overcast_changed ( look, sky.shown ) )
		return true;

	tools::mark_scope marked ( "sky with clouds", tools::mark_group::PASS );
	fog_state fog = view.light.fog;

	view.light.fog = fog_state ( );

	bool fine = clouds_round ( clouds, meshes, list, view, sky.levels [ 0 ], OVERCAST_WIDE ) && overcast_spread ( sky, list );

	view.light.fog = fog;

	if ( !fine )
		return false;

	sky.shown = look;
	sky.paints++;

	return true;

}