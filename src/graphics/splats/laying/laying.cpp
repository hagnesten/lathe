#include "graphics/splats/laying/laying.h"
#include "graphics/meshes/meshes.h"
#include "graphics/shaders/shaders.h"
#include "graphics/splats/ordering/ordering.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::laying_source =
	"\n"
	"[material] buffer < uint4 > splat_dots;\n"
	"[material] buffer < uint > splat_terms;\n"
	"[material] buffer < uint > splat_order;\n"
	"\n"
	"struct splat_to_pixel {\n"
	"\tfloat4 position : position;\n"
	"\tfloat4 color;\n"
	"\tfloat3 world;\n"
	"\tfloat4 at;\n"
	"}\n"
	"\n"
	"float splat_half ( uint bits ) {\n"
	"\tfloat value = ( bits & 31744u ) == 0u ? float ( bits & 1023u ) * 0.000000059604645 : as_float ( ( ( bits & 32767u ) << 13u ) + 939524096u );\n"
	"\treturn ( bits & 32768u ) != 0u ? -value : value;\n"
	"}\n"
	"\n"
	"float4 splat_turn ( uint bits ) {\n"
	"\tfloat3 kept = ( float3 ( float ( ( bits >> 20u ) & 1023u ), float ( ( bits >> 10u ) & 1023u ), float ( bits & 1023u ) ) / 1023.0 - float3 ( 0.5 ) ) * 1.41421356;\n"
	"\tfloat most = sqrt ( max ( 1.0 - dot ( kept, kept ), 0.0 ) );\n"
	"\tuint which = bits >> 30u;\n"
	"\tif ( which == 0u )\n"
	"\t\treturn float4 ( most, kept );\n"
	"\tif ( which == 1u )\n"
	"\t\treturn float4 ( kept.x, most, kept.yz );\n"
	"\tif ( which == 2u )\n"
	"\t\treturn float4 ( kept.xy, most, kept.z );\n"
	"\treturn float4 ( kept, most );\n"
	"}\n"
	"\n"
	"float3 splat_turned ( float4 turn, float3 from ) {\n"
	"\tfloat3 twice = cross ( turn.xyz, from ) * 2.0;\n"
	"\treturn from + twice * turn.w + cross ( turn.xyz, twice );\n"
	"}\n"
	"\n"
	"float splat_byte ( uint at ) {\n"
	"\treturn float ( ( splat_terms [ at >> 2u ] >> ( ( at & 3u ) * 8u ) ) & 255u ) - 128.0;\n"
	"}\n"
	"\n"
	"float3 splat_term ( uint first, uint term ) {\n"
	"\tuint at = first + term * 3u;\n"
	"\treturn float3 ( splat_byte ( at ), splat_byte ( at + 1u ), splat_byte ( at + 2u ) );\n"
	"}\n"
	"\n"
	"float3 splat_shine ( uint index, float3 toward, float4 surface ) {\n"
	"\tfloat x = toward.x;\n"
	"\tfloat y = toward.y;\n"
	"\tfloat z = toward.z;\n"
	"\tuint first = index * uint ( surface.w ) * 4u;\n"
	"\tfloat3 sum = splat_term ( first, 0u ) * ( -0.4886025 * y ) + splat_term ( first, 1u ) * ( 0.4886025 * z ) + splat_term ( first, 2u ) * ( -0.4886025 * x );\n"
	"\tif ( surface.z < 1.5 )\n"
	"\t\treturn sum;\n"
	"\tsum += splat_term ( first, 3u ) * ( 1.0925484 * x * y ) + splat_term ( first, 4u ) * ( -1.0925484 * y * z ) + splat_term ( first, 5u ) * ( 0.3153916 * ( 2.0 * z * z - x * x - y * y ) ) + splat_term ( first, 6u ) * ( -1.0925484 * x * z ) + splat_term ( first, 7u ) * ( 0.5462742 * ( x * x - y * y ) );\n"
	"\tif ( surface.z < 2.5 )\n"
	"\t\treturn sum;\n"
	"\tsum += splat_term ( first, 8u ) * ( -0.5900436 * y * ( 3.0 * x * x - y * y ) ) + splat_term ( first, 9u ) * ( 2.8906114 * x * y * z ) + splat_term ( first, 10u ) * ( -0.4570458 * y * ( 4.0 * z * z - x * x - y * y ) ) + splat_term ( first, 11u ) * ( 0.3731763 * z * ( 2.0 * z * z - 3.0 * x * x - 3.0 * y * y ) );\n"
	"\treturn sum + splat_term ( first, 12u ) * ( -0.4570458 * x * ( 4.0 * z * z - x * x - y * y ) ) + splat_term ( first, 13u ) * ( 1.4453057 * z * ( x * x - y * y ) ) + splat_term ( first, 14u ) * ( -0.5900436 * x * ( x * x - 3.0 * y * y ) );\n"
	"}\n"
	"\n"
	"float splat_open ( float tone ) {\n"
	"\treturn tone <= 0.04045 ? tone / 12.92 : pow ( ( tone + 0.055 ) / 1.055, 2.4 );\n"
	"}\n"
	"\n"
	"float splat_shut ( float light ) {\n"
	"\treturn light <= 0.0031308 ? light * 12.92 : 1.055 * pow ( light, 0.41666667 ) - 0.055;\n"
	"}\n"
	"\n"
	"float2 splat_across ( float3 along, float4 clip, float2 half_size ) {\n"
	"\tfloat4 moved = mesh_camera.view_projection * float4 ( along, 0 );\n"
	"\treturn ( moved.xy - clip.xy / clip.w * moved.w ) / clip.w * half_size;\n"
	"}\n"
	"\n"
	"vertex splat_to_pixel splat_vertex ( mesh_instance from, uint corner : vertex_index ) {\n"
	"\tsplat_to_pixel out;\n"
	"\tuint index = from.surface.y > 0.0 ? corner >> 2u : splat_order [ corner >> 2u ];\n"
	"\tuint4 one = splat_dots [ index * 2u ];\n"
	"\tuint4 two = splat_dots [ index * 2u + 1u ];\n"
	"\tfloat2 side = float2 ( ( corner & 1u ) != 0u ? 1.0 : -1.0, ( corner & 2u ) != 0u ? 1.0 : -1.0 );\n"
	"\tfloat2 half_size = from.glow.zw;\n"
	"\tfloat3 place = as_float ( one.xyz );\n"
	"\tfloat3 world = from.across.xyz * place.x + from.up.xyz * place.y + from.forward.xyz * place.z + from.place.xyz;\n"
	"\tfloat4 clip = mesh_camera.view_projection * float4 ( world, 1 );\n"
	"\tfloat3 tone = float3 ( splat_half ( two.z & 65535u ), splat_half ( two.z >> 16u ), splat_half ( two.w & 65535u ) );\n"
	"\tfloat2 moved;\n"
	"\tout.world = world;\n"
	"\tout.at = float4 ( side, 1.0, 0.0 );\n"
	"\tif ( clip.w <= 0.0001 ) {\n"
	"\t\tout.position = float4 ( 0, 0, -1, 1 );\n"
	"\t\tout.color = float4 ( 0.0 );\n"
	"\t\treturn out;\n"
	"\t}\n"
	"\tif ( from.surface.y > 0.0 ) {\n"
	"\t\tfloat3 tall = float3 ( mesh_camera.view_projection [ 0 ].y, mesh_camera.view_projection [ 1 ].y, mesh_camera.view_projection [ 2 ].y );\n"
	"\t\tfloat wide = max ( length ( tall ) / clip.w * half_size.y * from.surface.y * 0.5, 0.75 );\n"
	"\t\tmoved = side * wide;\n"
	"\t\tout.at.w = wide > 1.5 ? 1.0 : 0.0;\n"
	"\t} else {\n"
	"\t\tfloat3 size = float3 ( splat_half ( two.x & 65535u ), splat_half ( two.x >> 16u ), splat_half ( two.y & 65535u ) ) * from.surface.x;\n"
	"\t\tfloat4 turn = splat_turn ( one.w );\n"
	"\t\tfloat3 a = splat_turned ( turn, float3 ( size.x, 0, 0 ) );\n"
	"\t\tfloat3 b = splat_turned ( turn, float3 ( 0, size.y, 0 ) );\n"
	"\t\tfloat3 c = splat_turned ( turn, float3 ( 0, 0, size.z ) );\n"
	"\t\tfloat2 p = splat_across ( from.across.xyz * a.x + from.up.xyz * a.y + from.forward.xyz * a.z, clip, half_size );\n"
	"\t\tfloat2 q = splat_across ( from.across.xyz * b.x + from.up.xyz * b.y + from.forward.xyz * b.z, clip, half_size );\n"
	"\t\tfloat2 r = splat_across ( from.across.xyz * c.x + from.up.xyz * c.y + from.forward.xyz * c.z, clip, half_size );\n"
	"\t\tfloat xx = p.x * p.x + q.x * q.x + r.x * r.x + 0.3;\n"
	"\t\tfloat yy = p.y * p.y + q.y * q.y + r.y * r.y + 0.3;\n"
	"\t\tfloat xy = p.x * p.y + q.x * q.y + r.x * r.y;\n"
	"\t\tfloat middle = ( xx + yy ) * 0.5;\n"
	"\t\tfloat apart = length ( float2 ( ( xx - yy ) * 0.5, xy ) );\n"
	"\t\tfloat longer = middle + apart;\n"
	"\t\tfloat shorter = max ( middle - apart, 0.1 );\n"
	"\t\tfloat2 along = abs ( xy ) > 0.00001 * middle ? normalize ( float2 ( xy, longer - xx ) ) : xx >= yy ? float2 ( 1, 0 ) : float2 ( 0, 1 );\n"
	"\t\tmoved = along * ( side.x * min ( sqrt ( longer * 8.0 ), 2048.0 ) ) + float2 ( along.y, -along.x ) * ( side.y * min ( sqrt ( shorter * 8.0 ), 2048.0 ) );\n"
	"\t\tout.at = float4 ( side * 2.8284271, splat_half ( two.y >> 16u ), 0.0 );\n"
	"\t\tif ( from.surface.z > 0.5 )\n"
	"\t\t\ttone += splat_shine ( index, normalize ( place - from.own.xyz ), from.surface ) * from.glow.x;\n"
	"\t}\n"
	"\tout.position = float4 ( clip.xy + moved / half_size * clip.w, clip.zw );\n"
	"\tout.color = float4 ( max ( tone, float3 ( 0.0 ) ) * from.color.rgb, from.color.a );\n"
	"\treturn out;\n"
	"}\n"
	"\n"
	"float3 splat_light ( splat_to_pixel from ) {\n"
	"\treturn fog_over ( float3 ( splat_open ( from.color.r ), splat_open ( from.color.g ), splat_open ( from.color.b ) ), from.world, false );\n"
	"}\n"
	"\n"
	"float splat_cover ( splat_to_pixel from ) {\n"
	"\tfloat far = dot ( from.at.xy, from.at.xy );\n"
	"\tfloat cover = min ( from.at.z * from.color.a, 1.0 ) * exp ( -0.5 * far );\n"
	"\tif ( far > 8.0 || cover < 0.00196 )\n"
	"\t\tdiscard;\n"
	"\treturn cover;\n"
	"}\n"
	"\n"
	"pixel float4 splat_solid ( splat_to_pixel from ) {\n"
	"\tif ( from.at.w > 0.5 && dot ( from.at.xy, from.at.xy ) > 1.0 )\n"
	"\t\tdiscard;\n"
	"\treturn float4 ( splat_light ( from ), 1.0 );\n"
	"}\n"
	"\n"
	"pixel float4 splat_veil ( splat_to_pixel from ) {\n"
	"\tfloat cover = splat_cover ( from );\n"
	"\tif ( mesh_lamps [ 45u ].x <= 0.0 )\n"
	"\t\treturn float4 ( from.color.rgb * cover, cover );\n"
	"\tfloat3 light = splat_light ( from );\n"
	"\treturn float4 ( float3 ( splat_shut ( light.r ), splat_shut ( light.g ), splat_shut ( light.b ) ) * cover, cover );\n"
	"}\n"
	"\n"
	"pixel float4 splat_plain ( splat_to_pixel from ) {\n"
	"\tfloat cover = splat_cover ( from );\n"
	"\treturn float4 ( splat_light ( from ) * cover, cover );\n"
	"}\n";

bool graphics::laying_ready ( mesh_drawer& drawer ) {

	if ( drawer.splats->vertex.value )
		return !drawer.splats->failed;

	if ( drawer.splats->failed )
		return false;

	drawer.splats->failed = !laying_begin ( drawer );

	if ( drawer.splats->failed )
		notes_say ( drawer.said, drawer.problem );

	return !drawer.splats->failed;

}

void graphics::laying_prepare ( mesh_drawer& drawer ) {

	if ( !drawer.splats )
		drawer.splats = stock::create < splat_state > ( stock::memory_tag::ASSETS );

	if ( !laying_ready ( drawer ) )
		return;

	sampling_take ( drawer.on, drawer.splats->looks [ LAYING_SOLID ], drawer.samples, sampling_way::PLAIN );
	sampling_take ( drawer.on, drawer.splats->looks [ LAYING_VEIL ], drawer.samples, sampling_way::PLAIN );
	sampling_take ( drawer.on, drawer.splats->veils.pipelines [ drawer.samples > 1 ? 1 : 0 ], drawer.samples );

}

bool graphics::laying_begin ( mesh_drawer& drawer ) {

	const char* const entries [ STOWING_LOOKS ] = { "splat_solid", "splat_veil", "splat_plain" };
	const char* const names [ STOWING_BINDINGS ] = { "splat_dots", "splat_terms", "splat_order" };
	splat_state& state = *drawer.splats;
	shade::result vertex;
	shade::result pixels [ STOWING_LOOKS ];
	stock::writer source;
	gpu::pipeline_desc desc = drawer.opaque.desc;

	meshes_source ( source );
	source.add ( laying_source );

	if ( !shaders_compile ( source.get ( ), "splat_vertex", vertex, drawer.problem ) )
		return false;

	for ( int32_t i = 0; i < STOWING_LOOKS; i++ )
		if ( !shaders_compile ( source.get ( ), entries [ i ], pixels [ i ], drawer.problem ) )
			return false;

	const shade::reflection* stages [ 2 ] = { &vertex.reflect, &pixels [ 0 ].reflect };
	gpu::bind_layout made [ 4 ];
	bool fine = shaders_layouts ( drawer.on, stages, 2, made );

	state.vertex = shaders_make ( drawer.on, vertex );
	state.layout = made [ 2 ];

	for ( int32_t i = 0; i < 4; i++ )
		if ( i != 2 )
			gpu::bind_layout_destroy ( drawer.on, made [ i ] );

	for ( int32_t i = 0; i < STOWING_BINDINGS; i++ )
		state.bindings [ i ] = shaders_binding ( vertex.reflect, names [ i ] );

	desc.vertex = state.vertex;
	desc.layouts [ 2 ] = state.layout;
	desc.streams [ 0 ].stride = MESH_INSTANCE_BYTES;
	desc.streams [ 0 ].per_instance = true;
	desc.stream_count = 1;
	desc.culling = gpu::cull::NONE;
	desc.attribute_count = 11;

	for ( int32_t i = 0; i < 16; i++ )
		desc.attributes [ i ] = i < 11 ? gpu::vertex_attribute { i, 0, gpu::vertex_format::FLOAT4, i * 16 } : gpu::vertex_attribute ( );

	for ( int32_t i = 0; i < STOWING_LOOKS; i++ ) {

		state.pixels [ i ] = shaders_make ( drawer.on, pixels [ i ] );
		fine = fine && state.pixels [ i ].value;
		desc.pixel = state.pixels [ i ];
		desc.name = i == LAYING_SOLID ? "points" : "splats";
		desc.depth_write = i == LAYING_SOLID;

		if ( i != LAYING_SOLID )
			desc.blends [ 0 ] = gpu::blend_premultiplied ( );

		desc.colors [ 0 ] = i == LAYING_VEIL ? gpu::format::RGBA16_FLOAT : drawer.opaque.desc.colors [ 0 ];
		state.looks [ i ].desc = desc;

	}

	gpu::buffer_desc corners;

	corners.size = LAYING_QUADS * 12;
	corners.uses = GPU_BUFFER_INDEX | GPU_BUFFER_COPY_TARGET;
	corners.name = "splat corners";
	state.corners = gpu::buffer_make ( drawer.on, corners );

	if ( fine && state.vertex.value && state.layout.value && state.corners.value )
		return veils_begin ( state.veils, drawer.on, drawer.opaque.desc.colors [ 0 ], drawer.opaque.desc.depth, drawer.problem );

	drawer.problem = stock::text ( "the shaders that draw splats could not be made" );

	return false;

}

void graphics::laying_end ( mesh_drawer& drawer ) {

	splat_state& state = *drawer.splats;

	for ( int32_t i = 0; i < STOWING_LOOKS; i++ ) {

		sampling_drop ( drawer.on, state.looks [ i ] );
		gpu::shader_destroy ( drawer.on, state.pixels [ i ] );

	}

	gpu::shader_destroy ( drawer.on, state.vertex );
	gpu::buffer_destroy ( drawer.on, state.corners );

	if ( gpu::device_valid ( state.veils.on ) )
		veils_end ( state.veils );

}

bool graphics::laying_corners ( mesh_drawer& drawer, gpu::commands list ) {

	const uint16_t order [ 6 ] = { 0, 1, 2, 2, 1, 3 };
	stock::list < uint16_t > corners;

	if ( drawer.splats->cornered )
		return true;

	corners.resize ( LAYING_QUADS * 6 );

	for ( int32_t i = 0; i < LAYING_QUADS * 6; i++ )
		corners [ i ] = static_cast < uint16_t > ( i / 6 * 4 + order [ i % 6 ] );

	drawer.splats->cornered = gpu::upload_to_buffer ( list, drawer.splats->corners, 0, corners.data ( ), LAYING_QUADS * 12 );

	return drawer.splats->cornered;

}

bool graphics::laying_inverse ( const float* model, float* out ) {

	const float* a = model;
	const float* b = model + 4;
	const float* c = model + 8;
	const float rows [ 9 ] = { b [ 1 ] * c [ 2 ] - b [ 2 ] * c [ 1 ], b [ 2 ] * c [ 0 ] - b [ 0 ] * c [ 2 ], b [ 0 ] * c [ 1 ] - b [ 1 ] * c [ 0 ], c [ 1 ] * a [ 2 ] - c [ 2 ] * a [ 1 ], c [ 2 ] * a [ 0 ] - c [ 0 ] * a [ 2 ], c [ 0 ] * a [ 1 ] - c [ 1 ] * a [ 0 ], a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ], a [ 2 ] * b [ 0 ] - a [ 0 ] * b [ 2 ], a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ] };
	float whole = a [ 0 ] * rows [ 0 ] + a [ 1 ] * rows [ 1 ] + a [ 2 ] * rows [ 2 ];

	if ( whole == 0.0f || !stock::is_finite ( 1.0f / whole ) )
		return false;

	for ( int32_t i = 0; i < 9; i++ )
		out [ i ] = rows [ i ] / whole;

	return true;

}

void graphics::laying_instance ( const splat_item& item, const splat_file& file, const float* eye, float width, float height, mesh_instance& out ) {

	const float away [ 3 ] = { eye [ 0 ] - item.model [ 12 ], eye [ 1 ] - item.model [ 13 ], eye [ 2 ] - item.model [ 14 ] };
	float bright = stock::pow ( stock::max ( item.bright, 0.0f ), 1.0f / LAYING_GAMMA );
	float turned [ 9 ] = { };

	stock::bytes_copy ( out.model, item.model, 64 );

	for ( int32_t c = 0; c < 3; c++ )
		out.color [ c ] = item.color [ c ] * bright;

	out.color [ 3 ] = item.color [ 3 ];
	out.surface [ 0 ] = item.size;
	out.glow [ 0 ] = file.cloud.terms_most / 127.0f;
	out.glow [ 2 ] = width * 0.5f;
	out.glow [ 3 ] = height * 0.5f;

	if ( file.cloud.kind == models::cloud_kind::POINTS ) {

		float across = stock::sqrt ( item.model [ 0 ] * item.model [ 0 ] + item.model [ 1 ] * item.model [ 1 ] + item.model [ 2 ] * item.model [ 2 ] );

		out.surface [ 1 ] = stock::max ( ( item.dot > 0.0f ? item.dot : file.cloud.spacing * LAYING_WIDE ) * item.size * across, 1.0e-6f );

		return;

	}

	if ( !laying_inverse ( item.model, turned ) )
		return;

	out.surface [ 2 ] = static_cast < float > ( stock::clamp ( item.bands, 0, file.cloud.bands ) );
	out.surface [ 3 ] = static_cast < float > ( models::cloud_term_bytes ( file.cloud.bands ) / 4 );

	for ( int32_t r = 0; r < 3; r++ )
		out.own [ r ] = turned [ r * 3 ] * away [ 0 ] + turned [ r * 3 + 1 ] * away [ 1 ] + turned [ r * 3 + 2 ] * away [ 2 ];

}

bool graphics::laying_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const splat_item& item, splat_file& file, int32_t look, float width, float height ) {

	const float low [ 3 ] = { file.cloud.whole_low.x, file.cloud.whole_low.y, file.cloud.whole_low.z };
	const float high [ 3 ] = { file.cloud.whole_high.x, file.cloud.whole_high.y, file.cloud.whole_high.z };
	float toward [ 3 ] = { };
	mesh_instance made;
	int64_t offset = 0;

	if ( !ordering_seen ( item.model, constants, low, high ) || !ordering_toward ( item.model, constants, toward ) )
		return true;

	const splat_order* order = stowing_order ( drawer, file, toward );

	if ( !order )
		return true;

	uint8_t* into = instances_take ( drawer.on, drawer.instances, MESH_INSTANCE_BYTES, offset );

	if ( !into )
		return false;

	laying_instance ( item, file, constants + 28, width, height, made );
	stock::bytes_copy ( into, &made, MESH_INSTANCE_BYTES );

	bool fine = gpu::pipeline_set ( list, sampling_take ( drawer.on, drawer.splats->looks [ look ], drawer.samples, look == LAYING_VEIL ? sampling_way::PLAIN : drawer.way ) ) && gpu::draw_data ( list, constants, MESH_DRAW_DATA ) && gpu::bind_set_use ( list, 1, lamps ) && gpu::bind_set_use ( list, 2, order->set ) && gpu::vertices_set ( list, 0, drawer.instances.buffer, offset ) && gpu::indices_set ( list, drawer.splats->corners, 0, false );

	for ( int32_t i = 0; fine && i < file.count; i += LAYING_QUADS ) {

		fine = gpu::draw_indexed ( list, stock::min ( file.count - i, LAYING_QUADS ) * 6, 1, 0, i * 4, 0 );
		drawer.draws++;

	}

	return fine;

}

bool graphics::laying_points ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps ) {

	bool fine = true;

	if ( !drawer.splats || !drawer.laid.items )
		return true;

	for ( const splat_item& item : *drawer.laid.items ) {

		splat_file* file = stowing_find ( *drawer.splats, item.file );

		if ( fine && file && file->step == splat_step::SENT && file->cloud.kind == models::cloud_kind::POINTS )
			fine = laying_draw ( drawer, list, constants, lamps, item, *file, LAYING_SOLID, drawer.laid.width, drawer.laid.height );

	}

	return fine;

}

float graphics::laying_far ( const splat_item& item, const splat_file& file, const float* eye ) {

	stock::vector3 middle = ( file.cloud.low + file.cloud.high ) * 0.5f;
	float sum = 0.0f;

	for ( int32_t r = 0; r < 3; r++ ) {

		float away = item.model [ r ] * middle.x + item.model [ 4 + r ] * middle.y + item.model [ 8 + r ] * middle.z + item.model [ 12 + r ] - eye [ r ];

		sum += away * away;

	}

	return sum;

}

bool graphics::laying_splats ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps ) {

	stock::list < splat_far > found;

	if ( !drawer.splats || !drawer.laid.items )
		return true;

	for ( const splat_item& item : *drawer.laid.items ) {

		splat_file* file = stowing_find ( *drawer.splats, item.file );

		if ( file && file->step == splat_step::SENT && file->cloud.kind == models::cloud_kind::SPLATS )
			found.push ( { &item, file, laying_far ( item, *file, constants + 28 ) } );

	}

	if ( found.empty ( ) )
		return true;

	bool veiled = drawer.behind && drawer.laid.veil;
	bool fine = !veiled || veils_open ( drawer.splats->veils, list, *drawer.laid.veil, drawer.behind->pass, drawer.samples );

	stock::sort_stable ( found, laying_before );

	for ( int32_t i = 0; fine && i < found.count ( ); i++ )
		fine = laying_draw ( drawer, list, constants, lamps, *found [ i ].item, *found [ i ].file, veiled ? LAYING_VEIL : LAYING_PLAIN, drawer.laid.width, drawer.laid.height );

	return fine && ( !veiled || veils_close ( drawer.splats->veils, list, *drawer.laid.veil, drawer.behind->pass, drawer.samples ) );

}

bool graphics::laying_before ( const splat_far& a, const splat_far& b ) {

	return a.far > b.far;

}