#include "graphics/eclipsing/sifting/sifting.h"
#include "gpu/drawing/drawing.h"
#include "gpu/frames/frames.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::sift_push_source =
	"[draw] uniform sift_push {\n"
	"\tuint4 part;\n"
	"\tuint4 at;\n"
	"\tuint4 sizes;\n"
	"}\n"
	"\n";

constinit const char* const graphics::sift_look_source =
	"[pass] buffer < float4 > sift_rows;\n"
	"[pass] buffer < uint2 > sift_spots;\n"
	"[pass] buffer < uint2 > sift_order;\n"
	"[pass] buffer < uint4 > sift_about;\n"
	"[pass] buffer < float4 > sift_knobs;\n"
	"[pass] rw_buffer < uint > sift_shown;\n"
	"[pass] rw_buffer < uint > sift_marks;\n"
	"\n"
	"struct sift_body {\n"
	"\tfloat3 middle;\n"
	"\tfloat radius;\n"
	"\tfloat grown;\n"
	"\tuint mark;\n"
	"\tuint reason;\n"
	"\tuint shown;\n"
	"}\n"
	"\n"
	"uint sift_level ( float allowed, float radius ) {\n"
	"\tfloat3 flatness = sift_knobs [ 14 ].xyz;\n"
	"\tif ( flatness.z * radius <= allowed )\n"
	"\t\treturn 2u;\n"
	"\treturn flatness.y * radius <= allowed ? 1u : 0u;\n"
	"}\n"
	"\n"
	"sift_body sift_weigh ( uint row, uint family, bool wall ) {\n"
	"\tsift_body out;\n"
	"\tuint2 spot = sift_spots [ row ];\n"
	"\tfloat3 rest = sift_rows [ row * 7u + 4u ].xyz + sift_knobs [ 12 ].xyz;\n"
	"\tout.middle = ( sift_rows [ row * 7u + 3u ].xyz - sift_knobs [ 11 ].xyz ) + rest;\n"
	"\tout.radius = as_float ( spot.x );\n"
	"\tout.grown = out.radius + ( wall ? 0.0 : sift_knobs [ 10 ].w );\n"
	"\tout.mark = 0u;\n"
	"\tout.reason = 0u;\n"
	"\tout.shown = spot.y >> 8u;\n"
	"\tif ( ( ( as_uint ( sift_knobs [ 16 ].x ) >> ( spot.y & 31u ) ) & 1u ) == 0u ) {\n"
	"\t\tout.reason = 1u;\n"
	"\t\treturn out;\n"
	"\t}\n"
	"\tfor ( uint p = 4u; p < 10u; p++ ) {\n"
	"\t\tfloat4 plane = sift_knobs [ p ];\n"
	"\t\tif ( dot ( plane.xyz, out.middle ) + plane.w < -out.grown * 1.0001 ) {\n"
	"\t\t\tout.reason = 2u;\n"
	"\t\t\treturn out;\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( sift_about [ family * 6u ].z != 0u ) {\n"
	"\t\tfloat away = max ( length ( out.middle - sift_knobs [ 10 ].xyz ) - out.radius, 0.0 );\n"
	"\t\tfloat4 slack = sift_knobs [ 13 ];\n"
	"\t\tout.mark = sift_level ( slack.x + slack.y * away, out.radius ) | ( sift_level ( slack.z + slack.w * away, out.radius ) << 2u );\n"
	"\t}\n"
	"\treturn out;\n"
	"}\n";

constinit const char* const graphics::sift_first_source =
	"compute ( 64, 1, 1 ) void sift_first ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.part.z )\n"
	"\t\treturn;\n"
	"\tuint2 one = sift_order [ thread.x ];\n"
	"\tuint mark = 0u;\n"
	"\tif ( one.y >= 0x80000000u && ( as_uint ( sift_knobs [ 16 ].z ) != 0u || sift_shown [ sift_spots [ one.x ].y >> 8u ] != 0u ) ) {\n"
	"\t\tsift_body body = sift_weigh ( one.x, one.y & 0x7fffffffu, true );\n"
	"\t\tif ( body.reason == 0u )\n"
	"\t\t\tmark = body.mark | 16u;\n"
	"\t}\n"
	"\tsift_marks [ thread.x ] = mark;\n"
	"}\n";

constinit const char* const graphics::sift_screen_source =
	"[pass] buffer < float > sift_cells;\n"
	"\n"
	"bool sift_small ( float2 low, float2 high ) {\n"
	"\tif ( high.x - low.x > 1.0 || high.y - low.y > 1.0 )\n"
	"\t\treturn false;\n"
	"\tuint count = as_uint ( sift_knobs [ 15 ].w );\n"
	"\tfloat2 from = floor ( low - 0.07 );\n"
	"\tfloat2 to = floor ( high + 0.07 );\n"
	"\tfor ( float y = from.y; y <= to.y; y += 1.0 ) {\n"
	"\t\tfor ( float x = from.x; x <= to.x; x += 1.0 ) {\n"
	"\t\t\tfor ( uint i = 0u; i < count; i++ ) {\n"
	"\t\t\t\tfloat4 pair = sift_knobs [ 17u + i / 2u ];\n"
	"\t\t\t\tfloat2 at = float2 ( x, y ) + ( ( i & 1u ) == 0u ? pair.xy : pair.zw );\n"
	"\t\t\t\tif ( at.x >= low.x - 0.07 && at.x <= high.x + 0.07 && at.y >= low.y - 0.07 && at.y <= high.y + 0.07 )\n"
	"\t\t\t\t\treturn false;\n"
	"\t\t\t}\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn true;\n"
	"}\n"
	"\n"
	"bool sift_behind ( float2 low, float2 high, float near ) {\n"
	"\tuint levels = as_uint ( sift_knobs [ 15 ].z );\n"
	"\tif ( levels == 0u )\n"
	"\t\treturn false;\n"
	"\tfloat2 size = sift_knobs [ 15 ].xy;\n"
	"\tuint2 from = uint2 ( clamp ( low - 0.5, float2 ( 0.0 ), size - 1.0 ) ) / 4u;\n"
	"\tuint2 to = uint2 ( clamp ( high + 0.5, float2 ( 0.0 ), size - 1.0 ) ) / 4u;\n"
	"\tuint level = 0u;\n"
	"\twhile ( level + 1u < levels && ( to.x - from.x > 3u || to.y - from.y > 3u ) ) {\n"
	"\t\tfrom = from / 2u;\n"
	"\t\tto = to / 2u;\n"
	"\t\tlevel++;\n"
	"\t}\n"
	"\tfloat4 cells = sift_knobs [ 22u + level ];\n"
	"\tuint first = as_uint ( cells.x );\n"
	"\tuint wide = as_uint ( cells.y );\n"
	"\tfloat far = 1.0;\n"
	"\tfor ( uint y = from.y; y <= to.y; y++ )\n"
	"\t\tfor ( uint x = from.x; x <= to.x; x++ )\n"
	"\t\t\tfar = min ( far, sift_cells [ first + y * wide + x ] );\n"
	"\treturn near * 1.0005 + 0.0000005 < far;\n"
	"}\n"
	"\n";

constinit const char* const graphics::sift_second_source =
	"[pass] rw_buffer < uint > sift_counts;\n"
	"\n"
	"uint sift_screen ( uint row, uint family, bool wall, sift_body body ) {\n"
	"\tfloat3 across = sift_rows [ row * 7u ].xyz;\n"
	"\tfloat3 up = sift_rows [ row * 7u + 1u ].xyz;\n"
	"\tfloat3 forward = sift_rows [ row * 7u + 2u ].xyz;\n"
	"\tfloat3 least = as_float ( sift_about [ family * 6u + 4u ].xyz );\n"
	"\tfloat3 most = as_float ( sift_about [ family * 6u + 5u ].xyz );\n"
	"\tif ( body.grown > body.radius ) {\n"
	"\t\tacross = float3 ( body.grown, 0.0, 0.0 );\n"
	"\t\tup = float3 ( 0.0, body.grown, 0.0 );\n"
	"\t\tforward = float3 ( 0.0, 0.0, body.grown );\n"
	"\t\tleast = float3 ( -1.0 );\n"
	"\t\tmost = float3 ( 1.0 );\n"
	"\t}\n"
	"\tfloat2 size = sift_knobs [ 15 ].xy;\n"
	"\tfloat2 low = size * 2.0;\n"
	"\tfloat2 high = -size;\n"
	"\tfloat near = 0.0;\n"
	"\tfloat back = 1.0;\n"
	"\tfor ( uint c = 0u; c < 8u; c++ ) {\n"
	"\t\tfloat3 share = float3 ( ( c & 1u ) != 0u ? most.x : least.x, ( c & 2u ) != 0u ? most.y : least.y, ( c & 4u ) != 0u ? most.z : least.z );\n"
	"\t\tfloat3 at = body.middle + across * share.x + up * share.y + forward * share.z;\n"
	"\t\tfloat4 clip = sift_knobs [ 0 ] * at.x + sift_knobs [ 1 ] * at.y + sift_knobs [ 2 ] * at.z + sift_knobs [ 3 ];\n"
	"\t\tif ( clip.w <= 0.00001 || clip.z >= clip.w )\n"
	"\t\t\treturn 0u;\n"
	"\t\tfloat2 seen = float2 ( clip.x / clip.w * 0.5 + 0.5, 0.5 - clip.y / clip.w * 0.5 ) * size;\n"
	"\t\tlow = min ( low, seen );\n"
	"\t\thigh = max ( high, seen );\n"
	"\t\tnear = max ( near, clip.z / clip.w );\n"
	"\t\tback = min ( back, clip.z / clip.w );\n"
	"\t}\n"
	"\tif ( high.x < -1.0 || high.y < -1.0 || low.x > size.x + 1.0 || low.y > size.y + 1.0 )\n"
	"\t\treturn 2u;\n"
	"\tif ( sift_small ( low, high ) )\n"
	"\t\treturn 3u;\n"
	"\tfloat thin = max ( min ( high.x - low.x, high.y - low.y ), 1.0 );\n"
	"\treturn sift_behind ( low, high, near + ( near - back ) / thin ) ? 4u : 0u;\n"
	"}\n"
	"\n"
	"compute ( 64, 1, 1 ) void sift_second ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.part.z )\n"
	"\t\treturn;\n"
	"\tuint2 one = sift_order [ thread.x ];\n"
	"\tuint family = one.y & 0x7fffffffu;\n"
	"\tbool wall = one.y >= 0x80000000u;\n"
	"\tsift_body body = sift_weigh ( one.x, family, wall );\n"
	"\tuint reason = body.reason;\n"
	"\tif ( reason == 0u )\n"
	"\t\treason = sift_screen ( one.x, family, wall, body );\n"
	"\tuint shown = reason == 0u ? 1u : 0u;\n"
	"\tbool laid = ( sift_marks [ thread.x ] & 16u ) != 0u;\n"
	"\tif ( laid )\n"
	"\t\treason = 0u;\n"
	"\tuint mark = body.mark | ( reason << 8u );\n"
	"\tuint4 indices = sift_about [ family * 6u + 2u ];\n"
	"\tuint level = body.mark & 3u;\n"
	"\tuint triangles = indices [ level ] / 3u;\n"
	"\tif ( reason == 0u ) {\n"
	"\t\tmark = mark | 32u;\n"
	"\t\tif ( wall && !laid )\n"
	"\t\t\tmark = mark | 64u;\n"
	"\t\tatomic_add ( sift_counts [ 5 ], 1u );\n"
	"\t\tatomic_add ( sift_counts [ 6 ], triangles );\n"
	"\t\tatomic_add ( sift_counts [ 9 ], indices [ ( body.mark >> 2u ) & 3u ] / 3u );\n"
	"\t} else {\n"
	"\t\tatomic_add ( sift_counts [ reason ], 1u );\n"
	"\t\tif ( reason >= 3u )\n"
	"\t\t\tatomic_add ( sift_counts [ 7 ], triangles );\n"
	"\t}\n"
	"\tif ( ( mark & 64u ) != 0u || laid )\n"
	"\t\tatomic_add ( sift_counts [ 8 ], triangles );\n"
	"\tsift_marks [ thread.x ] = mark;\n"
	"\tsift_shown [ body.shown ] = shown;\n"
	"}\n";

constinit const char* const graphics::sift_before_source =
	"[pass] buffer < uint > sift_marks;\n"
	"[pass] rw_buffer < uint4 > sift_sums;\n"
	"\n"
	"uint3 sift_one ( uint at ) {\n"
	"\tuint mark = sift_marks [ at ];\n"
	"\tif ( ( mark & sift_push.part.x ) == 0u )\n"
	"\t\treturn uint3 ( 0u, 0u, 0u );\n"
	"\tuint level = ( mark >> sift_push.part.y ) & 3u;\n"
	"\treturn uint3 ( level == 0u ? 1u : 0u, level == 1u ? 1u : 0u, level == 2u ? 1u : 0u );\n"
	"}\n"
	"\n"
	"uint3 sift_before ( uint at ) {\n"
	"\tuint cell = at / 64u;\n"
	"\tuint3 total = sift_sums [ sift_push.at.z + cell / 64u ].xyz;\n"
	"\tfor ( uint i = cell / 64u * 64u; i < cell; i++ )\n"
	"\t\ttotal += sift_sums [ i ].xyz;\n"
	"\tfor ( uint i = cell * 64u; i < at; i++ )\n"
	"\t\ttotal += sift_one ( i );\n"
	"\treturn total;\n"
	"}\n";

constinit const char* const graphics::sift_gather_source =
	"compute ( 64, 1, 1 ) void sift_gather ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.sizes.y )\n"
	"\t\treturn;\n"
	"\tuint3 total = uint3 ( 0u, 0u, 0u );\n"
	"\tfor ( uint i = thread.x * 64u; i < min ( thread.x * 64u + 64u, sift_push.part.z ); i++ )\n"
	"\t\ttotal += sift_one ( i );\n"
	"\tsift_sums [ thread.x ] = uint4 ( total, 0u );\n"
	"}\n";

constinit const char* const graphics::sift_again_source =
	"[pass] rw_buffer < uint4 > sift_sums;\n"
	"\n"
	"compute ( 64, 1, 1 ) void sift_gather_again ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.sizes.z )\n"
	"\t\treturn;\n"
	"\tuint3 total = uint3 ( 0u, 0u, 0u );\n"
	"\tfor ( uint i = thread.x * 64u; i < min ( thread.x * 64u + 64u, sift_push.sizes.y ); i++ )\n"
	"\t\ttotal += sift_sums [ i ].xyz;\n"
	"\tsift_sums [ sift_push.at.z + thread.x ] = uint4 ( total, 0u );\n"
	"}\n";

constinit const char* const graphics::sift_total_source =
	"[pass] rw_buffer < uint4 > sift_sums;\n"
	"\n"
	"compute ( 1, 1, 1 ) void sift_total ( uint3 thread : thread_id ) {\n"
	"\tuint3 total = uint3 ( 0u, 0u, 0u );\n"
	"\tfor ( uint i = 0u; i < sift_push.sizes.z; i++ ) {\n"
	"\t\tuint3 here = sift_sums [ sift_push.at.z + i ].xyz;\n"
	"\t\tsift_sums [ sift_push.at.z + i ] = uint4 ( total, 0u );\n"
	"\t\ttotal += here;\n"
	"\t}\n"
	"\tsift_sums [ sift_push.at.z + sift_push.sizes.z ] = uint4 ( total, 0u );\n"
	"}\n";

constinit const char* const graphics::sift_share_source =
	"[pass] buffer < uint4 > sift_about;\n"
	"[pass] rw_buffer < uint > sift_args;\n"
	"\n"
	"compute ( 64, 1, 1 ) void sift_share ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.sizes.x )\n"
	"\t\treturn;\n"
	"\tuint at = thread.x * 6u;\n"
	"\tuint4 span = sift_about [ at ];\n"
	"\tuint4 first = sift_about [ at + 1u ];\n"
	"\tuint4 count = sift_about [ at + 2u ];\n"
	"\tuint4 place = sift_about [ at + 3u ];\n"
	"\tuint3 start = sift_before ( span.x );\n"
	"\tuint3 found = sift_before ( span.y ) - start;\n"
	"\tsift_sums [ sift_push.at.w + thread.x ] = uint4 ( start, 0u );\n"
	"\tfor ( uint level = 0u; level < ( span.z != 0u ? 3u : 1u ); level++ ) {\n"
	"\t\tuint into = sift_push.at.x + place [ level ] * 5u;\n"
	"\t\tsift_args [ into ] = count [ level ];\n"
	"\t\tsift_args [ into + 1u ] = found [ level ];\n"
	"\t\tsift_args [ into + 2u ] = first [ level ];\n"
	"\t\tsift_args [ into + 3u ] = 0u;\n"
	"\t\tsift_args [ into + 4u ] = 0u;\n"
	"\t}\n"
	"}\n";

constinit const char* const graphics::sift_place_source =
	"[pass] rw_buffer < uint > sift_args;\n"
	"\n"
	"compute ( 1, 1, 1 ) void sift_place ( uint3 thread : thread_id ) {\n"
	"\tuint total = 0u;\n"
	"\tfor ( uint i = 0u; i < sift_push.sizes.w; i++ ) {\n"
	"\t\tsift_args [ sift_push.at.x + i * 5u + 4u ] = total;\n"
	"\t\tif ( sift_push.part.x == 32u && sift_push.part.y == 0u ) {\n"
	"\t\t\tuint into = ( sift_push.part.w * 4u + i ) * 5u;\n"
	"\t\t\tfor ( uint k = 0u; k < 3u; k++ )\n"
	"\t\t\t\tsift_args [ into + k ] = sift_args [ sift_push.at.x + i * 5u + k ];\n"
	"\t\t\tsift_args [ into + 3u ] = total;\n"
	"\t\t}\n"
	"\t\ttotal += sift_args [ sift_push.at.x + i * 5u + 1u ];\n"
	"\t}\n"
	"}\n";

constinit const char* const graphics::sift_write_source =
	"[pass] buffer < uint2 > sift_order;\n"
	"[pass] buffer < uint4 > sift_about;\n"
	"[pass] buffer < uint > sift_args;\n"
	"[pass] rw_buffer < uint > sift_list;\n"
	"\n"
	"compute ( 64, 1, 1 ) void sift_write ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= sift_push.sizes.y )\n"
	"\t\treturn;\n"
	"\tuint3 total = sift_before ( thread.x * 64u );\n"
	"\tfor ( uint i = thread.x * 64u; i < min ( thread.x * 64u + 64u, sift_push.part.z ); i++ ) {\n"
	"\t\tuint3 one = sift_one ( i );\n"
	"\t\tif ( one.x + one.y + one.z == 0u )\n"
	"\t\t\tcontinue;\n"
	"\t\tuint level = one.x != 0u ? 0u : one.y != 0u ? 1u : 2u;\n"
	"\t\tuint2 entry = sift_order [ i ];\n"
	"\t\tuint family = entry.y & 0x7fffffffu;\n"
	"\t\ttotal += one;\n"
	"\t\tif ( sift_about [ family * 6u ].w != 0u )\n"
	"\t\t\tcontinue;\n"
	"\t\tuint start = sift_sums [ sift_push.at.w + family ] [ level ];\n"
	"\t\tuint first = sift_args [ sift_push.at.x + sift_about [ family * 6u + 3u ] [ level ] * 5u + 4u ];\n"
	"\t\tsift_list [ sift_push.at.y + first + total [ level ] - 1u - start ] = entry.x;\n"
	"\t}\n"
	"}\n";

constinit const char* const graphics::sift_copy_source =
	"\n"
	"[pass] buffer < uint > sift_list;\n"
	"[pass] buffer < uint > sift_args;\n"
	"[pass] buffer < float4 > sift_made;\n"
	"[pass] rw_buffer < float4 > sift_placed;\n"
	"\n"
	"compute ( 64, 1, 1 ) void sift_copy ( uint3 thread : thread_id ) {\n"
	"\tuint last = sift_push.at.x + ( sift_push.part.w - 1u ) * 5u;\n"
	"\tif ( thread.x >= sift_args [ last + 1u ] + sift_args [ last + 4u ] )\n"
	"\t\treturn;\n"
	"\tuint into = sift_push.at.y + thread.x;\n"
	"\tuint row = sift_list [ into ];\n"
	"\tfor ( uint i = 0u; i < 11u; i++ )\n"
	"\t\tsift_placed [ into * 11u + i ] = sift_made [ row * 11u + i ];\n"
	"}\n";

bool graphics::sifting_usable ( gpu::device on ) {

	return gpu::device_features ( on ).indirect_first_instance;

}

bool graphics::sifting_begin ( sift_state& state, gpu::device on, stock::text& problem ) {

	const char* const looks [ 9 ] = { "sift_rows", "sift_spots", "sift_order", "sift_about", "sift_knobs", "sift_shown", "sift_marks", "sift_counts", "sift_cells" };
	const char* const sums [ 2 ] = { "sift_marks", "sift_sums" };
	const char* const again [ 1 ] = { "sift_sums" };
	const char* const share [ 4 ] = { "sift_marks", "sift_sums", "sift_about", "sift_args" };
	const char* const place [ 1 ] = { "sift_args" };
	const char* const write [ 6 ] = { "sift_marks", "sift_sums", "sift_about", "sift_args", "sift_order", "sift_list" };
	const char* const copy [ 4 ] = { "sift_list", "sift_args", "sift_made", "sift_placed" };
	const sift_maker makers [ static_cast < int32_t > ( sift_step::COUNT ) ] = {
		{ "sift_first", { sift_look_source, sift_first_source, "" }, looks, 7 },
		{ "sift_second", { sift_look_source, sift_screen_source, sift_second_source }, looks, 9 },
		{ "sift_gather", { sift_before_source, sift_gather_source, "" }, sums, 2 },
		{ "sift_gather_again", { "", sift_again_source, "" }, again, 1 },
		{ "sift_total", { "", sift_total_source, "" }, again, 1 },
		{ "sift_share", { sift_before_source, sift_share_source, "" }, share, 4 },
		{ "sift_place", { "", sift_place_source, "" }, place, 1 },
		{ "sift_write", { sift_before_source, sift_write_source, "" }, write, 6 },
		{ "sift_copy", { "", sift_copy_source, "" }, copy, 4 }
	};

	state.on = on;
	state.knobs.name = "culling knobs";
	state.knobs.uses = GPU_BUFFER_STORAGE;
	state.knobs.alignment = stock::max < int64_t > ( gpu::device_limits ( on ).storage_offset_alignment, 16 );

	for ( int32_t i = 0; i < static_cast < int32_t > ( sift_step::COUNT ); i++ ) {

		const sift_maker& one = makers [ i ];
		stock::text source = stock::writer ( ).add ( sift_push_source ).add ( one.parts [ 0 ] ).add ( one.parts [ 1 ] ).add ( one.parts [ 2 ] ).take ( );

		if ( !steps_begin ( state.steps [ i ], on, source.get ( ), one.entry, one.names, one.count, SIFT_PUSH_BYTES, problem ) )
			return false;

	}

	return true;

}

void graphics::sifting_end ( sift_state& state ) {

	if ( gpu::device_valid ( state.on ) ) {

		for ( sift_table& table : state.tables ) {

			gpu::buffer_destroy ( state.on, table.spots );
			gpu::buffer_destroy ( state.on, table.order );
			gpu::buffer_destroy ( state.on, table.about );

		}

		for ( eclipse_step& step : state.steps )
			steps_end ( step );

		instances_drop ( state.on, state.knobs );

	}

	state = sift_state ( );

}

void graphics::sifting_drop ( gpu::device on, sift_view& of ) {

	const gpu::buffer all [ 7 ] = { of.marks, of.sums, of.args, of.list, of.shown, of.counts, of.back };

	for ( gpu::buffer one : all )
		gpu::buffer_destroy ( on, one );

	of = sift_view ( );

}

graphics::sift_table* graphics::sifting_table_find ( sift_state& state, const solid_batch& of ) {

	sift_table* oldest = &state.tables [ 0 ];

	for ( sift_table& table : state.tables ) {

		if ( table.batch == of.serial )
			return &table;

		if ( table.frame < oldest->frame )
			oldest = &table;

	}

	oldest->batch = of.serial;
	oldest->stale = true;
	oldest->key = 0;
	oldest->sent.clear ( );
	oldest->kinds.clear ( );

	return oldest;

}

bool graphics::sifting_spots ( sift_state& state, gpu::commands list, sift_table& table, const solid_batch& of ) {

	int64_t room = table.spots_room;
	bool fine = steps_room ( state.on, table.spots, table.spots_room, static_cast < int64_t > ( of.rooms ) * 8, GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET, "culling spots" );
	int32_t start = 0;

	if ( table.spots_room != room )
		table.sent.clear ( );

	if ( table.used != of.used || table.rooms != of.rooms )
		table.stale = true;

	table.used = of.used;
	table.rooms = of.rooms;
	table.frame = gpu::frame_number ( state.on );
	table.sent.resize ( of.used );
	table.kinds.resize ( of.rooms );
	state.sending.clear ( );

	for ( int32_t b = 0; fine && b < of.used; b++ ) {

		const solid_block& block = of.blocks [ b ];
		bool changed = table.sent [ b ] != block.change;

		if ( changed ) {

			if ( state.sending.empty ( ) )
				start = block.first;

			state.sending.resize ( block.first - start + block.room );
			table.sent [ b ] = block.change;

			for ( int32_t r = 0; r < block.room; r++ ) {

				uint32_t kind = 0;
				sift_spot& spot = state.sending [ block.first - start + r ];

				if ( r < block.spots.count ( ) ) {

					spot.radius = block.spots [ r ].radius;
					spot.layer = ( static_cast < uint32_t > ( block.spots [ r ].layer ) & 31u ) | ( static_cast < uint32_t > ( block.first + r ) << SIFT_SHOWN_AT );
					kind = 1u + static_cast < uint32_t > ( block.spots [ r ].material ) * SOLIDS_COUNT + static_cast < uint32_t > ( block.spots [ r ].shape );

				}

				table.stale = table.stale || table.kinds [ block.first + r ] != kind;
				table.kinds [ block.first + r ] = kind;

			}

		}

		if ( state.sending.empty ( ) || ( changed && b + 1 < of.used && state.sending.count ( ) < STANDING_SEND_ROWS ) )
			continue;

		fine = gpu::upload_to_buffer ( list, table.spots, static_cast < int64_t > ( start ) * 8, state.sending.data ( ), static_cast < int64_t > ( state.sending.count ( ) ) * 8 );
		state.sending.clear ( );

	}

	table.spots_from.data = table.spots;

	if ( !fine )
		table.sent.clear ( );

	return fine;

}

uint64_t graphics::sifting_groups ( const stock::list < bool >& kept, const stock::list < bool >& merged ) {

	uint64_t key = 1;

	for ( int32_t m = 0; m < kept.count ( ); m++ )
		key = key * 31 + ( kept [ m ] ? 1u : 0u ) + ( merged [ m ] ? 2u : 0u );

	return key;

}

bool graphics::sifting_order ( sift_state& state, gpu::commands list, sift_table& table, const solid_batch& of, const solid_set& solids, const stock::list < bool >& kept, const stock::list < bool >& merged, const stock::list < bool >& walls ) {

	int32_t materials = kept.count ( );
	uint64_t groups = sifting_groups ( kept, merged );
	uint64_t key = groups;

	for ( int32_t m = 0; m < materials; m++ )
		key = key * 31 + ( walls [ m ] ? 2u : 1u );

	if ( !table.stale && table.key == key )
		return true;

	table.key = key;
	table.groups = groups;
	table.families.clear ( );
	table.runs.clear ( );
	table.rows = 0;
	table.draws = 0;
	state.buckets.clear ( );
	state.buckets.resize ( materials * SOLIDS_COUNT * 2 );

	int32_t* counts = state.buckets.data ( );
	int32_t* owners = counts + materials * SOLIDS_COUNT;

	for ( uint32_t kind : table.kinds )
		if ( kind != 0 && static_cast < int32_t > ( kind - 1 ) < materials * SOLIDS_COUNT )
			counts [ kind - 1 ]++;

	for ( int32_t g = -2; g < materials; g++ ) {

		if ( g >= 0 && ( merged [ g ] || !kept [ g ] ) )
			continue;

		int32_t first_family = table.families.count ( );
		sift_run run;

		run.material = g;
		run.first = table.draws;

		for ( int32_t shape = 0; shape < SOLIDS_COUNT; shape++ ) {

			sift_family family;

			family.start = static_cast < uint32_t > ( table.rows );
			family.round = solids_round ( static_cast < solid > ( shape ) ) ? 1u : 0u;

			for ( int32_t m = stock::max ( g, 0 ); m < ( g < 0 ? materials : g + 1 ); m++ ) {

				int32_t bucket = m * SOLIDS_COUNT + shape;
				int32_t found = counts [ bucket ];

				if ( found == 0 || ( g < 0 && ( !merged [ m ] || walls [ m ] != ( g == -2 ) ) ) )
					continue;

				run.wall = run.wall || walls [ m ];
				counts [ bucket ] = table.rows;
				owners [ bucket ] = table.families.count ( ) + 1;
				table.rows += found;

			}

			family.end = static_cast < uint32_t > ( table.rows );

			if ( family.end == family.start )
				continue;

			const solid_range& whole = solids.ranges [ 0 ] [ shape ];

			for ( int32_t c = 0; c < 3; c++ ) {

				family.low [ c ] = solids.points [ whole.first_point ].position [ c ];
				family.high [ c ] = family.low [ c ];

			}

			for ( int32_t p = 0; p < whole.point_count; p++ ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					float at = solids.points [ whole.first_point + p ].position [ c ];

					family.low [ c ] = stock::min ( family.low [ c ], at );
					family.high [ c ] = stock::max ( family.high [ c ], at );

				}

			}

			for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ ) {

				family.first_index [ level ] = static_cast < uint32_t > ( solids.ranges [ level ] [ shape ].first_index );
				family.index_count [ level ] = static_cast < uint32_t > ( solids.ranges [ level ] [ shape ].index_count );

			}

			table.families.push ( family );

		}

		for ( int32_t level = 0; level < SOLIDS_LEVELS; level++ )
			for ( int32_t f = first_family; f < table.families.count ( ); f++ )
				if ( level == 0 || table.families [ f ].round != 0 )
					table.families [ f ].place [ level ] = static_cast < uint32_t > ( table.draws++ );

		run.count = table.draws - run.first;

		if ( run.count > 0 )
			table.runs.push ( run );

	}

	table.packed = table.draws;
	table.stale = false;

	if ( table.rows == 0 )
		return true;

	state.order.clear ( );
	state.order.resize ( table.rows );

	for ( int32_t row = 0; row < table.kinds.count ( ); row++ ) {

		int32_t bucket = static_cast < int32_t > ( table.kinds [ row ] ) - 1;

		if ( bucket < 0 || bucket >= materials * SOLIDS_COUNT || owners [ bucket ] == 0 )
			continue;

		sift_entry& entry = state.order [ counts [ bucket ]++ ];

		entry.row = static_cast < uint32_t > ( row );
		entry.family = static_cast < uint32_t > ( owners [ bucket ] - 1 ) | ( walls [ bucket / SOLIDS_COUNT ] ? SIFT_WALL : 0u );

	}

	int64_t order_bytes = static_cast < int64_t > ( table.rows ) * static_cast < int64_t > ( sizeof ( sift_entry ) );
	int64_t about_bytes = static_cast < int64_t > ( table.families.count ( ) ) * static_cast < int64_t > ( sizeof ( sift_family ) );
	bool fine = steps_room ( state.on, table.order, table.order_room, order_bytes, GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET, "culling order" ) && steps_room ( state.on, table.about, table.about_room, about_bytes, GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET, "culling families" ) && gpu::upload_to_buffer ( list, table.order, 0, state.order.data ( ), order_bytes ) && gpu::upload_to_buffer ( list, table.about, 0, table.families.data ( ), about_bytes );

	table.stale = !fine;
	table.order_from.data = table.order;
	table.about_from.data = table.about;

	return fine;

}

int32_t graphics::sifting_points ( int32_t samples, float out [ SIFT_SAMPLES_MOST ] [ 2 ] ) {

	const float two [ 2 ] [ 2 ] = { { 0.75f, 0.75f }, { 0.25f, 0.25f } };
	const float four [ 4 ] [ 2 ] = { { 0.375f, 0.125f }, { 0.875f, 0.375f }, { 0.125f, 0.625f }, { 0.625f, 0.875f } };
	const float eight [ 8 ] [ 2 ] = { { 0.5625f, 0.3125f }, { 0.4375f, 0.6875f }, { 0.8125f, 0.5625f }, { 0.3125f, 0.1875f }, { 0.1875f, 0.8125f }, { 0.0625f, 0.4375f }, { 0.6875f, 0.9375f }, { 0.9375f, 0.0625f } };
	int32_t count = samples == 2 || samples == 4 || samples == 8 ? samples : 0;

	stock::bytes_copy ( out, samples == 2 ? &two [ 0 ] [ 0 ] : samples == 4 ? &four [ 0 ] [ 0 ] : &eight [ 0 ] [ 0 ], count * 8 );
	out [ count ] [ 0 ] = 0.5f;
	out [ count ] [ 1 ] = 0.5f;

	return count + 1;

}

void graphics::sifting_knobs ( const sift_look& look, const pyramid_picture* pyramid, sift_knobs& knobs ) {

	solid_cut cut;

	batches_cut ( look.matrix, look.eye, look.pixels_high * stock::sqrt ( static_cast < float > ( look.samples ) ), cut );
	knobs.slack [ 0 ] = cut.slack;
	knobs.slack [ 1 ] = cut.slack_far;
	stock::bytes_copy ( knobs.planes, cut.planes, sizeof ( knobs.planes ) );
	stock::bytes_copy ( knobs.flatness, cut.flatness, SOLIDS_LEVELS * 4 );
	batches_cut ( look.matrix, look.eye, look.pixels_high, cut );
	knobs.slack [ 2 ] = cut.slack;
	knobs.slack [ 3 ] = cut.slack_far;
	stock::bytes_copy ( knobs.matrix, look.matrix, 64 );
	stock::bytes_copy ( knobs.eye, look.eye, 12 );
	knobs.reach = look.reach;

	for ( int32_t c = 0; c < 3; c++ ) {

		knobs.origin [ c ] = static_cast < float > ( look.origin [ c ] );
		knobs.left [ c ] = static_cast < float > ( static_cast < double > ( knobs.origin [ c ] ) - look.origin [ c ] );

	}

	knobs.width = static_cast < float > ( look.width );
	knobs.height = static_cast < float > ( look.height );
	knobs.sees = look.sees;
	knobs.samples = static_cast < uint32_t > ( sifting_points ( look.samples, knobs.points ) );
	knobs.levels = pyramid ? static_cast < uint32_t > ( pyramid->levels ) : 0u;

	for ( int32_t level = 0; level < static_cast < int32_t > ( knobs.levels ); level++ ) {

		knobs.pyramid [ level ] [ 0 ] = static_cast < uint32_t > ( pyramid->from [ level ] );
		knobs.pyramid [ level ] [ 1 ] = static_cast < uint32_t > ( pyramid->wide [ level ] );
		knobs.pyramid [ level ] [ 2 ] = static_cast < uint32_t > ( pyramid->tall [ level ] );

	}

}

bool graphics::sifting_ready ( sift_state& state, sift_view& into, const sift_table& table, uint64_t serial, int32_t rooms, const sift_look& look, const pyramid_picture* pyramid ) {

	int32_t cells = steps_groups ( table.rows, SIFT_GROUP );
	int32_t parts = static_cast < int32_t > ( sift_part::COUNT );
	int64_t shown = into.shown_room;
	sift_knobs knobs;

	if ( into.batch != serial )
		into.fresh = true;

	into.batch = serial;
	into.table = &table;
	into.rows = table.rows;
	into.draws = table.draws;
	into.samples = look.samples;

	bool fine = steps_room ( state.on, into.marks, into.marks_room, static_cast < int64_t > ( table.rows ) * 4, GPU_BUFFER_STORAGE, "culling marks" ) && steps_room ( state.on, into.sums, into.sums_room, static_cast < int64_t > ( cells + steps_groups ( cells, SIFT_GROUP ) + 1 + table.families.count ( ) ) * 16, GPU_BUFFER_STORAGE, "culling sums" );

	fine = fine && steps_room ( state.on, into.args, into.args_room, static_cast < int64_t > ( table.draws ) * ( parts + 1 ) * SIFT_ARGS_BYTES, GPU_BUFFER_STORAGE | GPU_BUFFER_INDIRECT, "culling draws" ) && steps_room ( state.on, into.list, into.list_room, static_cast < int64_t > ( table.rows ) * parts * 4, GPU_BUFFER_STORAGE | GPU_BUFFER_VERTEX, "culling list" );
	fine = fine && steps_room ( state.on, into.shown, into.shown_room, static_cast < int64_t > ( rooms ) * 4, GPU_BUFFER_STORAGE, "culling memory" ) && steps_room ( state.on, into.counts, into.counts_room, SIFT_COUNTS * 4, GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE, "culling counts" );

	if ( !fine )
		return false;

	into.fresh = into.fresh || shown != into.shown_room;
	into.pyramid = pyramid;
	sifting_knobs ( look, pyramid, knobs );
	knobs.rows = static_cast < uint32_t > ( table.rows );
	knobs.fresh = into.fresh ? 1u : 0u;

	uint8_t* room = instances_take ( state.on, state.knobs, sizeof ( knobs ), into.knobs_at );

	if ( !room )
		return false;

	stock::bytes_copy ( room, &knobs, sizeof ( knobs ) );

	return true;

}

bool graphics::sifting_run ( sift_state& state, gpu::commands list, sift_view& into, sift_step step, sift_part part, int32_t groups ) {

	const uint32_t bits [ static_cast < int32_t > ( sift_part::COUNT ) ] = { 16u, 64u, 32u, 32u };
	const sift_table& table = *into.table;
	uint32_t at = static_cast < uint32_t > ( part );
	uint32_t cells = static_cast < uint32_t > ( steps_groups ( into.rows, SIFT_GROUP ) );
	uint32_t blocks = static_cast < uint32_t > ( steps_groups ( cells, SIFT_GROUP ) );
	uint32_t rows = static_cast < uint32_t > ( into.rows );
	uint32_t draws = static_cast < uint32_t > ( into.draws );
	uint32_t push [ SIFT_PUSH_BYTES / 4 ] = { bits [ at ], part == sift_part::NEARBY ? 2u : 0u, rows, draws, at * draws * 5u, at * rows, cells, cells + blocks + 1u, static_cast < uint32_t > ( table.families.count ( ) ), cells, blocks, static_cast < uint32_t > ( table.packed ) };
	eclipse_bound bound [ ECLIPSE_SLOTS ];

	if ( step == sift_step::FIRST || step == sift_step::SECOND ) {

		const eclipse_bound given [ 4 ] = { table.rows_from, table.spots_from, table.order_from, table.about_from };
		const gpu::buffer all [ 5 ] = { state.knobs.buffer, into.shown, into.marks, into.counts, into.pyramid ? into.pyramid->cells : into.sums };

		for ( int32_t i = 0; i < 9; i++ ) {

			if ( i < 4 )
				bound [ i ] = given [ i ];
			else
				bound [ i ].data = all [ i - 4 ];

		}

		bound [ 4 ].offset = into.knobs_at;
		bound [ 4 ].size = sizeof ( sift_knobs );

	} else {

		eclipse_bound all [ 6 ] = { { into.marks }, { into.sums }, table.about_from, { into.args }, table.order_from, { into.list } };
		int32_t from = step == sift_step::GATHER_AGAIN || step == sift_step::TOTAL ? 1 : step == sift_step::PLACE ? 3 : 0;

		for ( int32_t i = 0; i + from < 6; i++ )
			bound [ i ] = all [ i + from ];

	}

	return steps_run ( state.steps [ static_cast < int32_t > ( step ) ], list, bound, push, groups );

}

bool graphics::sifting_gather ( sift_state& state, gpu::commands list, sift_view& into, sift_part part ) {

	int32_t cells = steps_groups ( into.rows, SIFT_GROUP );
	int32_t blocks = steps_groups ( cells, SIFT_GROUP );
	bool fine = sifting_run ( state, list, into, sift_step::GATHER, part, blocks ) && sifting_run ( state, list, into, sift_step::GATHER_AGAIN, part, steps_groups ( blocks, SIFT_GROUP ) ) && sifting_run ( state, list, into, sift_step::TOTAL, part, 1 );

	fine = fine && sifting_run ( state, list, into, sift_step::SHARE, part, steps_groups ( into.table->families.count ( ), SIFT_GROUP ) );

	return fine && sifting_run ( state, list, into, sift_step::PLACE, part, 1 ) && sifting_run ( state, list, into, sift_step::WRITE, part, blocks );

}

bool graphics::sifting_copy ( sift_state& state, gpu::commands list, sift_view& into, sift_part part, const eclipse_bound& made, gpu::buffer placed ) {

	uint32_t at = static_cast < uint32_t > ( part );
	uint32_t rows = static_cast < uint32_t > ( into.rows );
	uint32_t draws = static_cast < uint32_t > ( into.draws );
	uint32_t packed = static_cast < uint32_t > ( into.table->packed );
	const uint32_t push [ SIFT_PUSH_BYTES / 4 ] = { 0u, 0u, rows, packed, at * draws * 5u, at * rows };
	const eclipse_bound bound [ 4 ] = { { into.list }, { into.args }, made, { placed } };

	return steps_run ( state.steps [ static_cast < int32_t > ( sift_step::COPY ) ], list, bound, push, steps_groups ( into.rows, SIFT_GROUP ) );

}

bool graphics::sifting_first ( sift_state& state, gpu::commands list, sift_view& into ) {

	return sifting_run ( state, list, into, sift_step::FIRST, sift_part::FIRST, steps_groups ( into.rows, SIFT_GROUP ) ) && sifting_gather ( state, list, into, sift_part::FIRST );

}

bool graphics::sifting_second ( sift_state& state, gpu::commands list, sift_view& into, bool nearby ) {

	uint32_t counts [ SIFT_COUNTS ] = { static_cast < uint32_t > ( into.rows ) };
	bool fine = gpu::upload_to_buffer ( list, into.counts, 0, counts, sizeof ( counts ) ) && sifting_run ( state, list, into, sift_step::SECOND, sift_part::ALL, steps_groups ( into.rows, SIFT_GROUP ) ) && sifting_gather ( state, list, into, sift_part::ALL );

	into.fresh = false;

	return fine && ( !nearby || sifting_gather ( state, list, into, sift_part::NEARBY ) );

}

void graphics::sifting_told ( gpu::device on, gpu::commands list, sift_view& into ) {

	if ( into.waiting ) {

		if ( gpu::frame_number ( on ) <= into.asked + GPU_FRAMES_IN_FLIGHT )
			return;

		gpu::read ( on, into.back, 0, 0, into.told, sizeof ( into.told ) );
		into.waiting = false;

	}

	if ( !into.back.value ) {

		gpu::buffer_desc desc;

		desc.size = SIFT_COUNTS * 4;
		desc.uses = GPU_BUFFER_COPY_TARGET;
		desc.memory = gpu::memory_kind::READBACK;
		desc.name = "culling counts read";
		into.back = gpu::buffer_make ( on, desc );

	}

	into.asked = gpu::frame_number ( on );
	into.waiting = into.back.value && gpu::copy_buffer ( list, into.counts, 0, into.back, 0, SIFT_COUNTS * 4 );

}

bool graphics::sifting_draw ( gpu::device on, gpu::commands list, const sift_view& from, const standing_view& view, const standing_store& store, const float* constants, sift_part part, bool noted ) {

	float data [ STANDING_MESH_DRAW_DATA / 4 ] = { };
	int64_t at = static_cast < int64_t > ( part );
	bool deep = part == sift_part::FIRST || part == sift_part::ADDED;
	bool many = gpu::device_features ( on ).multi_draw_indirect;
	bool fine = true;

	standing_constants ( view, constants, data );

	for ( const sift_run& run : from.table->runs ) {

		if ( ( deep && !run.wall ) || ( noted && run.material < 0 && run.wall ) )
			continue;

		gpu::pipeline pipeline = run.material < 0 ? view.shared_pipeline : ( *view.pipelines ) [ run.material ];
		gpu::bind_set look = run.material < 0 ? view.shared : ( *view.materials ) [ run.material ];
		int64_t first = ( at * from.draws + run.first ) * SIFT_ARGS_BYTES;

		if ( !look.value || !pipeline.value )
			return false;

		fine = fine && gpu::pipeline_set ( list, pipeline ) && gpu::draw_data ( list, data, STANDING_MESH_DRAW_DATA ) && ( deep || gpu::bind_set_use ( list, 1, view.lamps ) ) && gpu::bind_set_use ( list, 2, look ) && gpu::bind_set_use ( list, 3, store.set );
		fine = fine && gpu::vertices_set ( list, 0, view.points, 0 ) && gpu::vertices_set ( list, 1, from.list, at * from.rows * 4 ) && gpu::indices_set ( list, view.indices, 0, true );

		for ( int32_t d = 0; fine && d < ( many ? 1 : run.count ); d++ )
			fine = gpu::draw_indirect ( list, from.args, first + d * SIFT_ARGS_BYTES, many ? run.count : 1, SIFT_ARGS_BYTES, true );

	}

	return fine;

}