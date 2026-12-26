#include "graphics/traced/walking/walking.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::walking_given_source =
	"[pass] ray_scene met_scene;\n"
	"\n"
	"uint4 met_meet ( float3 from, float near, float3 way, float far ) {\n"
	"\treturn trace ( met_scene, from, near, way, far );\n"
	"}\n"
	"\n"
	"bool met_blocked ( float3 from, float near, float3 way, float far ) {\n"
	"\treturn blocked ( met_scene, from, near, way, far );\n"
	"}\n"
	"\n";

constinit const char* const graphics::walking_own_source =
	"[pass] buffer < uint4 > met_scene;\n"
	"\n"
	"float3 met_under ( float3 way ) {\n"
	"\tfloat3 kept = select ( abs ( way ) < float3 ( 1e-18 ), float3 ( 1e-18 ), way );\n"
	"\treturn 1.0 / kept;\n"
	"}\n"
	"\n"
	"uint4 met_walk ( float3 from, float near, float3 way, float far, bool first_one ) {\n"
	"\tuint4 about = met_scene [ 0 ];\n"
	"\tuint4 hit = uint4 ( 4294967295u );\n"
	"\tif ( about.z == 0u )\n"
	"\t\treturn hit;\n"
	"\tuint stack [ 64 ];\n"
	"\tuint top = 1u;\n"
	"\tuint floor = 0u;\n"
	"\tbool inside = false;\n"
	"\tuint item = 0u;\n"
	"\tfloat best = far;\n"
	"\tfloat3 start = from;\n"
	"\tfloat3 toward = way;\n"
	"\tfloat3 under = met_under ( way );\n"
	"\tstack [ 0 ] = about.x;\n"
	"\tfor ( uint turn = 0u; turn < 8192u && top > 0u; turn++ ) {\n"
	"\t\tif ( inside && top == floor ) {\n"
	"\t\t\tinside = false;\n"
	"\t\t\tstart = from;\n"
	"\t\t\ttoward = way;\n"
	"\t\t\tunder = met_under ( way );\n"
	"\t\t}\n"
	"\t\ttop--;\n"
	"\t\tuint at = stack [ top ];\n"
	"\t\tif ( at >= 2147483648u && !inside ) {\n"
	"\t\t\titem = at & 2147483647u;\n"
	"\t\t\tuint row = about.y + item * 4u;\n"
	"\t\t\tfloat4 first = as_float ( met_scene [ row ] );\n"
	"\t\t\tfloat4 second = as_float ( met_scene [ row + 1u ] );\n"
	"\t\t\tfloat4 third = as_float ( met_scene [ row + 2u ] );\n"
	"\t\t\tstart = float3 ( dot ( first.xyz, from ) + first.w, dot ( second.xyz, from ) + second.w, dot ( third.xyz, from ) + third.w );\n"
	"\t\t\ttoward = float3 ( dot ( first.xyz, way ), dot ( second.xyz, way ), dot ( third.xyz, way ) );\n"
	"\t\t\tunder = met_under ( toward );\n"
	"\t\t\tfloor = top;\n"
	"\t\t\tstack [ top ] = met_scene [ row + 3u ].x;\n"
	"\t\t\ttop++;\n"
	"\t\t\tinside = true;\n"
	"\t\t\tcontinue;\n"
	"\t\t}\n"
	"\t\tif ( at >= 2147483648u ) {\n"
	"\t\t\tuint cell = at & 536870911u;\n"
	"\t\t\tuint end = cell + ( ( ( at >> 29u ) & 3u ) + 1u ) * 3u;\n"
	"\t\t\tfor ( ; cell < end; cell += 3u ) {\n"
	"\t\t\t\tuint4 corner = met_scene [ cell ];\n"
	"\t\t\t\tfloat3 across = as_float ( met_scene [ cell + 1u ].xyz );\n"
	"\t\t\t\tfloat3 up = as_float ( met_scene [ cell + 2u ].xyz );\n"
	"\t\t\t\tfloat3 side = cross ( toward, up );\n"
	"\t\t\t\tfloat facing = dot ( across, side );\n"
	"\t\t\t\tif ( facing == 0.0 )\n"
	"\t\t\t\t\tcontinue;\n"
	"\t\t\t\tfloat3 gap = start - as_float ( corner.xyz );\n"
	"\t\t\t\tfloat3 turned = cross ( gap, across );\n"
	"\t\t\t\tfloat u = dot ( gap, side ) / facing;\n"
	"\t\t\t\tfloat v = dot ( toward, turned ) / facing;\n"
	"\t\t\t\tfloat away = dot ( up, turned ) / facing;\n"
	"\t\t\t\tif ( u >= -0.000001 && v >= -0.000001 && u + v <= 1.000001 && away > near && away < best ) {\n"
	"\t\t\t\t\tbest = away;\n"
	"\t\t\t\t\tuint2 place = uint2 ( round ( clamp ( float2 ( u, v ), float2 ( 0.0 ), float2 ( 1.0 ) ) * 65535.0 ) );\n"
	"\t\t\t\t\thit = uint4 ( as_uint ( away ), item, corner.w, place.x | ( place.y << 16u ) );\n"
	"\t\t\t\t\tif ( first_one )\n"
	"\t\t\t\t\t\treturn hit;\n"
	"\t\t\t\t}\n"
	"\t\t\t}\n"
	"\t\t\tcontinue;\n"
	"\t\t}\n"
	"\t\tfloat4 x = ( as_float ( met_scene [ at ] ) - start.x ) * under.x;\n"
	"\t\tfloat4 y = ( as_float ( met_scene [ at + 1u ] ) - start.y ) * under.y;\n"
	"\t\tfloat4 z = ( as_float ( met_scene [ at + 2u ] ) - start.z ) * under.z;\n"
	"\t\tfloat4 x_end = ( as_float ( met_scene [ at + 3u ] ) - start.x ) * under.x;\n"
	"\t\tfloat4 y_end = ( as_float ( met_scene [ at + 4u ] ) - start.y ) * under.y;\n"
	"\t\tfloat4 z_end = ( as_float ( met_scene [ at + 5u ] ) - start.z ) * under.z;\n"
	"\t\tuint4 below = met_scene [ at + 6u ];\n"
	"\t\tfloat4 enter = max ( max ( min ( x, x_end ), min ( y, y_end ) ), max ( min ( z, z_end ), float4 ( near ) ) );\n"
	"\t\tfloat4 leave = min ( min ( max ( x, x_end ), max ( y, y_end ) ), min ( max ( z, z_end ), float4 ( best ) ) );\n"
	"\t\tfloat far_by [ 4 ];\n"
	"\t\tuint left = 0u;\n"
	"\t\tfor ( uint c = 0u; c < 4u; c++ ) {\n"
	"\t\t\tbool met = below [ c ] != 4294967295u && enter [ c ] <= leave [ c ] * 1.000002;\n"
	"\t\t\tfar_by [ c ] = met ? enter [ c ] : -1.0;\n"
	"\t\t\tleft += met ? 1u : 0u;\n"
	"\t\t}\n"
	"\t\tfor ( ; left > 0u && top < 64u; left-- ) {\n"
	"\t\t\tuint pick = 0u;\n"
	"\t\t\tfor ( uint k = 1u; k < 4u; k++ )\n"
	"\t\t\t\tif ( far_by [ k ] > far_by [ pick ] )\n"
	"\t\t\t\t\tpick = k;\n"
	"\t\t\tstack [ top ] = below [ pick ];\n"
	"\t\t\ttop++;\n"
	"\t\t\tfar_by [ pick ] = -1.0;\n"
	"\t\t}\n"
	"\t}\n"
	"\treturn hit;\n"
	"}\n"
	"\n"
	"uint4 met_meet ( float3 from, float near, float3 way, float far ) {\n"
	"\treturn met_walk ( from, near, way, far, false );\n"
	"}\n"
	"\n"
	"bool met_blocked ( float3 from, float near, float3 way, float far ) {\n"
	"\treturn met_walk ( from, near, way, far, true ).y != 4294967295u;\n"
	"}\n"
	"\n";

const char* graphics::walking_source ( bool own ) {

	return own ? walking_own_source : walking_given_source;

}

bool graphics::walking_begin ( walk_state& state, gpu::device on, bool own ) {

	state = walk_state ( );
	state.on = on;
	state.used = own;
	pools_begin ( state.cells, on );
	state.cells.points.unit = 16;

	return !own || sprouting_begin ( state.steps, on, state.problem );

}

void graphics::walking_end ( walk_state& state ) {

	const gpu::buffer all [ 6 ] = { state.boxes, state.bounds, state.keys [ 0 ], state.keys [ 1 ], state.counts, state.sums };

	for ( gpu::buffer one : all )
		gpu::buffer_destroy ( state.on, one );

	for ( eclipse_step& step : state.steps )
		steps_end ( step );

	pools_end ( state.cells );
	state = walk_state ( );

}

void graphics::walking_turn ( walk_state& state ) {

	state.builds = 0;

}

bool graphics::walking_full ( const walk_state& state ) {

	return state.used && state.builds >= WALKING_BUILDS_A_FRAME;

}

int64_t graphics::walking_nodes ( int64_t leaves ) {

	int64_t all = 0;
	int64_t level = leaves;

	do {

		level = ( level + 3 ) / 4;
		all += level;

	} while ( level > 1 );

	return all;

}

gpu::ray_mesh graphics::walking_make ( walk_state& state, const gpu::ray_mesh_desc& desc ) {

	if ( !state.used )
		return gpu::ray_mesh_make ( state.on, desc );

	gpu::ray_mesh made;
	walk_mesh kept;
	int32_t at = state.meshes.count ( );

	if ( desc.index_count < 3 || !desc.wide || desc.point_bytes != POOLS_POINT_BYTES )
		return made;

	kept.from = desc;
	kept.from.name = nullptr;
	kept.live = true;

	if ( state.free.empty ( ) ) {

		state.meshes.push ( kept );

	} else {

		at = state.free.back ( );
		state.free.pop ( );
		state.meshes [ at ] = kept;

	}

	made.value = static_cast < decltype ( made.value ) > ( at + 1 );

	return made;

}

void graphics::walking_drop ( walk_state& state, gpu::ray_mesh which ) {

	if ( !state.used ) {

		gpu::ray_mesh_destroy ( state.on, which );

		return;

	}

	int32_t at = static_cast < int32_t > ( which.value ) - 1;

	if ( at < 0 || at >= state.meshes.count ( ) || !state.meshes [ at ].live )
		return;

	if ( state.meshes [ at ].cells.count > 0 )
		pools_give ( state.cells.points, state.meshes [ at ].cells );

	state.meshes [ at ] = walk_mesh ( );
	state.free.push ( at );

}

bool graphics::walking_room ( walk_state& state, int32_t count ) {

	int64_t blocks = ( static_cast < int64_t > ( count ) + SPROUTING_BLOCK - 1 ) / SPROUTING_BLOCK;
	int64_t digits = blocks * SPROUTING_DIGITS;
	bool fine = steps_room ( state.on, state.boxes, state.boxes_room, static_cast < int64_t > ( count ) * 32, GPU_BUFFER_STORAGE, "boxes for rays" ) && steps_room ( state.on, state.bounds, state.bounds_room, 32, GPU_BUFFER_STORAGE | GPU_BUFFER_COPY_TARGET, "bounds for rays" );

	for ( int32_t i = 0; fine && i < 2; i++ )
		fine = steps_room ( state.on, state.keys [ i ], state.keys_room [ i ], static_cast < int64_t > ( count ) * 8, GPU_BUFFER_STORAGE, "order for rays" );

	return fine && ( count <= WALKING_RANKED || ( steps_room ( state.on, state.counts, state.counts_room, digits * 4, GPU_BUFFER_STORAGE, "digits for rays" ) && steps_room ( state.on, state.sums, state.sums_room, ( digits + SPROUTING_CHUNK - 1 ) / SPROUTING_CHUNK * 4, GPU_BUFFER_STORAGE, "sums for rays" ) ) );

}

bool graphics::walking_run ( walk_state& state, gpu::commands list, sprout_step step, const sprout_push& push, const eclipse_bound* bound, int64_t things ) {

	int32_t groups = steps_groups ( things, 64 );

	return steps_run ( state.steps [ static_cast < int32_t > ( step ) ], list, bound, &push, stock::min ( groups, WALKING_GROUPS_ACROSS ), steps_groups ( groups, WALKING_GROUPS_ACROSS ) );

}

bool graphics::walking_clear ( walk_state& state, gpu::commands list ) {

	const uint32_t none [ 8 ] = { };

	return gpu::upload_to_buffer ( list, state.bounds, 0, none, sizeof ( none ) );

}

bool graphics::walking_sort ( walk_state& state, gpu::commands list, int32_t count ) {

	sprout_push push;
	eclipse_bound bound [ 4 ];

	push.count = static_cast < uint32_t > ( count );
	bound [ 0 ].data = state.boxes;
	bound [ 1 ].data = state.bounds;
	bound [ 2 ].data = state.keys [ 0 ];

	bool fine = walking_run ( state, list, sprout_step::KEYS, push, bound, count );

	state.sorted = 0;

	if ( count <= WALKING_RANKED ) {

		bound [ 0 ].data = state.keys [ 0 ];
		bound [ 1 ].data = state.keys [ 1 ];
		state.sorted = 1;

		return fine && walking_run ( state, list, sprout_step::RANK, push, bound, count );

	}

	int64_t blocks = ( static_cast < int64_t > ( count ) + SPROUTING_BLOCK - 1 ) / SPROUTING_BLOCK;
	int64_t chunks = ( blocks * SPROUTING_DIGITS + SPROUTING_CHUNK - 1 ) / SPROUTING_CHUNK;

	for ( push.shift = 0; fine && push.shift < 32; push.shift += 4 ) {

		gpu::buffer from = state.keys [ state.sorted ];

		bound [ 0 ].data = from;
		bound [ 1 ].data = state.counts;
		fine = walking_run ( state, list, sprout_step::COUNT_DIGITS, push, bound, blocks );
		bound [ 0 ].data = state.counts;
		bound [ 1 ].data = state.sums;
		fine = fine && walking_run ( state, list, sprout_step::SUM, push, bound, chunks );
		bound [ 0 ].data = state.sums;
		fine = fine && walking_run ( state, list, sprout_step::TOP, push, bound, 1 );
		bound [ 1 ].data = state.counts;
		fine = fine && walking_run ( state, list, sprout_step::SPREAD, push, bound, chunks );
		state.sorted = 1 - state.sorted;
		bound [ 0 ].data = from;
		bound [ 2 ].data = state.keys [ state.sorted ];
		fine = fine && walking_run ( state, list, sprout_step::SCATTER, push, bound, count );

	}

	return fine;

}

bool graphics::walking_grow ( walk_state& state, gpu::commands list, sprout_push push, int64_t leaves, uint32_t& root ) {

	eclipse_bound bound [ 4 ];
	int64_t level = ( leaves + 3 ) / 4;

	bound [ 0 ].data = state.boxes;
	bound [ 1 ].data = state.keys [ state.sorted ];
	bound [ 2 ].data = state.cells.points.data;

	bool fine = walking_run ( state, list, sprout_step::LEAVES, push, bound, level );

	bound [ 0 ].data = state.cells.points.data;

	while ( fine && level > 1 ) {

		push.below = push.nodes;
		push.below_count = static_cast < uint32_t > ( level );
		push.nodes += static_cast < uint32_t > ( level * SPROUTING_NODE_CELLS );
		level = ( level + 3 ) / 4;
		fine = walking_run ( state, list, sprout_step::JOIN, push, bound, level );

	}

	root = push.nodes;

	return fine;

}

bool graphics::walking_build ( walk_state& state, gpu::commands list, gpu::ray_mesh which ) {

	if ( !state.used )
		return gpu::ray_mesh_build ( list, which );

	int32_t at = static_cast < int32_t > ( which.value ) - 1;

	if ( at < 0 || at >= state.meshes.count ( ) || !state.meshes [ at ].live )
		return false;

	walk_mesh& mesh = state.meshes [ at ];
	int32_t count = mesh.from.index_count / 3;
	int64_t leaves = ( static_cast < int64_t > ( count ) + SPROUTING_LEAF - 1 ) / SPROUTING_LEAF;
	eclipse_bound bound [ 4 ];
	sprout_push push;
	pool_hole kept;

	if ( ( state.cells.points.room == 0 && !pools_room ( state.cells, list, state.cells.points, 1, kept ) ) || !walking_room ( state, count ) )
		return false;

	if ( mesh.cells.count == 0 ) {

		pool_hole made;

		if ( !pools_room ( state.cells, list, state.cells.points, static_cast < int64_t > ( count ) * SPROUTING_TRIANGLE_CELLS + walking_nodes ( leaves ) * SPROUTING_NODE_CELLS, made ) )
			return false;

		mesh.cells = made;

	}

	if ( mesh.cells.first + mesh.cells.count > WALKING_CELLS_MOST )
		return false;

	push.count = static_cast < uint32_t > ( count );
	push.points = static_cast < uint32_t > ( mesh.from.points_offset / 8 );
	push.corners = static_cast < uint32_t > ( mesh.from.indices_offset / 4 );
	push.triangles = static_cast < uint32_t > ( mesh.cells.first );
	push.nodes = push.triangles + push.count * SPROUTING_TRIANGLE_CELLS;
	bound [ 0 ].data = mesh.from.points;
	bound [ 1 ].data = mesh.from.indices;
	bound [ 2 ].data = state.boxes;
	bound [ 3 ].data = state.bounds;

	bool fine = walking_clear ( state, list ) && walking_run ( state, list, sprout_step::TRIANGLES, push, bound, count );

	if ( mesh.builds % WALKING_SORT_AGAIN == 0 ) {

		fine = fine && walking_sort ( state, list, count );

	} else {

		state.sorted = 1;
		bound [ 0 ].data = state.cells.points.data;
		bound [ 1 ].data = state.keys [ 1 ];
		fine = fine && walking_run ( state, list, sprout_step::AGAIN, push, bound, count );

	}

	bound [ 0 ].data = mesh.from.points;
	bound [ 1 ].data = mesh.from.indices;
	bound [ 2 ].data = state.keys [ state.sorted ];
	bound [ 3 ].data = state.cells.points.data;
	fine = fine && walking_run ( state, list, sprout_step::LAY, push, bound, count ) && walking_grow ( state, list, push, leaves, mesh.root );
	mesh.builds = fine ? mesh.builds + 1 : 0;
	state.builds++;

	return fine;

}

void graphics::walking_back ( const float* place, float* out ) {

	float turned [ 3 ] [ 3 ];

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			turned [ c ] [ r ] = place [ ( r + 1 ) % 3 * 4 + ( c + 1 ) % 3 ] * place [ ( r + 2 ) % 3 * 4 + ( c + 2 ) % 3 ] - place [ ( r + 1 ) % 3 * 4 + ( c + 2 ) % 3 ] * place [ ( r + 2 ) % 3 * 4 + ( c + 1 ) % 3 ];

	float size = place [ 0 ] * turned [ 0 ] [ 0 ] + place [ 1 ] * turned [ 1 ] [ 0 ] + place [ 2 ] * turned [ 2 ] [ 0 ];
	float share = size != 0.0f ? 1.0f / size : 0.0f;

	for ( int32_t r = 0; r < 3; r++ ) {

		out [ r * 4 + 3 ] = 0.0f;

		for ( int32_t c = 0; c < 3; c++ ) {

			out [ r * 4 + c ] = turned [ r ] [ c ] * share;
			out [ r * 4 + 3 ] -= out [ r * 4 + c ] * place [ c * 4 + 3 ];

		}

	}

}

bool graphics::walking_scene ( walk_state& state, gpu::commands list, gpu::ray_scene scene, const gpu::ray_item* items, int32_t count ) {

	if ( !state.used )
		return gpu::ray_scene_build ( list, scene, items, count );

	int64_t things = static_cast < int64_t > ( count ) * WALKING_THING_CELLS;
	int64_t needed = things + walking_nodes ( count ) * SPROUTING_NODE_CELLS + 1;
	stock::list < float > rows;
	pool_hole kept;

	if ( state.cells.points.room == 0 && !pools_room ( state.cells, list, state.cells.points, 1, kept ) )
		return false;

	if ( count > 0 && state.scene.count < needed ) {

		if ( state.scene.count > 0 )
			pools_give ( state.cells.points, state.scene );

		state.scene = pool_hole ( );

		if ( !pools_room ( state.cells, list, state.cells.points, needed + needed / 2, state.scene ) ) {

			state.scene = pool_hole ( );

			return false;

		}

	}

	uint32_t about [ 4 ] = { 0u, static_cast < uint32_t > ( state.scene.first ), static_cast < uint32_t > ( count ), 0u };

	if ( count == 0 )
		return gpu::upload_to_buffer ( list, state.cells.points.data, 0, about, sizeof ( about ) );

	gpu::upload_slice slice = gpu::upload ( state.on, things * 16, stock::max < int64_t > ( gpu::device_limits ( state.on ).storage_offset_alignment, 16 ) );

	if ( !slice.write || !walking_room ( state, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t at = static_cast < int32_t > ( items [ i ].mesh.value ) - 1;
		float row [ WALKING_THING_CELLS * 4 ] = { };

		if ( at < 0 || at >= state.meshes.count ( ) || state.meshes [ at ].builds == 0 )
			return false;

		stock::bytes_copy ( slice.write + i * WALKING_THING_CELLS * 16, items [ i ].place, 48 );
		stock::bytes_copy ( slice.write + i * WALKING_THING_CELLS * 16 + 48, &state.meshes [ at ].root, 4 );
		walking_back ( items [ i ].place, row );
		stock::bytes_copy ( row + 12, &state.meshes [ at ].root, 4 );
		rows.add ( row, WALKING_THING_CELLS * 4 );

	}

	eclipse_bound bound [ 4 ];
	sprout_push push;

	push.count = static_cast < uint32_t > ( count );
	push.nodes = static_cast < uint32_t > ( state.scene.first + things );
	bound [ 0 ].data = slice.from;
	bound [ 0 ].offset = slice.offset;
	bound [ 0 ].size = things * 16;
	bound [ 1 ].data = state.cells.points.data;
	bound [ 2 ].data = state.boxes;
	bound [ 3 ].data = state.bounds;

	bool fine = walking_clear ( state, list ) && walking_run ( state, list, sprout_step::THINGS, push, bound, count ) && walking_sort ( state, list, count ) && walking_grow ( state, list, push, count, about [ 0 ] );

	return fine && gpu::upload_to_buffer ( list, state.cells.points.data, state.scene.first * 16, rows.data ( ), things * 16 ) && gpu::upload_to_buffer ( list, state.cells.points.data, 0, about, sizeof ( about ) );

}

void graphics::walking_bind ( const walk_state& state, gpu::ray_scene scene, gpu::bind_item& into ) {

	if ( !state.used ) {

		into.rays = scene;

		return;

	}

	into.data = state.cells.points.data;
	into.offset = 0;
	into.size = state.cells.points.room * 16;

}