#include "graphics/traced/bending/bending.h"
#include "graphics/traced/walking/walking.h"
#include "graphics/shaders/shaders.h"
#include "gpu/frames/frames.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::bending_source =
	"[draw] uniform bend_knobs {\n"
	"\tuint4 from;\n"
	"}\n"
	"\n"
	"[pass] buffer < uint2 > bend_points;\n"
	"[pass] buffer < uint4 > bend_bones;\n"
	"[pass] buffer < float4 > bend_joints;\n"
	"[pass] rw_buffer < uint2 > bend_into;\n"
	"\n"
	"float4 bend_row ( uint4 joints, float4 weights, uint row ) {\n"
	"\tuint4 at = ( joints + uint4 ( bend_knobs.from.z ) ) * 3u + uint4 ( row );\n"
	"\treturn bend_joints [ at.x ] * weights.x + bend_joints [ at.y ] * weights.y + bend_joints [ at.z ] * weights.z + bend_joints [ at.w ] * weights.w;\n"
	"}\n"
	"\n"
	"compute ( 64, 1, 1 ) void bend_run ( uint3 thread : thread_id ) {\n"
	"\tif ( thread.x >= bend_knobs.from.y )\n"
	"\t\treturn;\n"
	"\tuint read = bend_knobs.from.x + thread.x * 7u;\n"
	"\tuint write = bend_knobs.from.w + thread.x * 7u;\n"
	"\tfloat4 first = as_float ( uint4 ( bend_points [ read ], bend_points [ read + 1u ] ) );\n"
	"\tfloat4 second = as_float ( uint4 ( bend_points [ read + 2u ], bend_points [ read + 3u ] ) );\n"
	"\tfloat4 third = as_float ( uint4 ( bend_points [ read + 4u ], bend_points [ read + 5u ] ) );\n"
	"\tuint4 joints = bend_bones [ thread.x * 2u ];\n"
	"\tuint4 raw = bend_bones [ thread.x * 2u + 1u ];\n"
	"\tfloat4 weights = float4 ( as_float ( raw.x ), as_float ( raw.y ), as_float ( raw.z ), as_float ( raw.w ) );\n"
	"\tif ( weights.x + weights.y + weights.z + weights.w > 0.0 ) {\n"
	"\t\tfloat4 row0 = bend_row ( joints, weights, 0u );\n"
	"\t\tfloat4 row1 = bend_row ( joints, weights, 1u );\n"
	"\t\tfloat4 row2 = bend_row ( joints, weights, 2u );\n"
	"\t\tfloat4 spot = float4 ( first.xyz, 1.0 );\n"
	"\t\tfloat3 facing = float3 ( first.w, second.xy );\n"
	"\t\tfloat3 leaning = third.xyz;\n"
	"\t\tfirst = float4 ( dot ( row0, spot ), dot ( row1, spot ), dot ( row2, spot ), dot ( row0.xyz, facing ) );\n"
	"\t\tsecond = float4 ( dot ( row1.xyz, facing ), dot ( row2.xyz, facing ), second.zw );\n"
	"\t\tthird = float4 ( dot ( row0.xyz, leaning ), dot ( row1.xyz, leaning ), dot ( row2.xyz, leaning ), third.w );\n"
	"\t}\n"
	"\tbend_into [ write ] = as_uint ( first.xy );\n"
	"\tbend_into [ write + 1u ] = as_uint ( first.zw );\n"
	"\tbend_into [ write + 2u ] = as_uint ( second.xy );\n"
	"\tbend_into [ write + 3u ] = as_uint ( second.zw );\n"
	"\tbend_into [ write + 4u ] = as_uint ( third.xy );\n"
	"\tbend_into [ write + 5u ] = as_uint ( third.zw );\n"
	"\tbend_into [ write + 6u ] = bend_points [ read + 6u ];\n"
	"}\n";

bool graphics::bending_begin ( bending_state& state, gpu::device on ) {

	const char* names [ BENDING_BUFFERS ] = { "bend_points", "bend_bones", "bend_joints", "bend_into" };
	shade::result code;

	state = bending_state ( );
	state.on = on;

	if ( !shaders_compile ( bending_source, "bend_run", code, state.problem ) )
		return false;

	const shade::reflection* stages [ 1 ] = { &code.reflect };

	state.code = shaders_make ( on, code );

	if ( !state.code.value || !shaders_layouts ( on, stages, 1, state.layouts ) )
		return false;

	for ( int32_t i = 0; i < BENDING_BUFFERS; i++ )
		state.bindings [ i ] = shaders_binding ( code.reflect, names [ i ] );

	gpu::pipeline_desc desc;

	desc.compute = state.code;
	desc.layout_count = 2;
	desc.layouts [ 0 ] = state.layouts [ 0 ];
	desc.layouts [ 1 ] = state.layouts [ 1 ];
	desc.draw_data_size = 16;
	desc.name = "bent points";
	state.pipeline = gpu::pipeline_make ( on, desc );

	return state.pipeline.value && blowing_begin ( state.blowing, on, state.problem );

}

void graphics::bending_end ( bending_state& state, pool_state& pool ) {

	for ( bend_body& one : state.bodies )
		bending_drop ( state, pool, one );

	for ( const bend_corners& one : state.corners )
		pools_give ( pool.indices, one.at );

	blowing_end ( state.blowing );
	gpu::pipeline_destroy ( state.on, state.pipeline );
	gpu::shader_destroy ( state.on, state.code );

	for ( gpu::bind_layout one : state.layouts )
		gpu::bind_layout_destroy ( state.on, one );

	state = bending_state ( );

}

void graphics::bending_turn ( bending_state& state, pool_state& pool ) {

	state.triangles = 0;
	state.bent = 0;

	for ( int32_t i = state.bodies.count ( ) - 1; i >= 0; i-- ) {

		if ( pool.frame - state.bodies [ i ].used <= POOLS_REST_FRAMES )
			continue;

		bending_drop ( state, pool, state.bodies [ i ] );
		state.bodies.remove_fast ( i );

	}

	for ( int32_t i = state.corners.count ( ) - 1; i >= 0; i-- ) {

		if ( pool.frame - state.corners [ i ].used <= POOLS_REST_FRAMES )
			continue;

		pools_give ( pool.indices, state.corners [ i ].at );
		state.corners.remove_fast ( i );

	}

}

void graphics::bending_drop ( bending_state& state, pool_state& pool, bend_body& which ) {

	for ( const bend_shape& one : which.shapes )
		walking_drop ( *pool.walk, one.mesh );

	pools_give ( pool.points, which.points_at );

}

int32_t graphics::bending_body ( bending_state& state, pool_state& pool, gpu::commands list, const bend_from& from ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < state.bodies.count ( ); i++ ) {

		bend_body& one = state.bodies [ i ];

		if ( one.slot != from.slot || one.bones != from.bones.value || one.points_at.count != from.count )
			continue;

		if ( one.key == from.key ) {

			one.used = pool.frame;

			return i;

		}

		if ( one.used != pool.frame )
			found = i;

	}

	if ( found < 0 ) {

		bend_body made;

		made.slot = from.slot;
		made.bones = from.bones.value;

		if ( !pools_room ( pool, list, pool.points, from.count, made.points_at ) )
			return -1;

		state.bodies.push ( stock::move ( made ) );
		found = state.bodies.count ( ) - 1;

	}

	bend_body& body = state.bodies [ found ];

	if ( !bending_run ( state, pool, list, from, body ) || ( from.blows && !blowing_run ( state.blowing, list, pool.points.data, body.points_at.first * POOLS_POINT_PAIRS, from.count, from.blown ) ) )
		return -1;

	body.key = from.key;
	body.used = pool.frame;
	body.posed = pool.frame;
	state.bent++;

	return found;

}

bool graphics::bending_run ( bending_state& state, pool_state& pool, gpu::commands list, const bend_from& from, const bend_body& into ) {

	if ( !from.bones.value )
		return gpu::copy_buffer ( list, from.points, from.points_at, pool.points.data, into.points_at.first * POOLS_POINT_BYTES, from.count * POOLS_POINT_BYTES );

	const gpu::buffer buffers [ BENDING_BUFFERS ] = { from.points, from.bones, from.joints, pool.points.data };
	const uint32_t knobs [ 4 ] = { static_cast < uint32_t > ( from.points_at / 8 ), static_cast < uint32_t > ( from.count ), static_cast < uint32_t > ( from.first_joint ), static_cast < uint32_t > ( into.points_at.first * POOLS_POINT_PAIRS ) };
	gpu::bind_item items [ BENDING_BUFFERS ];

	for ( int32_t i = 0; i < BENDING_BUFFERS; i++ ) {

		const gpu::buffer_desc* about = gpu::buffer_about ( state.on, buffers [ i ] );

		if ( !about )
			return false;

		items [ i ].slot = state.bindings [ i ];
		items [ i ].data = buffers [ i ];
		items [ i ].size = about->size;

	}

	gpu::bind_set set = gpu::bind_set_make ( state.on, state.layouts [ 1 ], items, BENDING_BUFFERS );
	bool fine = set.value && gpu::pipeline_set ( list, state.pipeline ) && gpu::draw_data ( list, knobs, sizeof ( knobs ) ) && gpu::bind_set_use ( list, 1, set ) && gpu::dispatch ( list, static_cast < int32_t > ( ( from.count + BENDING_GROUP - 1 ) / BENDING_GROUP ), 1, 1 );

	gpu::bind_set_destroy ( state.on, set );

	return fine;

}

bool graphics::bending_corners ( bending_state& state, pool_state& pool, gpu::commands list, gpu::buffer from, int64_t& first ) {

	for ( bend_corners& one : state.corners ) {

		if ( one.from != from.value )
			continue;

		one.used = pool.frame;
		first = one.at.first;

		return true;

	}

	bend_corners made;

	made.from = from.value;
	made.used = pool.frame;

	if ( !pools_carve ( pool, list, pool.indices, from, made.at ) )
		return false;

	first = made.at.first;
	state.corners.push ( made );

	return true;

}

bool graphics::bending_shape ( bending_state& state, pool_state& pool, gpu::commands list, int32_t body, gpu::buffer indices, int32_t first_index, int32_t index_count, pool_find& out ) {

	bend_body& of = state.bodies [ body ];
	bend_shape* found = nullptr;
	int64_t corners = 0;

	if ( !bending_corners ( state, pool, list, indices, corners ) )
		return false;

	for ( bend_shape& one : of.shapes )
		if ( one.first_index == first_index && one.index_count == index_count )
			found = &one;

	if ( !found ) {

		bend_shape made;

		made.first_index = first_index;
		made.index_count = index_count;
		found = &of.shapes.push ( made );

	}

	if ( !found->mesh.value || found->key != of.key ) {

		if ( state.triangles > 0 && state.triangles + index_count / 3 > BENDING_TRIANGLES_A_FRAME )
			return false;

		if ( found->points != pool.points.data.value || found->indices != pool.indices.data.value ) {

			gpu::ray_mesh_desc desc;

			desc.points = pool.points.data;
			desc.points_offset = of.points_at.first * POOLS_POINT_BYTES;
			desc.point_bytes = POOLS_POINT_BYTES;
			desc.point_count = static_cast < int32_t > ( of.points_at.count );
			desc.indices = pool.indices.data;
			desc.indices_offset = ( corners + first_index ) * 4;
			desc.index_count = index_count;
			desc.name = "bent mesh";
			walking_drop ( *pool.walk, found->mesh );
			found->mesh = walking_make ( *pool.walk, desc );
			found->points = pool.points.data.value;
			found->indices = pool.indices.data.value;

		}

		if ( !found->mesh.value || !walking_build ( *pool.walk, list, found->mesh ) )
			return false;

		found->key = of.key;
		state.triangles += index_count / 3;

	}

	out.mesh = found->mesh;
	out.first_point = static_cast < uint32_t > ( of.points_at.first );
	out.first_index = static_cast < uint32_t > ( corners + first_index );
	out.moved = of.posed == pool.frame;

	return true;

}