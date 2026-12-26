#include "graphics/traced/crowding/crowding.h"
#include "gpu/device/device.h"
#include "graphics/meshes/meshes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::crowding_source =
	"float3 crowd_lit ( uint at, float3 world, float3 n, float3 v, float a, float metal ) {\n"
	"\tfloat4 place = lamped_rows [ at ];\n"
	"\tfloat4 aim = lamped_rows [ at + 1u ];\n"
	"\tfloat4 made = lamped_rows [ at + 3u ];\n"
	"\tfloat4 tint = lamped_rows [ at + 4u ];\n"
	"\tfloat4 more = lamped_rows [ at + 5u ];\n"
	"\tfloat3 to_lamp = place.xyz - world;\n"
	"\tfloat gap = max ( length ( to_lamp ), 0.0001 );\n"
	"\tif ( gap >= place.w )\n"
	"\t\treturn float3 ( 0.0 );\n"
	"\tfloat3 l = to_lamp / gap;\n"
	"\tfloat wide = min ( more.z / gap, 1.0 );\n"
	"\tfloat facing = max ( ( dot ( n, l ) + wide * 0.5 ) / ( 1.0 + wide * 0.5 ), 0.0 );\n"
	"\tfloat reach = gap / place.w;\n"
	"\tfloat window = clamp ( 1.0 - reach * reach * reach * reach, 0.0, 1.0 );\n"
	"\tfloat fade = window * window;\n"
	"\tif ( more.x > 1.5 ) {\n"
	"\t\tfloat turned = aim.w < -1.5 ? 1.0 : max ( -dot ( l, aim.xyz ), 0.0 );\n"
	"\t\tfade *= more.w * turned / ( 3.14159265 * gap * gap + more.w );\n"
	"\t} else {\n"
	"\t\tfade = more.y > 0.5 ? fade / max ( gap * gap, 0.0001 ) : fade / ( 1.0 + 8.0 * reach * reach );\n"
	"\t\tif ( more.x > 0.5 )\n"
	"\t\t\tfade *= smoothstep ( aim.w, tint.w, -dot ( l, aim.xyz ) );\n"
	"\t}\n"
	"\tfloat3 h = normalize ( l + v + n * 0.0001 );\n"
	"\tfloat lean = max ( dot ( n, h ), 0.0 );\n"
	"\tfloat worn = min ( a + wide * 0.5, 1.0 );\n"
	"\tfloat spread = lean * lean * ( worn * worn - 1.0 ) + 1.0;\n"
	"\tfloat seen = max ( dot ( n, v ), 0.0001 );\n"
	"\tfloat shine = worn * worn / ( spread * spread ) * 0.5 / max ( lerp ( 2.0 * facing * seen, facing + seen, worn ), 0.0001 );\n"
	"\treturn tint.rgb * ( fade * facing * ( 0.4 * ( 1.0 - metal ) + lerp ( 0.04, 0.7, metal ) * shine ) );\n"
	"}\n"
	"\n"
	"uint2 crowd_cell ( float3 world ) {\n"
	"\tfloat4 ahead = lamped_rows [ 0u ];\n"
	"\tfloat4 grid = lamped_rows [ 1u ];\n"
	"\tfloat4 seen = float4x4 ( lamped_rows [ 2u ], lamped_rows [ 3u ], lamped_rows [ 4u ], lamped_rows [ 5u ] ) * float4 ( world, 1.0 );\n"
	"\tuint x = uint ( clamp ( ( seen.x / seen.w * 0.5 + 0.5 ) * 24.0, 0.0, 23.0 ) );\n"
	"\tuint y = uint ( clamp ( ( seen.y / seen.w * 0.5 + 0.5 ) * 14.0, 0.0, 13.0 ) );\n"
	"\tfloat deep = dot ( world, ahead.xyz ) + ahead.w;\n"
	"\tdeep = grid.z > 1.5 ? deep - grid.w : log2 ( max ( deep, 0.5 ) * 2.0 );\n"
	"\tuint cell = ( uint ( clamp ( deep * grid.x, 0.0, 31.0 ) ) * 14u + y ) * 24u + x;\n"
	"\tfloat4 two = lamped_rows [ uint ( grid.y ) + ( cell >> 1u ) ];\n"
	"\treturn ( cell & 1u ) == 0u ? uint2 ( uint ( two.x ), uint ( two.y ) ) : uint2 ( uint ( two.z ), uint ( two.w ) );\n"
	"}\n"
	"\n"
	"uint crowd_listed ( uint at ) {\n"
	"\tfloat4 four = lamped_rows [ uint ( lamped_rows [ 1u ].y ) + 5376u + ( at >> 2u ) ];\n"
	"\tuint lane = at & 3u;\n"
	"\treturn 6u + uint ( lane < 2u ? ( lane == 0u ? four.x : four.y ) : ( lane == 2u ? four.z : four.w ) ) * 6u;\n"
	"}\n"
	"\n"
	"compute ( 8, 8, 1 ) void crowd_trace ( uint3 thread : thread_id ) {\n"
	"\tfloat4 size = met_knobs.size;\n"
	"\tif ( float ( thread.x ) >= size.x || float ( thread.y ) >= size.y )\n"
	"\t\treturn;\n"
	"\tint2 at = int2 ( thread.xy );\n"
	"\tint2 full = min ( at * int ( met_knobs.row.x ), int2 ( met_knobs.row.yz ) - 1 );\n"
	"\tfloat depth = load ( met_deep, full, 0 ).r;\n"
	"\tfloat4 gloss = load ( met_gloss, full, 0 );\n"
	"\tif ( depth <= 0.0 || gloss.w < 0.5 ) {\n"
	"\t\tstore ( met_hits, at, uint4 ( 0u, 4294967294u, 0u, 0u ) );\n"
	"\t\tstore ( lamped_open, at, float4 ( 0.0 ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tuint turn = uint ( met_knobs.view.w );\n"
	"\tfloat3 flat = facing_flat ( load ( met_facing, full, 0 ).xyz );\n"
	"\tfloat3 look = met_looked ( full, depth, flat, met_even ( thread.yx + 977u, turn ) );\n"
	"\tfloat3 world = met_knobs.eye.xyz + look;\n"
	"\tfloat3 n = facing_flat ( gloss.xyz );\n"
	"\tfloat3 v = met_knobs.view.z > 0.5 ? cross ( met_knobs.right.xyz, met_knobs.up.xyz ) : -normalize ( look );\n"
	"\tuint2 cell = crowd_cell ( world );\n"
	"\tfloat3 draws = fract ( float3 ( met_even ( thread.xy, turn ).x ) + float3 ( 0.0, 0.33333333, 0.66666667 ) );\n"
	"\tuint3 picked = uint3 ( 0u );\n"
	"\tfloat3 first = float3 ( 0.0 );\n"
	"\tfloat3 second = float3 ( 0.0 );\n"
	"\tfloat3 third = float3 ( 0.0 );\n"
	"\tfloat3 whole = float3 ( 0.0 );\n"
	"\tfloat total = 0.0;\n"
	"\tfloat square = 0.0;\n"
	"\tfor ( uint i = 0u; i < cell.y; i++ ) {\n"
	"\t\tuint row = crowd_listed ( cell.x + i );\n"
	"\t\tfloat3 light = crowd_lit ( row, world, n, v, max ( gloss.z * gloss.z, 0.002 ), saturate ( gloss.w - 1.0 ) );\n"
	"\t\tfloat weight = dot ( light, float3 ( 0.33333333 ) );\n"
	"\t\tif ( weight <= 0.0 )\n"
	"\t\t\tcontinue;\n"
	"\t\twhole += light;\n"
	"\t\ttotal += weight;\n"
	"\t\tsquare += weight * weight;\n"
	"\t\tfloat share = weight / total;\n"
	"\t\tif ( draws.x < share ) {\n"
	"\t\t\tpicked.x = row;\n"
	"\t\t\tfirst = light / weight;\n"
	"\t\t\tdraws.x = draws.x / share;\n"
	"\t\t} else {\n"
	"\t\t\tdraws.x = ( draws.x - share ) / max ( 1.0 - share, 0.000001 );\n"
	"\t\t}\n"
	"\t\tif ( draws.y < share ) {\n"
	"\t\t\tpicked.y = row;\n"
	"\t\t\tsecond = light / weight;\n"
	"\t\t\tdraws.y = draws.y / share;\n"
	"\t\t} else {\n"
	"\t\t\tdraws.y = ( draws.y - share ) / max ( 1.0 - share, 0.000001 );\n"
	"\t\t}\n"
	"\t\tif ( draws.z < share ) {\n"
	"\t\t\tpicked.z = row;\n"
	"\t\t\tthird = light / weight;\n"
	"\t\t\tdraws.z = draws.z / share;\n"
	"\t\t} else {\n"
	"\t\t\tdraws.z = ( draws.z - share ) / max ( 1.0 - share, 0.000001 );\n"
	"\t\t}\n"
	"\t}\n"
	"\tif ( total <= 0.0 ) {\n"
	"\t\tstore ( met_hits, at, uint4 ( as_uint ( -0.5 ), 4294967295u, as_uint ( -0.5 ), as_uint ( -0.5 ) ) );\n"
	"\t\tstore ( lamped_open, at, float4 ( 1.0 ) );\n"
	"\t\treturn;\n"
	"\t}\n"
	"\tfloat3 start = world + flat * ( 0.0005 + length ( look ) * size.w );\n"
	"\tfloat2 one = lamped_one ( picked.x, start, flat, met_chance ( thread.xy, turn ) );\n"
	"\tfloat2 two = lamped_one ( picked.y, start, flat, met_chance ( thread.xy + uint2 ( 3571u, 811u ), turn ) );\n"
	"\tfloat2 three = lamped_one ( picked.z, start, flat, met_chance ( thread.xy + uint2 ( 1223u, 6007u ), turn ) );\n"
	"\tfloat3 open = ( first * one.x + second * two.x + third * three.x ) * ( total * 0.33333333 ) / max ( whole, float3 ( 0.000001 ) );\n"
	"\tfloat mixed = 1.0 - square / ( total * total );\n"
	"\tfloat grain = 24.0 * mixed * met_knobs.up.w * ( met_knobs.view.z > 0.5 ? 1.0 : met_away ( depth ) ) / size.y;\n"
	"\tfloat soft = max ( max ( one.y, two.y ), max ( three.y, grain ) );\n"
	"\tuint kept = as_uint ( soft );\n"
	"\tstore ( met_hits, at, uint4 ( kept, 0u, kept, kept ) );\n"
	"\tstore ( lamped_open, at, float4 ( open, 1.0 ) );\n"
	"}\n";

bool graphics::crowding_begin ( lamping_drawer& drawer, gpu::device on, bool own ) {

	return lamping_program ( drawer, on, own, crowding_source, "crowd_trace", "rays to many lamps" );

}

void graphics::crowding_choose ( const mesh_light& light, const float* view_projection, const float* eye, const lamping_choice& alone, crowding_choice& choice ) {

	choice.at.clear ( );
	choice.lamps.clear ( );
	choice.reach = 0.0f;

	for ( int32_t i = 0; i < light.lamps.count ( ) && choice.lamps.count ( ) < MESH_LAMPS_MOST; i++ ) {

		const mesh_lamp& lamp = light.lamps [ i ];
		bool held = !lamp.traced || !lamp.shadows || lamp.casters != alone.casters || !lamping_seen ( view_projection, lamp );

		for ( int32_t slot = 0; slot < LAMPING_MOST; slot++ )
			held = held || ( alone.held [ slot ] && alone.at [ slot ] == i );

		if ( held )
			continue;

		choice.at.push ( i );
		choice.lamps.push ( lamp );
		choice.reach = stock::max ( choice.reach, lamping_away ( lamp, eye ) + lamp.range );

	}

	if ( !choice.lamps.empty ( ) )
		lamps_sort ( view_projection, eye, choice.lamps, choice.grid );

}

void graphics::crowding_mark ( mesh_light& light, const lamping_choice& alone, const crowding_choice& choice ) {

	if ( choice.at.empty ( ) )
		return;

	for ( mesh_lamp& lamp : light.lamps ) {

		bool held = false;

		for ( int32_t slot = 0; slot < LAMPING_MOST; slot++ )
			held = held || ( alone.held [ slot ] && alone.keys [ slot ] == lamp.key );

		lamp.crowded = lamp.traced && lamp.shadows && lamp.casters == alone.casters && !held;

	}

}

void graphics::crowding_write ( const crowding_choice& choice, const float* view_projection, float* out ) {

	int32_t cells_at = CROWDING_HEAD + choice.lamps.count ( ) * CROWDING_ROWS;

	stock::bytes_copy ( out, choice.grid.ahead, 16 );
	out [ 4 ] = choice.grid.steps;
	out [ 5 ] = static_cast < float > ( cells_at );
	out [ 6 ] = choice.grid.flat ? 2.0f : 1.0f;
	out [ 7 ] = choice.grid.start;
	stock::bytes_copy ( out + 8, view_projection, 64 );

	for ( int32_t i = 0; i < choice.lamps.count ( ); i++ ) {

		const mesh_lamp& lamp = choice.lamps [ i ];
		float* rows = out + ( CROWDING_HEAD + i * CROWDING_ROWS ) * 4;
		bool panel = lamp.kind == MESH_LAMP_PANEL;
		bool ball = panel && lamp.form == MESH_LAMP_BALL;
		bool disc = panel && lamp.form == MESH_LAMP_DISC;
		float area = ball ? stock::pi_float * lamp.half_wide * lamp.half_wide : lamp.half_wide * lamp.half_high * ( disc ? stock::pi_float : 4.0f );

		lamping_write ( lamp, rows );
		stock::bytes_copy ( rows + 16, lamp.color, 12 );
		rows [ 19 ] = stock::max ( lamp.inner, lamp.outer + 0.0001f );
		rows [ 20 ] = static_cast < float > ( lamp.kind );
		rows [ 21 ] = lamp.real ? 1.0f : 0.0f;
		rows [ 22 ] = !panel ? lamp.wide : ball ? lamp.half_wide : stock::max ( lamp.half_wide, lamp.half_high );
		rows [ 23 ] = panel ? area : 0.0f;

	}

	lamps_write ( choice.grid, out + cells_at * 4 );

}

bool graphics::crowding_draw ( lamping_drawer& drawer, const around_state& around, gpu::commands list, const meeting_view& view, const crowding_choice& choice, const meeting_picture& into ) {

	tools::mark_scope marked ( "rays to many lamps", tools::mark_group::PASS );
	int64_t bytes = static_cast < int64_t > ( CROWDING_HEAD + choice.lamps.count ( ) * CROWDING_ROWS ) * 16 + lamps_bytes ( choice.grid );
	int64_t offset = 0;
	uint8_t* written = instances_take ( drawer.on, drawer.memory, bytes, offset );

	if ( !written )
		return false;

	crowding_write ( choice, view.view_projection, reinterpret_cast < float* > ( written ) );

	return lamping_run ( drawer, around, list, view, offset, bytes, into );

}