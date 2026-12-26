#include "graphics/traced/sprouting/sprouting.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::sprout_push_source =
	"[draw] uniform sprout {\n"
	"\tuint count;\n"
	"\tuint points;\n"
	"\tuint corners;\n"
	"\tuint shift;\n"
	"\tuint triangles;\n"
	"\tuint nodes;\n"
	"\tuint below;\n"
	"\tuint below_count;\n"
	"}\n"
	"\n"
	"uint sprout_ordered ( float value ) {\n"
	"\tuint bits = as_uint ( value );\n"
	"\treturn ( bits >> 31u ) != 0u ? ~bits : bits | 2147483648u;\n"
	"}\n"
	"\n"
	"float sprout_plain ( uint bits ) {\n"
	"\treturn as_float ( ( bits >> 31u ) != 0u ? bits & 2147483647u : ~bits );\n"
	"}\n"
	"\n";

constinit const graphics::sprout_maker graphics::sprout_makers [ static_cast < int32_t > ( sprout_step::COUNT ) ] = {
	{
		"[pass] buffer < uint2 > sprout_points;\n"
		"[pass] buffer < uint > sprout_corners;\n"
		"[pass] rw_buffer < float4 > sprout_boxes;\n"
		"[pass] rw_buffer < uint > sprout_bounds;\n"
		"\n"
		"float3 sprout_point ( uint corner ) {\n"
		"\tuint at = sprout.points + sprout_corners [ corner ] * 7u;\n"
		"\treturn as_float ( uint3 ( sprout_points [ at ], sprout_points [ at + 1u ].x ) );\n"
		"}\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_triangles ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x + thread.y * 2097152u;\n"
		"\tif ( at >= sprout.count )\n"
		"\t\treturn;\n"
		"\tuint corner = sprout.corners + at * 3u;\n"
		"\tfloat3 a = sprout_point ( corner );\n"
		"\tfloat3 b = sprout_point ( corner + 1u );\n"
		"\tfloat3 c = sprout_point ( corner + 2u );\n"
		"\tfloat3 low = min ( a, min ( b, c ) );\n"
		"\tfloat3 high = max ( a, max ( b, c ) );\n"
		"\tfloat3 middle = ( low + high ) * 0.5;\n"
		"\tsprout_boxes [ at * 2u ] = float4 ( low, 0.0 );\n"
		"\tsprout_boxes [ at * 2u + 1u ] = float4 ( high, 0.0 );\n"
		"\tuint3 seen = uint3 ( sprout_ordered ( middle.x ), sprout_ordered ( middle.y ), sprout_ordered ( middle.z ) );\n"
		"\tatomic_max ( sprout_bounds [ 0 ], ~seen.x );\n"
		"\tatomic_max ( sprout_bounds [ 1 ], ~seen.y );\n"
		"\tatomic_max ( sprout_bounds [ 2 ], ~seen.z );\n"
		"\tatomic_max ( sprout_bounds [ 3 ], seen.x );\n"
		"\tatomic_max ( sprout_bounds [ 4 ], seen.y );\n"
		"\tatomic_max ( sprout_bounds [ 5 ], seen.z );\n"
		"}\n",
		"sprout_triangles", { "sprout_points", "sprout_corners", "sprout_boxes", "sprout_bounds" }, 4
	},
	{
		"[pass] buffer < float4 > sprout_places;\n"
		"[pass] buffer < float4 > sprout_cells;\n"
		"[pass] rw_buffer < float4 > sprout_boxes;\n"
		"[pass] rw_buffer < uint > sprout_bounds;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_things ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x;\n"
		"\tif ( at >= sprout.count )\n"
		"\t\treturn;\n"
		"\tfloat4 first = sprout_places [ at * 4u ];\n"
		"\tfloat4 second = sprout_places [ at * 4u + 1u ];\n"
		"\tfloat4 third = sprout_places [ at * 4u + 2u ];\n"
		"\tuint root = as_uint ( sprout_places [ at * 4u + 3u ].x );\n"
		"\tuint4 below = as_uint ( sprout_cells [ root + 6u ] );\n"
		"\tfloat3 low = float3 ( 1e30 );\n"
		"\tfloat3 high = float3 ( -1e30 );\n"
		"\tfor ( uint c = 0u; c < 4u; c++ ) {\n"
		"\t\tif ( below [ c ] == 4294967295u )\n"
		"\t\t\tcontinue;\n"
		"\t\tlow = min ( low, float3 ( sprout_cells [ root ] [ c ], sprout_cells [ root + 1u ] [ c ], sprout_cells [ root + 2u ] [ c ] ) );\n"
		"\t\thigh = max ( high, float3 ( sprout_cells [ root + 3u ] [ c ], sprout_cells [ root + 4u ] [ c ], sprout_cells [ root + 5u ] [ c ] ) );\n"
		"\t}\n"
		"\tfloat4 middle = float4 ( ( low + high ) * 0.5, 1.0 );\n"
		"\tfloat3 half = ( high - low ) * 0.5;\n"
		"\tfloat3 placed = float3 ( dot ( first, middle ), dot ( second, middle ), dot ( third, middle ) );\n"
		"\tfloat3 reach = float3 ( dot ( abs ( first.xyz ), half ), dot ( abs ( second.xyz ), half ), dot ( abs ( third.xyz ), half ) );\n"
		"\treach = reach * 1.00001 + ( abs ( placed ) + 1.0 ) * 0.000001;\n"
		"\tsprout_boxes [ at * 2u ] = float4 ( placed - reach, 0.0 );\n"
		"\tsprout_boxes [ at * 2u + 1u ] = float4 ( placed + reach, 0.0 );\n"
		"\tuint3 seen = uint3 ( sprout_ordered ( placed.x ), sprout_ordered ( placed.y ), sprout_ordered ( placed.z ) );\n"
		"\tatomic_max ( sprout_bounds [ 0 ], ~seen.x );\n"
		"\tatomic_max ( sprout_bounds [ 1 ], ~seen.y );\n"
		"\tatomic_max ( sprout_bounds [ 2 ], ~seen.z );\n"
		"\tatomic_max ( sprout_bounds [ 3 ], seen.x );\n"
		"\tatomic_max ( sprout_bounds [ 4 ], seen.y );\n"
		"\tatomic_max ( sprout_bounds [ 5 ], seen.z );\n"
		"}\n",
		"sprout_things", { "sprout_places", "sprout_cells", "sprout_boxes", "sprout_bounds" }, 4
	},
	{
		"[pass] buffer < float4 > sprout_boxes;\n"
		"[pass] buffer < uint > sprout_bounds;\n"
		"[pass] rw_buffer < uint2 > sprout_keys;\n"
		"\n"
		"uint sprout_apart ( uint value ) {\n"
		"\tuint wide = value & 1023u;\n"
		"\twide = ( wide | ( wide << 16u ) ) & 50331903u;\n"
		"\twide = ( wide | ( wide << 8u ) ) & 50393103u;\n"
		"\twide = ( wide | ( wide << 4u ) ) & 51130563u;\n"
		"\treturn ( wide | ( wide << 2u ) ) & 153391689u;\n"
		"}\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_name ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x + thread.y * 2097152u;\n"
		"\tif ( at >= sprout.count )\n"
		"\t\treturn;\n"
		"\tfloat3 low = float3 ( sprout_plain ( ~sprout_bounds [ 0 ] ), sprout_plain ( ~sprout_bounds [ 1 ] ), sprout_plain ( ~sprout_bounds [ 2 ] ) );\n"
		"\tfloat3 high = float3 ( sprout_plain ( sprout_bounds [ 3 ] ), sprout_plain ( sprout_bounds [ 4 ] ), sprout_plain ( sprout_bounds [ 5 ] ) );\n"
		"\tfloat wide = max ( max ( high.x - low.x, high.y - low.y ), max ( high.z - low.z, 0.0000000001 ) );\n"
		"\tfloat3 middle = ( sprout_boxes [ at * 2u ].xyz + sprout_boxes [ at * 2u + 1u ].xyz ) * 0.5;\n"
		"\tuint3 steps = uint3 ( clamp ( ( middle - low ) / wide * 1024.0, float3 ( 0.0 ), float3 ( 1023.0 ) ) );\n"
		"\tsprout_keys [ at ] = uint2 ( ( sprout_apart ( steps.x ) << 2u ) | ( sprout_apart ( steps.y ) << 1u ) | sprout_apart ( steps.z ), at );\n"
		"}\n",
		"sprout_name", { "sprout_boxes", "sprout_bounds", "sprout_keys" }, 3
	},
	{
		"[pass] buffer < uint2 > sprout_keys;\n"
		"[pass] rw_buffer < uint2 > sprout_sorted;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_rank ( uint3 thread : thread_id ) {\n"
		"\tif ( thread.x >= sprout.count )\n"
		"\t\treturn;\n"
		"\tuint2 own = sprout_keys [ thread.x ];\n"
		"\tuint before = 0u;\n"
		"\tfor ( uint i = 0u; i < sprout.count; i++ ) {\n"
		"\t\tuint other = sprout_keys [ i ].x;\n"
		"\t\tif ( other < own.x || ( other == own.x && i < thread.x ) )\n"
		"\t\t\tbefore++;\n"
		"\t}\n"
		"\tsprout_sorted [ before ] = own;\n"
		"}\n",
		"sprout_rank", { "sprout_keys", "sprout_sorted" }, 2
	},
	{
		"[pass] buffer < uint2 > sprout_keys;\n"
		"[pass] rw_buffer < uint > sprout_counts;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_digits ( uint3 thread : thread_id ) {\n"
		"\tuint blocks = ( sprout.count + 63u ) / 64u;\n"
		"\tif ( thread.x >= blocks )\n"
		"\t\treturn;\n"
		"\tuint seen [ 16 ];\n"
		"\tfor ( uint d = 0u; d < 16u; d++ )\n"
		"\t\tseen [ d ] = 0u;\n"
		"\tuint end = min ( thread.x * 64u + 64u, sprout.count );\n"
		"\tfor ( uint i = thread.x * 64u; i < end; i++ ) {\n"
		"\t\tuint digit = ( sprout_keys [ i ].x >> sprout.shift ) & 15u;\n"
		"\t\tseen [ digit ] = seen [ digit ] + 1u;\n"
		"\t}\n"
		"\tfor ( uint k = 0u; k < 16u; k++ )\n"
		"\t\tsprout_counts [ k * blocks + thread.x ] = seen [ k ];\n"
		"}\n",
		"sprout_digits", { "sprout_keys", "sprout_counts" }, 2
	},
	{
		"[pass] buffer < uint > sprout_counts;\n"
		"[pass] rw_buffer < uint > sprout_sums;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_sum ( uint3 thread : thread_id ) {\n"
		"\tuint all = ( sprout.count + 63u ) / 64u * 16u;\n"
		"\tif ( thread.x * 512u >= all )\n"
		"\t\treturn;\n"
		"\tuint total = 0u;\n"
		"\tuint end = min ( thread.x * 512u + 512u, all );\n"
		"\tfor ( uint i = thread.x * 512u; i < end; i++ )\n"
		"\t\ttotal += sprout_counts [ i ];\n"
		"\tsprout_sums [ thread.x ] = total;\n"
		"}\n",
		"sprout_sum", { "sprout_counts", "sprout_sums" }, 2
	},
	{
		"[pass] rw_buffer < uint > sprout_sums;\n"
		"\n"
		"compute ( 1, 1, 1 ) void sprout_top ( uint3 thread : thread_id ) {\n"
		"\tuint all = ( ( sprout.count + 63u ) / 64u * 16u + 511u ) / 512u;\n"
		"\tuint total = 0u;\n"
		"\tfor ( uint i = 0u; i < all; i++ ) {\n"
		"\t\tuint own = sprout_sums [ i ];\n"
		"\t\tsprout_sums [ i ] = total;\n"
		"\t\ttotal += own;\n"
		"\t}\n"
		"}\n",
		"sprout_top", { "sprout_sums" }, 1
	},
	{
		"[pass] buffer < uint > sprout_sums;\n"
		"[pass] rw_buffer < uint > sprout_counts;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_spread ( uint3 thread : thread_id ) {\n"
		"\tuint all = ( sprout.count + 63u ) / 64u * 16u;\n"
		"\tif ( thread.x * 512u >= all )\n"
		"\t\treturn;\n"
		"\tuint total = sprout_sums [ thread.x ];\n"
		"\tuint end = min ( thread.x * 512u + 512u, all );\n"
		"\tfor ( uint i = thread.x * 512u; i < end; i++ ) {\n"
		"\t\tuint own = sprout_counts [ i ];\n"
		"\t\tsprout_counts [ i ] = total;\n"
		"\t\ttotal += own;\n"
		"\t}\n"
		"}\n",
		"sprout_spread", { "sprout_sums", "sprout_counts" }, 2
	},
	{
		"[pass] buffer < uint2 > sprout_keys;\n"
		"[pass] buffer < uint > sprout_counts;\n"
		"[pass] rw_buffer < uint2 > sprout_sorted;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_scatter ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x + thread.y * 2097152u;\n"
		"\tif ( at >= sprout.count )\n"
		"\t\treturn;\n"
		"\tuint2 own = sprout_keys [ at ];\n"
		"\tuint digit = ( own.x >> sprout.shift ) & 15u;\n"
		"\tuint block = at / 64u;\n"
		"\tuint into = sprout_counts [ digit * ( ( sprout.count + 63u ) / 64u ) + block ];\n"
		"\tfor ( uint i = block * 64u; i < at; i++ )\n"
		"\t\tif ( ( ( sprout_keys [ i ].x >> sprout.shift ) & 15u ) == digit )\n"
		"\t\t\tinto++;\n"
		"\tsprout_sorted [ into ] = own;\n"
		"}\n",
		"sprout_scatter", { "sprout_keys", "sprout_counts", "sprout_sorted" }, 3
	},
	{
		"[pass] buffer < uint4 > sprout_cells;\n"
		"[pass] rw_buffer < uint2 > sprout_sorted;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_again ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x + thread.y * 2097152u;\n"
		"\tif ( at < sprout.count )\n"
		"\t\tsprout_sorted [ at ] = uint2 ( 0u, sprout_cells [ sprout.triangles + at * 3u ].w );\n"
		"}\n",
		"sprout_again", { "sprout_cells", "sprout_sorted" }, 2
	},
	{
		"[pass] buffer < uint2 > sprout_points;\n"
		"[pass] buffer < uint > sprout_corners;\n"
		"[pass] buffer < uint2 > sprout_sorted;\n"
		"[pass] rw_buffer < uint4 > sprout_cells;\n"
		"\n"
		"float3 sprout_point ( uint corner ) {\n"
		"\tuint at = sprout.points + sprout_corners [ corner ] * 7u;\n"
		"\treturn as_float ( uint3 ( sprout_points [ at ], sprout_points [ at + 1u ].x ) );\n"
		"}\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_lay ( uint3 thread : thread_id ) {\n"
		"\tuint at = thread.x + thread.y * 2097152u;\n"
		"\tif ( at >= sprout.count )\n"
		"\t\treturn;\n"
		"\tuint triangle = sprout_sorted [ at ].y;\n"
		"\tuint corner = sprout.corners + triangle * 3u;\n"
		"\tfloat3 first = sprout_point ( corner );\n"
		"\tuint into = sprout.triangles + at * 3u;\n"
		"\tsprout_cells [ into ] = uint4 ( as_uint ( first ), triangle );\n"
		"\tsprout_cells [ into + 1u ] = uint4 ( as_uint ( sprout_point ( corner + 1u ) - first ), 0u );\n"
		"\tsprout_cells [ into + 2u ] = uint4 ( as_uint ( sprout_point ( corner + 2u ) - first ), 0u );\n"
		"}\n",
		"sprout_lay", { "sprout_points", "sprout_corners", "sprout_sorted", "sprout_cells" }, 4
	},
	{
		"[pass] buffer < float4 > sprout_boxes;\n"
		"[pass] buffer < uint2 > sprout_sorted;\n"
		"[pass] rw_buffer < uint4 > sprout_cells;\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_leaves ( uint3 thread : thread_id ) {\n"
		"\tuint each = sprout.triangles != 0u ? 4u : 1u;\n"
		"\tif ( thread.x * each * 4u >= sprout.count )\n"
		"\t\treturn;\n"
		"\tfloat3 lows [ 4 ];\n"
		"\tfloat3 highs [ 4 ];\n"
		"\tuint below [ 4 ];\n"
		"\tfor ( uint c = 0u; c < 4u; c++ ) {\n"
		"\t\tuint first = ( thread.x * 4u + c ) * each;\n"
		"\t\tuint end = min ( first + each, sprout.count );\n"
		"\t\tfloat3 low = float3 ( 1e30 );\n"
		"\t\tfloat3 high = float3 ( -1e30 );\n"
		"\t\tfor ( uint i = first; i < end; i++ ) {\n"
		"\t\t\tuint from = sprout_sorted [ i ].y * 2u;\n"
		"\t\t\tlow = min ( low, sprout_boxes [ from ].xyz );\n"
		"\t\t\thigh = max ( high, sprout_boxes [ from + 1u ].xyz );\n"
		"\t\t}\n"
		"\t\tlows [ c ] = low;\n"
		"\t\thighs [ c ] = high;\n"
		"\t\tif ( first >= sprout.count )\n"
		"\t\t\tbelow [ c ] = 4294967295u;\n"
		"\t\telse if ( each == 1u )\n"
		"\t\t\tbelow [ c ] = 2147483648u | sprout_sorted [ first ].y;\n"
		"\t\telse\n"
		"\t\t\tbelow [ c ] = 2147483648u | ( ( end - first - 1u ) << 29u ) | ( sprout.triangles + first * 3u );\n"
		"\t}\n"
		"\tuint into = sprout.nodes + thread.x * 7u;\n"
		"\tsprout_cells [ into ] = as_uint ( float4 ( lows [ 0 ].x, lows [ 1 ].x, lows [ 2 ].x, lows [ 3 ].x ) );\n"
		"\tsprout_cells [ into + 1u ] = as_uint ( float4 ( lows [ 0 ].y, lows [ 1 ].y, lows [ 2 ].y, lows [ 3 ].y ) );\n"
		"\tsprout_cells [ into + 2u ] = as_uint ( float4 ( lows [ 0 ].z, lows [ 1 ].z, lows [ 2 ].z, lows [ 3 ].z ) );\n"
		"\tsprout_cells [ into + 3u ] = as_uint ( float4 ( highs [ 0 ].x, highs [ 1 ].x, highs [ 2 ].x, highs [ 3 ].x ) );\n"
		"\tsprout_cells [ into + 4u ] = as_uint ( float4 ( highs [ 0 ].y, highs [ 1 ].y, highs [ 2 ].y, highs [ 3 ].y ) );\n"
		"\tsprout_cells [ into + 5u ] = as_uint ( float4 ( highs [ 0 ].z, highs [ 1 ].z, highs [ 2 ].z, highs [ 3 ].z ) );\n"
		"\tsprout_cells [ into + 6u ] = uint4 ( below [ 0 ], below [ 1 ], below [ 2 ], below [ 3 ] );\n"
		"}\n",
		"sprout_leaves", { "sprout_boxes", "sprout_sorted", "sprout_cells" }, 3
	},
	{
		"[pass] rw_buffer < uint4 > sprout_cells;\n"
		"\n"
		"float sprout_least ( uint at ) {\n"
		"\tfloat4 four = as_float ( sprout_cells [ at ] );\n"
		"\treturn min ( min ( four.x, four.y ), min ( four.z, four.w ) );\n"
		"}\n"
		"\n"
		"float sprout_most ( uint at ) {\n"
		"\tfloat4 four = as_float ( sprout_cells [ at ] );\n"
		"\treturn max ( max ( four.x, four.y ), max ( four.z, four.w ) );\n"
		"}\n"
		"\n"
		"compute ( 64, 1, 1 ) void sprout_join ( uint3 thread : thread_id ) {\n"
		"\tif ( thread.x * 4u >= sprout.below_count )\n"
		"\t\treturn;\n"
		"\tfloat3 lows [ 4 ];\n"
		"\tfloat3 highs [ 4 ];\n"
		"\tuint below [ 4 ];\n"
		"\tfor ( uint c = 0u; c < 4u; c++ ) {\n"
		"\t\tuint from = sprout.below + ( thread.x * 4u + c ) * 7u;\n"
		"\t\tlows [ c ] = float3 ( 1e30 );\n"
		"\t\thighs [ c ] = float3 ( -1e30 );\n"
		"\t\tbelow [ c ] = 4294967295u;\n"
		"\t\tif ( thread.x * 4u + c < sprout.below_count ) {\n"
		"\t\t\tlows [ c ] = float3 ( sprout_least ( from ), sprout_least ( from + 1u ), sprout_least ( from + 2u ) );\n"
		"\t\t\thighs [ c ] = float3 ( sprout_most ( from + 3u ), sprout_most ( from + 4u ), sprout_most ( from + 5u ) );\n"
		"\t\t\tbelow [ c ] = from;\n"
		"\t\t}\n"
		"\t}\n"
		"\tuint into = sprout.nodes + thread.x * 7u;\n"
		"\tsprout_cells [ into ] = as_uint ( float4 ( lows [ 0 ].x, lows [ 1 ].x, lows [ 2 ].x, lows [ 3 ].x ) );\n"
		"\tsprout_cells [ into + 1u ] = as_uint ( float4 ( lows [ 0 ].y, lows [ 1 ].y, lows [ 2 ].y, lows [ 3 ].y ) );\n"
		"\tsprout_cells [ into + 2u ] = as_uint ( float4 ( lows [ 0 ].z, lows [ 1 ].z, lows [ 2 ].z, lows [ 3 ].z ) );\n"
		"\tsprout_cells [ into + 3u ] = as_uint ( float4 ( highs [ 0 ].x, highs [ 1 ].x, highs [ 2 ].x, highs [ 3 ].x ) );\n"
		"\tsprout_cells [ into + 4u ] = as_uint ( float4 ( highs [ 0 ].y, highs [ 1 ].y, highs [ 2 ].y, highs [ 3 ].y ) );\n"
		"\tsprout_cells [ into + 5u ] = as_uint ( float4 ( highs [ 0 ].z, highs [ 1 ].z, highs [ 2 ].z, highs [ 3 ].z ) );\n"
		"\tsprout_cells [ into + 6u ] = uint4 ( below [ 0 ], below [ 1 ], below [ 2 ], below [ 3 ] );\n"
		"}\n",
		"sprout_join", { "sprout_cells" }, 1
	}
};

bool graphics::sprouting_begin ( eclipse_step* steps, gpu::device on, stock::text& problem ) {

	for ( int32_t i = 0; i < static_cast < int32_t > ( sprout_step::COUNT ); i++ ) {

		const sprout_maker& one = sprout_makers [ i ];
		stock::text source = stock::writer ( ).add ( sprout_push_source ).add ( one.source ).take ( );

		if ( !steps_begin ( steps [ i ], on, source.get ( ), one.entry, one.names, one.count, sizeof ( sprout_push ), problem ) )
			return false;

	}

	return true;

}