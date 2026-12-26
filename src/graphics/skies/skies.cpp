#include "graphics/skies/skies.h"
#include "graphics/reflections/reflections.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "image/decoding/decoding.h"
#include "content/packs/mounting/mounting.h"
#include "stock/math/half/half.h"
#include "stock/strings/writer/writer.h"
#include "image/convert/convert.h"
#include "image/resize/resize.h"

constinit const char* const graphics::skies_head_source =
	"[pass] texture2d sky_panorama;\n"
	"[pass] sampler sky_panorama_filter;\n"
	"\n"
	"[draw] uniform sky_camera {\n"
	"\tfloat4 across;\n"
	"\tfloat4 upward;\n"
	"\tfloat4 ahead;\n"
	"\tfloat4 sun;\n"
	"\tfloat4 sun_color;\n"
	"\tfloat4 top;\n"
	"\tfloat4 horizon;\n"
	"\tfloat4 ground;\n"
	"}\n"
	"\n"
	"struct sky_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat2 at;\n"
	"}\n"
	"\n"
	"vertex sky_to_pixel sky_vertex ( uint corner : vertex_index ) {\n"
	"\tsky_to_pixel out;\n"
	"\tfloat2 at = float2 ( float ( ( corner << 1u ) & 2u ), float ( corner & 2u ) ) * 2.0 - 1.0;\n"
	"\tout.position = float4 ( at.x, at.y, 0, 1 );\n"
	"\tout.at = at;\n"
	"\treturn out;\n"
	"}\n"
	"\n";

constinit const char* const graphics::skies_source =
	"pixel float4 sky_pixel ( sky_to_pixel from ) {\n"
	"\tfloat3 look = normalize ( sky_camera.across.xyz * from.at.x + sky_camera.upward.xyz * from.at.y + sky_camera.ahead.xyz );\n"
	"\tfloat facing = dot ( look, sky_camera.sun.xyz );\n"
	"\tfloat edge = sky_camera.sun.w;\n"
	"\tfloat disc = smoothstep ( edge - ( 1.0 - edge ) * 0.15, edge, facing ) * sky_camera.sun_color.w;\n"
	"\tif ( sky_camera.top.w > 0 ) {\n"
	"\t\tfloat4 light = air_light ( look );\n"
	"\t\treturn float4 ( light.rgb + sky_camera.sun_color.rgb * ( disc * light.a ), 1 );\n"
	"\t}\n"
	"\tfloat3 c = look.y >= 0 ? lerp ( sky_camera.horizon.rgb, sky_camera.top.rgb, sqrt ( look.y ) ) : lerp ( sky_camera.horizon.rgb, sky_camera.ground.rgb, sqrt ( -look.y ) );\n"
	"\tif ( sky_camera.ahead.w > 0 ) {\n"
	"\t\tfloat3 p = float3 ( look.x * sky_camera.across.w - look.z * sky_camera.upward.w, look.y, look.x * sky_camera.upward.w + look.z * sky_camera.across.w );\n"
	"\t\tfloat2 at = float2 ( atan2 ( p.x, -p.z ) * 0.15915494 + 0.5, acos ( clamp ( p.y, -1.0, 1.0 ) ) * 0.31830989 );\n"
	"\t\tc = sample_level ( sky_panorama, sky_panorama_filter, at, 0 ).rgb * sky_camera.ahead.w;\n"
	"\t}\n"
	"\tc += sky_camera.sun_color.rgb * ( disc + pow ( max ( facing, 0.0 ), 800.0 ) * 0.5 );\n"
	"\treturn float4 ( c, 1 );\n"
	"}";

bool graphics::skies_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth ) {

	shade::result vertex_code;
	shade::result pixel_code;
	stock::writer source;

	source.add ( skies_head_source ).add ( air_source ).add ( skies_source );

	if ( !shaders_compile ( source.get ( ), "sky_vertex", vertex_code, drawer.problem ) || !shaders_compile ( source.get ( ), "sky_pixel", pixel_code, drawer.problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc;

	drawer.sky_vertex = shaders_make ( on, vertex_code );
	drawer.sky_pixel = shaders_make ( on, pixel_code );

	if ( !shaders_layouts ( on, stages, 2, drawer.sky_layouts ) || !drawer.sky_vertex.value || !drawer.sky_pixel.value ) {

		drawer.problem = stock::text ( "the sky shaders or layouts could not be made" );

		return false;

	}

	gpu::sampler_desc filter;

	filter.larger = gpu::filter::LINEAR;
	filter.smaller = gpu::filter::LINEAR;
	filter.between_mips = gpu::filter::LINEAR;
	filter.u = gpu::address::REPEAT;
	filter.v = gpu::address::CLAMP;
	filter.w = gpu::address::CLAMP;
	filter.name = "sky";
	drawer.sky_filter = gpu::sampler_make ( on, filter );
	drawer.panorama_binding = shaders_binding ( pixel_code.reflect, "sky_panorama" );
	drawer.panorama_filter_binding = shaders_binding ( pixel_code.reflect, "sky_panorama_filter" );
	desc.vertex = drawer.sky_vertex;
	desc.pixel = drawer.sky_pixel;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = drawer.sky_layouts [ 0 ];
	desc.layouts [ 1 ] = drawer.sky_layouts [ 1 ];
	desc.draw_data_size = MESH_SKY_DRAW_DATA;
	desc.shape = gpu::topology::TRIANGLES;
	desc.culling = gpu::cull::NONE;
	desc.colors [ 0 ] = color;
	desc.color_count = 1;
	desc.depth = depth;
	desc.depth_test = false;
	desc.depth_write = false;
	desc.name = "sky";
	drawer.sky_pipeline.desc = desc;

	if ( !drawer.sky_filter.value ) {

		drawer.problem = stock::text ( "the sky filter could not be made" );

		return false;

	}

	return true;

}

void graphics::skies_data ( const mesh_light& light, const float* view_projection, const float* eye, float* out ) {

	stock::matrix4 both;
	stock::matrix4 back;

	for ( int32_t i = 0; i < MESH_SKY_DRAW_DATA / 4; i++ )
		out [ i ] = 0.0f;

	stock::bytes_copy ( &both, view_projection, 64 );

	if ( !stock::invert ( both, back ) )
		return;

	const stock::vector4 columns [ 3 ] = { back.columns [ 0 ], back.columns [ 1 ], back.columns [ 2 ] + back.columns [ 3 ] };

	for ( int32_t c = 0; c < 3; c++ ) {

		out [ c * 4 ] = columns [ c ].x - eye [ 0 ] * columns [ c ].w;
		out [ c * 4 + 1 ] = columns [ c ].y - eye [ 1 ] * columns [ c ].w;
		out [ c * 4 + 2 ] = columns [ c ].z - eye [ 2 ] * columns [ c ].w;

	}

	if ( both.columns [ 0 ].w == 0.0f && both.columns [ 1 ].w == 0.0f && both.columns [ 2 ].w == 0.0f )
		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = out [ 4 + i ] = 0.0f;

	stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );

	out [ 12 ] = toward.x;
	out [ 13 ] = toward.y;
	out [ 14 ] = toward.z;
	out [ 15 ] = stock::cos ( stock::clamp ( light.sun_size, 0.0f, 20.0f ) * 0.5f * stock::pi_float / 180.0f );

	for ( int32_t i = 0; i < 3; i++ ) {

		out [ 16 + i ] = light.sun_color [ i ];
		out [ 20 + i ] = light.sky_top [ i ];
		out [ 24 + i ] = light.sky_horizon [ i ];
		out [ 28 + i ] = light.sky_ground [ i ];

	}

	out [ 19 ] = light.sun_size > 0.0f ? MESH_SUN_DISC_BRIGHT : 0.0f;

}

bool graphics::skies_ready ( const mesh_drawer& drawer, const mesh_light& light ) {

	return light.air.on ? drawer.air.shown.on : light.sky && !light.sky_picture.empty ( ) && light.sky_picture == drawer.sky_path && drawer.sky_picture.value != 0;

}

bool graphics::skies_air ( mesh_drawer& drawer, gpu::commands list, const mesh_light& light ) {

	if ( !light.air.on )
		return true;

	stock::vector3 toward = stock::normalize ( stock::vector3 { -light.sun [ 0 ], -light.sun [ 1 ], -light.sun [ 2 ] } );

	if ( !drawer.air.on.value && !air_begin ( drawer.air, drawer.on ) ) {

		drawer.problem = drawer.air.problem;
		air_end ( drawer.air );

		return false;

	}

	return air_paint ( drawer.air, list, light.air, &toward.x );

}

gpu::texture graphics::skies_beneath ( const mesh_drawer& drawer ) {

	return drawer.airy ? drawer.air.panorama : drawer.sky_picture.value ? drawer.sky_picture : drawer.white;

}

gpu::texture graphics::skies_texture ( const mesh_drawer& drawer ) {

	return drawer.overcasts ? drawer.overcast.panorama : skies_beneath ( drawer );

}

gpu::bind_set graphics::skies_set ( mesh_drawer& drawer ) {

	gpu::texture picture = drawer.airy ? drawer.air.atlas : skies_beneath ( drawer );

	if ( drawer.panorama_set.value && drawer.panorama_texture == picture.value )
		return drawer.panorama_set;

	gpu::bind_set_destroy ( drawer.on, drawer.panorama_set );

	gpu::bind_item items [ 2 ];

	items [ 0 ].slot = drawer.panorama_binding;
	items [ 0 ].picture = gpu::texture_view ( drawer.on, picture );
	items [ 1 ].slot = drawer.panorama_filter_binding;
	items [ 1 ].filter = drawer.sky_filter;
	drawer.panorama_set = gpu::bind_set_make ( drawer.on, drawer.sky_layouts [ 1 ], items, 2 );
	drawer.panorama_texture = picture.value;

	return drawer.panorama_set;

}

void graphics::skies_basis ( const float* d, float* out ) {

	out [ 0 ] = 0.282095f;
	out [ 1 ] = 0.488603f * d [ 1 ];
	out [ 2 ] = 0.488603f * d [ 2 ];
	out [ 3 ] = 0.488603f * d [ 0 ];
	out [ 4 ] = 1.092548f * d [ 0 ] * d [ 1 ];
	out [ 5 ] = 1.092548f * d [ 1 ] * d [ 2 ];
	out [ 6 ] = 0.315392f * ( 3.0f * d [ 2 ] * d [ 2 ] - 1.0f );
	out [ 7 ] = 1.092548f * d [ 0 ] * d [ 2 ];
	out [ 8 ] = 0.546274f * ( d [ 0 ] * d [ 0 ] - d [ 1 ] * d [ 1 ] );

}

void graphics::skies_harmonics ( const image::picture& panorama, float* out ) {

	const float bands [ MESH_SH_TERMS ] = { 1.0f, 2.0f / 3.0f, 2.0f / 3.0f, 2.0f / 3.0f, 0.25f, 0.25f, 0.25f, 0.25f, 0.25f };
	double sums [ MESH_SH_TERMS * 3 ] = { };

	for ( int32_t i = 0; i < MESH_SH_TERMS * 3; i++ )
		out [ i ] = 0.0f;

	if ( panorama.empty ( ) || panorama.form != image::layout::RGBA32F )
		return;

	float wide = static_cast < float > ( panorama.width );
	float high = static_cast < float > ( panorama.height );

	for ( int32_t y = 0; y < panorama.height; y++ ) {

		float theta = ( static_cast < float > ( y ) + 0.5f ) / high * stock::pi_float;
		float rise = stock::cos ( theta );
		float spread = stock::sin ( theta );
		float area = ( 2.0f * stock::pi_float / wide ) * ( stock::pi_float / high ) * spread;
		const uint8_t* row = panorama.row ( y );

		for ( int32_t x = 0; x < panorama.width; x++ ) {

			float phi = ( ( static_cast < float > ( x ) + 0.5f ) / wide - 0.5f ) * 2.0f * stock::pi_float;
			float d [ 3 ] = { spread * stock::sin ( phi ), rise, -spread * stock::cos ( phi ) };
			float basis [ MESH_SH_TERMS ] = { };
			float color [ 4 ] = { };

			stock::bytes_copy ( color, row + x * 16, 16 );
			skies_basis ( d, basis );

			for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
				for ( int32_t c = 0; c < 3; c++ )
					sums [ k * 3 + c ] += static_cast < double > ( stock::max ( color [ c ], 0.0f ) * basis [ k ] * area );

		}

	}

	for ( int32_t k = 0; k < MESH_SH_TERMS; k++ )
		for ( int32_t c = 0; c < 3; c++ )
			out [ k * 3 + c ] = static_cast < float > ( sums [ k * 3 + c ] ) * bands [ k ];

}

void graphics::skies_drop ( mesh_drawer& drawer ) {

	gpu::texture_destroy ( drawer.on, drawer.sky_picture );
	gpu::texture_destroy ( drawer.on, drawer.sky_rough );
	drawer.sky_picture = gpu::texture ( );
	drawer.sky_rough = gpu::texture ( );
	drawer.sky_wide = 0;

}

bool graphics::skies_upload ( gpu::commands list, gpu::texture into, int32_t level, const image::picture& from, int32_t layer ) {

	stock::list < uint16_t > halves;

	halves.reserve ( from.width * from.height * 4 );

	for ( int32_t y = 0; y < from.height; y++ ) {

		const uint8_t* row = from.row ( y );

		for ( int32_t x = 0; x < from.width * 4; x++ )
			halves.push ( stock::half_from_float ( stock::clamp ( image::load_float ( row + x * 4 ), 0.0f, MESH_SKY_BRIGHTEST ) ) );

	}

	return gpu::upload_to_texture ( list, into, level, layer, halves.data ( ), static_cast < int64_t > ( from.width ) * 8 );

}

bool graphics::skies_read ( const mesh_drawer& drawer, stock::name path, const char* what, image::picture& out, stock::text& problem ) {

	stock::text full = meshes_path ( drawer, stock::text ( path.get ( ) ) );
	stock::list < uint8_t > bytes;
	image::picture read;
	stock::text why;

	if ( !content::mounting_fits ( full, DECODING_FILE_MOST, stock::writer ( ).add ( "a " ).add ( what ).add ( " picture" ).get ( ), problem ) )
		return false;

	if ( content::mounting_load ( full, bytes ) != os::file_error::NONE ) {

		problem = stock::writer ( ).add ( "the " ).add ( what ).add ( " picture " ).add ( path.get ( ) ).add ( " cannot be read" ).take ( );

		return false;

	}

	if ( image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) && image::convert ( read, image::layout::RGBA32F, out ) && image::recode ( out, false ) && !out.empty ( ) )
		return true;

	problem = stock::writer ( ).add ( "the " ).add ( what ).add ( " picture " ).add ( path.get ( ) ).add ( " is not a picture Lathe reads" ).take ( );

	return false;

}

bool graphics::skies_load ( mesh_drawer& drawer, gpu::commands list, stock::name path ) {

	if ( path == drawer.sky_path )
		return drawer.sky_picture.value != 0;

	tools::mark_scope loading ( path.get ( ), tools::mark_group::LOAD );

	skies_drop ( drawer );
	drawer.sky_path = path;
	drawer.sky_problem = stock::text ( );

	image::picture plain;
	stock::list < image::picture > levels;

	if ( !skies_read ( drawer, path, "sky", plain, drawer.sky_problem ) )
		return false;

	if ( !image::mip_chain ( plain, image::filter::BOX, levels ) || levels.empty ( ) ) {

		drawer.sky_problem = stock::writer ( ).add ( "the sky picture " ).add ( path.get ( ) ).add ( " is too large to hold" ).take ( );

		return false;

	}

	int32_t first = 0;

	while ( first + 1 < levels.count ( ) && levels [ first ].width > MESH_SKY_SIDE )
		first++;

	int32_t small = first;

	while ( small + 1 < levels.count ( ) && levels [ small ].width > MESH_SKY_SH_SIDE )
		small++;

	skies_harmonics ( levels [ small ], drawer.sky_sh );

	int32_t middle = first;

	while ( middle + 1 < levels.count ( ) && levels [ middle ].width > REFLECTIONS_WIDE )
		middle++;

	reflection_cube cube;
	image::picture rough;
	gpu::texture_desc desc;

	reflections_cube_make ( levels [ middle ], cube );
	desc.width = levels [ first ].width;
	desc.height = levels [ first ].height;
	desc.mips = levels.count ( ) - first;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET;
	desc.name = "sky picture";
	drawer.sky_picture = gpu::texture_make ( drawer.on, desc );
	desc.width = REFLECTIONS_WIDE;
	desc.height = REFLECTIONS_WIDE / 2;
	desc.mips = REFLECTIONS_LEVELS;
	desc.name = "rough sky picture";
	drawer.sky_rough = gpu::texture_make ( drawer.on, desc );

	bool sent = drawer.sky_picture.value && drawer.sky_rough.value;

	for ( int32_t level = first; sent && level < levels.count ( ); level++ )
		sent = skies_upload ( list, drawer.sky_picture, level - first, levels [ level ] );

	for ( int32_t level = 0; sent && level < REFLECTIONS_LEVELS; level++ ) {

		reflections_level_make ( cube, level, rough );
		sent = skies_upload ( list, drawer.sky_rough, level, rough );

	}

	if ( !sent ) {

		skies_drop ( drawer );
		drawer.sky_problem = stock::text ( "the sky picture could not be sent to the graphics card" );

		return false;

	}

	drawer.sky_wide = levels [ first ].width;

	return true;

}