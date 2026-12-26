#include "graphics/eclipsing/chipping/chipping.h"
#include "graphics/eclipsing/sifting/sifting.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::chip_push_source =
	"[draw] uniform flake_push {\n"
	"\tfloat4 deep;\n"
	"\tfloat4 lens;\n"
	"\tuint4 part;\n"
	"\tuint4 room;\n"
	"}\n"
	"\n";

constinit const char* const graphics::chip_draws_source =
	"[pass] buffer < float4 > flake_draws;\n"
	"\n"
	"float3 flake_point ( uint draw, float3 at ) {\n"
	"\tfloat4 from = float4 ( at, 1.0 );\n"
	"\treturn float3 ( dot ( flake_draws [ draw * 6u ], from ), dot ( flake_draws [ draw * 6u + 1u ], from ), dot ( flake_draws [ draw * 6u + 2u ], from ) );\n"
	"}\n"
	"\n"
	"float flake_allowed ( uint draw, float4 ball ) {\n"
	"\tfloat2 wide = flake_draws [ draw * 6u + 3u ].xy;\n"
	"\tfloat away = dot ( flake_push.deep.xyz, flake_point ( draw, ball.xyz ) ) + flake_push.deep.w - flake_push.lens.x * ball.w * wide.x;\n"
	"\treturn max ( away, 0.0 ) * flake_push.lens.y / wide.x;\n"
	"}\n"
	"\n";

constinit const char* const graphics::chip_view_source =
	"[pass] buffer < float4 > sift_knobs;\n"
	"\n"
	"bool flake_in_view ( float3 middle, float radius ) {\n"
	"\tfor ( uint p = 4u; p < 10u; p++ ) {\n"
	"\t\tfloat4 plane = sift_knobs [ p ];\n"
	"\t\tif ( dot ( plane.xyz, middle ) + plane.w < -radius * 1.0001 )\n"
	"\t\t\treturn false;\n"
	"\t}\n"
	"\treturn true;\n"
	"}\n"
	"\n";

constinit const char* const graphics::chip_look_source =
	"[pass] buffer < float4 > flake_chunks;\n"
	"[pass] rw_buffer < uint4 > flake_queue;\n"
	"[pass] rw_buffer < uint > flake_heads;\n"
	"\n"
	"compute ( 64, 1, 1 ) void flake_look ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= flake_push.part.y )\n"
	"\t\treturn;\n"
	"\tuint draw = 0u;\n"
	"\tuint last = flake_push.part.x - 1u;\n"
	"\twhile ( draw < last ) {\n"
	"\t\tuint middle = ( draw + last + 1u ) / 2u;\n"
	"\t\tif ( as_uint ( flake_draws [ middle * 6u + 5u ].x ) <= thread.x )\n"
	"\t\t\tdraw = middle;\n"
	"\t\telse\n"
	"\t\t\tlast = middle - 1u;\n"
	"\t}\n"
	"\tuint4 about = as_uint ( flake_draws [ draw * 6u + 4u ] );\n"
	"\tuint4 more = as_uint ( flake_draws [ draw * 6u + 5u ] );\n"
	"\tuint at = ( about.x + thread.x - more.x ) * 4u;\n"
	"\tfloat4 all = flake_chunks [ at ];\n"
	"\tfloat4 own = flake_chunks [ at + 1u ];\n"
	"\tfloat4 parent = flake_chunks [ at + 2u ];\n"
	"\tfloat4 ends = flake_chunks [ at + 3u ];\n"
	"\tfloat2 wide = flake_draws [ draw * 6u + 3u ].xy;\n"
	"\tfloat share = flake_push.lens.y / wide.x;\n"
	"\tfloat most = max ( dot ( flake_push.deep.xyz, flake_point ( draw, own.xyz ) ) + flake_push.deep.w + flake_push.lens.x * own.w * wide.y, 0.0 ) * share;\n"
	"\tfloat least = max ( dot ( flake_push.deep.xyz, flake_point ( draw, parent.xyz ) ) + flake_push.deep.w - flake_push.lens.x * parent.w * wide.y, 0.0 ) * share * flake_push.lens.w;\n"
	"\tif ( ends.x > most * flake_push.lens.z || ends.y <= least * 0.999 )\n"
	"\t\treturn;\n"
	"\tif ( !flake_in_view ( flake_point ( draw, all.xyz ), all.w * wide.y ) )\n"
	"\t\treturn;\n"
	"\tuint into = atomic_add ( flake_heads [ 10 ], 1u );\n"
	"\tuint first = as_uint ( ends.z );\n"
	"\tflake_queue [ into ] = uint4 ( draw, about.z + first, as_uint ( ends.w ), more.y + first );\n"
	"}\n";

constinit const char* const graphics::chip_fold_source =
	"[pass] rw_buffer < uint > flake_heads;\n"
	"\n"
	"compute ( 1, 1, 1 ) void flake_fold ( uint3 thread : thread_id ) {\n"
	"\tuint count = flake_heads [ 10 ];\n"
	"\tflake_heads [ 0 ] = min ( count, 32768u );\n"
	"\tflake_heads [ 1 ] = ( count + 32767u ) / 32768u;\n"
	"\tflake_heads [ 2 ] = 1u;\n"
	"\tflake_heads [ 9 ] = 0u;\n"
	"\tflake_heads [ 11 ] = 0u;\n"
	"}\n";

constinit const char* const graphics::chip_rows_source =
	"[pass] buffer < float4 > flake_rows;\n"
	"[pass] buffer < uint4 > flake_queue;\n"
	"[pass] rw_buffer < uint > flake_heads;\n"
	"\n";

constinit const char* const graphics::chip_tally_source =
	"compute ( 64, 1, 1 ) void flake_tally ( uint3 thread : thread_id ) {\n"
	"\tuint at = thread.y * 32768u + thread.x / 64u;\n"
	"\tif ( at >= flake_heads [ 10 ] )\n"
	"\t\treturn;\n"
	"\tuint4 from = flake_queue [ at ];\n"
	"\tif ( thread.x % 64u >= from.z )\n"
	"\t\treturn;\n"
	"\tuint row = ( from.y + thread.x % 64u ) * 5u;\n"
	"\tfloat4 middle = flake_rows [ row ];\n"
	"\tfloat4 half = flake_rows [ row + 1u ];\n"
	"\tif ( !flake_in_view ( flake_point ( from.x, middle.xyz ), length ( half.xyz ) * flake_draws [ from.x * 6u + 3u ].y ) )\n"
	"\t\treturn;\n"
	"\tfloat own = flake_allowed ( from.x, flake_rows [ row + 2u ] );\n"
	"\tfloat parent = flake_allowed ( from.x, flake_rows [ row + 3u ] );\n"
	"\tfloat2 errors = flake_rows [ row + 4u ].xy;\n"
	"\tfloat share = flake_push.lens.w;\n"
	"\tfor ( uint k = 0u; k < 24u; k++ ) {\n"
	"\t\tif ( errors.x <= own * share && errors.y > parent * share )\n"
	"\t\t\tatomic_add ( flake_heads [ 32u + k ], as_uint ( half.w ) );\n"
	"\t\tshare = max ( share * 1.41421356, 1.0 );\n"
	"\t}\n"
	"}\n";

constinit const char* const graphics::chip_settle_source =
	"[pass] rw_buffer < uint > flake_heads;\n"
	"\n"
	"compute ( 1, 1, 1 ) void flake_settle ( uint3 thread : thread_id ) {\n"
	"\tfloat share = flake_push.lens.w;\n"
	"\tuint k = 0u;\n"
	"\twhile ( k < 23u && flake_heads [ 32u + k ] > flake_push.part.w ) {\n"
	"\t\tshare = max ( share * 1.41421356, 1.0 );\n"
	"\t\tk++;\n"
	"\t}\n"
	"\tflake_heads [ 8 ] = as_uint ( share );\n"
	"\tflake_heads [ 13 ] = k;\n"
	"}\n";

constinit const char* const graphics::chip_pick_source =
	"[pass] rw_buffer < uint > flake_shown;\n"
	"[pass] rw_buffer < uint4 > flake_seen;\n"
	"[pass] rw_buffer < uint > flake_args;\n"
	"\n"
	"uint flake_screen ( float3 middle, float3 across, float3 up, float3 forward ) {\n"
	"\tfloat2 size = sift_knobs [ 15 ].xy;\n"
	"\tfloat2 low = size * 2.0;\n"
	"\tfloat2 high = -size;\n"
	"\tfloat near = 0.0;\n"
	"\tfloat back = 1.0;\n"
	"\tfor ( uint c = 0u; c < 8u; c++ ) {\n"
	"\t\tfloat3 at = middle + across * ( ( c & 1u ) != 0u ? 1.0 : -1.0 ) + up * ( ( c & 2u ) != 0u ? 1.0 : -1.0 ) + forward * ( ( c & 4u ) != 0u ? 1.0 : -1.0 );\n"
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
	"compute ( 64, 1, 1 ) void flake_pick ( uint3 thread : thread_id ) {\n"
	"\tuint at = thread.y * 32768u + thread.x / 64u;\n"
	"\tif ( at >= flake_heads [ 10 ] )\n"
	"\t\treturn;\n"
	"\tuint4 from = flake_queue [ at ];\n"
	"\tuint local = thread.x % 64u;\n"
	"\tif ( local >= from.z )\n"
	"\t\treturn;\n"
	"\tuint row = ( from.y + local ) * 5u;\n"
	"\tfloat share = as_float ( flake_heads [ 8 ] );\n"
	"\tfloat2 errors = flake_rows [ row + 4u ].xy;\n"
	"\tbool picked = errors.x <= flake_allowed ( from.x, flake_rows [ row + 2u ] ) * share && errors.y > flake_allowed ( from.x, flake_rows [ row + 3u ] ) * share;\n"
	"\tif ( !picked )\n"
	"\t\treturn;\n"
	"\tfloat4 middle = flake_rows [ row ];\n"
	"\tfloat4 half = flake_rows [ row + 1u ];\n"
	"\tfloat4 first = flake_draws [ from.x * 6u ];\n"
	"\tfloat4 second = flake_draws [ from.x * 6u + 1u ];\n"
	"\tfloat4 third = flake_draws [ from.x * 6u + 2u ];\n"
	"\tfloat3 placed = flake_point ( from.x, middle.xyz );\n"
	"\tuint corners = as_uint ( half.w );\n"
	"\tuint flags = flake_push.part.z;\n"
	"\tbool wall = as_uint ( flake_draws [ from.x * 6u + 4u ].y ) != 0u;\n"
	"\tuint shown = from.w + local;\n"
	"\tbool laid = wall && ( flags & 4u ) != 0u && ( ( flags & 2u ) != 0u || flake_shown [ shown ] != 0u );\n"
	"\tbool seen = flake_in_view ( placed, length ( half.xyz ) * flake_draws [ from.x * 6u + 3u ].y );\n"
	"\tif ( ( flags & 1u ) != 0u ) {\n"
	"\t\tif ( !laid || !seen )\n"
	"\t\t\treturn;\n"
	"\t} else {\n"
	"\t\tuint reason = seen ? flake_screen ( placed, float3 ( first.x, second.x, third.x ) * half.x, float3 ( first.y, second.y, third.y ) * half.y, float3 ( first.z, second.z, third.z ) * half.z ) : 2u;\n"
	"\t\tlaid = laid && seen;\n"
	"\t\tif ( ( flags & 8u ) != 0u )\n"
	"\t\t\tflake_shown [ shown ] = reason == 0u ? 1u : 0u;\n"
	"\t\tatomic_add ( flake_heads [ 16 ], 1u );\n"
	"\t\tif ( laid || reason == 0u ) {\n"
	"\t\t\tatomic_add ( flake_heads [ 20 ], 1u );\n"
	"\t\t\tatomic_add ( flake_heads [ 21 ], corners / 3u );\n"
	"\t\t} else {\n"
	"\t\t\tatomic_add ( flake_heads [ 15u + reason ], 1u );\n"
	"\t\t\tif ( reason >= 3u )\n"
	"\t\t\t\tatomic_add ( flake_heads [ 22 ], corners / 3u );\n"
	"\t\t}\n"
	"\t\tif ( laid || ( reason == 0u && wall && ( flags & 4u ) != 0u ) )\n"
	"\t\t\tatomic_add ( flake_heads [ 23 ], corners / 3u );\n"
	"\t\tif ( laid || reason != 0u )\n"
	"\t\t\treturn;\n"
	"\t}\n"
	"\tuint into = atomic_add ( flake_heads [ 11 ], 1u );\n"
	"\tuint offset = atomic_add ( flake_args [ ( flake_push.room.y * flake_push.part.x + from.x ) * 5u ], corners );\n"
	"\tif ( into < flake_push.room.x )\n"
	"\t\tflake_seen [ into ] = uint4 ( from.x, from.y + local, offset, 0u );\n"
	"}\n";

constinit const char* const graphics::chip_lay_source =
	"[pass] rw_buffer < uint > flake_heads;\n"
	"[pass] rw_buffer < uint > flake_args;\n"
	"\n"
	"compute ( 1, 1, 1 ) void flake_lay ( uint3 thread : thread_id ) {\n"
	"\tuint count = flake_heads [ 11 ];\n"
	"\tuint total = flake_heads [ 9 ];\n"
	"\tbool fits = count <= flake_push.room.x;\n"
	"\tfor ( uint d = 0u; d < flake_push.part.x; d++ ) {\n"
	"\t\tuint at = ( flake_push.room.y * flake_push.part.x + d ) * 5u;\n"
	"\t\tuint corners = flake_args [ at ];\n"
	"\t\tif ( !fits || total + corners > flake_push.part.w ) {\n"
	"\t\t\tatomic_add ( flake_heads [ 24 ], corners / 3u );\n"
	"\t\t\tcorners = 0u;\n"
	"\t\t\tflake_args [ at ] = 0u;\n"
	"\t\t}\n"
	"\t\tflake_args [ at + 2u ] = total;\n"
	"\t\ttotal += corners;\n"
	"\t}\n"
	"\tflake_heads [ 9 ] = total;\n"
	"\tcount = fits ? count : 0u;\n"
	"\tflake_heads [ 4 ] = min ( count, 32768u );\n"
	"\tflake_heads [ 5 ] = ( count + 32767u ) / 32768u;\n"
	"\tflake_heads [ 6 ] = 1u;\n"
	"\tflake_heads [ 11 ] = 0u;\n"
	"\tflake_heads [ 12 ] = count;\n"
	"}\n";

constinit const char* const graphics::chip_write_source =
	"[pass] buffer < float4 > flake_rows;\n"
	"[pass] buffer < uint > flake_corners;\n"
	"[pass] buffer < uint > flake_heads;\n"
	"[pass] buffer < uint4 > flake_seen;\n"
	"[pass] buffer < uint > flake_args;\n"
	"[pass] rw_buffer < uint > flake_indices;\n"
	"\n"
	"compute ( 128, 1, 1 ) void flake_write ( uint3 thread : thread_id ) {\n"
	"\tuint at = thread.y * 32768u + thread.x / 128u;\n"
	"\tif ( at >= flake_heads [ 12 ] )\n"
	"\t\treturn;\n"
	"\tuint4 from = flake_seen [ at ];\n"
	"\tuint corner = thread.x % 128u * 3u;\n"
	"\tuint args = ( flake_push.room.y * flake_push.part.x + from.x ) * 5u;\n"
	"\tif ( corner >= as_uint ( flake_rows [ from.y * 5u + 1u ].w ) || flake_args [ args ] == 0u )\n"
	"\t\treturn;\n"
	"\tuint into = flake_args [ args + 2u ] + from.z + corner;\n"
	"\tuint source = as_uint ( flake_draws [ from.x * 6u + 4u ].w ) + as_uint ( flake_rows [ from.y * 5u ].w ) + corner;\n"
	"\tfor ( uint k = 0u; k < 3u; k++ )\n"
	"\t\tflake_indices [ into + k ] = flake_corners [ source + k ];\n"
	"}\n";

bool graphics::chipping_begin ( eclipse_step* steps, gpu::device on, stock::text& problem ) {

	const char* const look [ 5 ] = { "flake_draws", "sift_knobs", "flake_chunks", "flake_queue", "flake_heads" };
	const char* const heads [ 2 ] = { "flake_heads", "flake_args" };
	const char* const pick [ 9 ] = { "flake_draws", "sift_knobs", "flake_rows", "flake_queue", "flake_heads", "flake_shown", "flake_seen", "flake_args", "sift_cells" };
	const char* const write [ 7 ] = { "flake_draws", "flake_rows", "flake_corners", "flake_heads", "flake_seen", "flake_args", "flake_indices" };
	const chip_maker makers [ static_cast < int32_t > ( chip_step::COUNT ) ] = {
		{ "flake_look", { chip_draws_source, chip_view_source, chip_look_source, "", "" }, look, 5 },
		{ "flake_fold", { chip_fold_source, "", "", "", "" }, heads, 1 },
		{ "flake_tally", { chip_draws_source, chip_view_source, chip_rows_source, chip_tally_source, "" }, pick, 5 },
		{ "flake_settle", { chip_settle_source, "", "", "", "" }, heads, 1 },
		{ "flake_pick", { chip_draws_source, chip_view_source, sift_screen_source, chip_rows_source, chip_pick_source }, pick, 9 },
		{ "flake_lay", { chip_lay_source, "", "", "", "" }, heads, 2 },
		{ "flake_write", { chip_draws_source, chip_write_source, "", "", "" }, write, 7 }
	};

	for ( int32_t i = 0; i < static_cast < int32_t > ( chip_step::COUNT ); i++ ) {

		stock::writer source;

		source.add ( chip_push_source );

		for ( const char* part : makers [ i ].parts )
			source.add ( part );

		if ( !steps_begin ( steps [ i ], on, source.get ( ), makers [ i ].entry, makers [ i ].names, makers [ i ].count, CHIP_PUSH_BYTES, problem ) )
			return false;

	}

	return true;

}