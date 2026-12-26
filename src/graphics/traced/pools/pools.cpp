#include "graphics/traced/pools/pools.h"
#include "graphics/traced/walking/walking.h"
#include "gpu/device/device.h"
#include "gpu/frames/frames.h"

void graphics::pools_begin ( pool_state& state, gpu::device on ) {

	state = pool_state ( );
	state.on = on;
	state.points.unit = POOLS_POINT_BYTES;
	state.indices.unit = 4;

}

void graphics::pools_end ( pool_state& state ) {

	for ( pool_block& one : state.blocks )
		pools_drop ( state, one );

	gpu::buffer_destroy ( state.on, state.points.data );
	gpu::buffer_destroy ( state.on, state.indices.data );
	state = pool_state ( );

}

void graphics::pools_turn ( pool_state& state ) {

	state.frame = gpu::frame_number ( state.on );
	state.triangles = 0;

	for ( int32_t i = state.blocks.count ( ) - 1; i >= 0; i-- ) {

		if ( state.frame - state.blocks [ i ].used <= POOLS_REST_FRAMES )
			continue;

		pools_drop ( state, state.blocks [ i ] );
		state.blocks.remove_fast ( i );

	}

}

bool graphics::pools_take ( pool_state& state, gpu::commands list, gpu::buffer points, gpu::buffer indices, int32_t first_index, int32_t index_count, pool_find& out ) {

	pool_block* block = nullptr;

	for ( pool_block& one : state.blocks )
		if ( one.points.value == points.value && one.indices.value == indices.value )
			block = &one;

	if ( block )
		block->used = state.frame;

	for ( int32_t i = 0; block && i < block->shapes.count ( ); i++ ) {

		const pool_shape& one = block->shapes [ i ];

		if ( one.first_index != first_index || one.index_count != index_count )
			continue;

		out.mesh = one.mesh;
		out.first_point = static_cast < uint32_t > ( block->points_at.first );
		out.first_index = static_cast < uint32_t > ( block->indices_at.first + first_index );

		return true;

	}

	if ( ( state.triangles > 0 && state.triangles + index_count / 3 > POOLS_TRIANGLES_A_FRAME ) || walking_full ( *state.walk ) )
		return false;

	if ( !block ) {

		pool_block made;

		made.points = points;
		made.indices = indices;
		made.used = state.frame;

		if ( !pools_carve ( state, list, state.points, points, made.points_at ) )
			return false;

		if ( !pools_carve ( state, list, state.indices, indices, made.indices_at ) ) {

			pools_give ( state.points, made.points_at );

			return false;

		}

		block = &state.blocks.push ( stock::move ( made ) );

	}

	gpu::ray_mesh_desc desc;
	pool_shape shape;

	desc.points = state.points.data;
	desc.points_offset = block->points_at.first * POOLS_POINT_BYTES;
	desc.point_bytes = POOLS_POINT_BYTES;
	desc.point_count = static_cast < int32_t > ( block->points_at.count );
	desc.indices = state.indices.data;
	desc.indices_offset = ( block->indices_at.first + first_index ) * 4;
	desc.index_count = index_count;
	desc.name = "mirrored mesh";
	shape.first_index = first_index;
	shape.index_count = index_count;
	shape.mesh = walking_make ( *state.walk, desc );

	if ( !walking_build ( *state.walk, list, shape.mesh ) ) {

		walking_drop ( *state.walk, shape.mesh );

		return false;

	}

	state.triangles += index_count / 3;
	block->shapes.push ( shape );
	out.mesh = shape.mesh;
	out.first_point = static_cast < uint32_t > ( block->points_at.first );
	out.first_index = static_cast < uint32_t > ( block->indices_at.first + first_index );

	return true;

}

bool graphics::pools_carve ( pool_state& state, gpu::commands list, pool_side& side, gpu::buffer from, pool_hole& out ) {

	const gpu::buffer_desc* about = gpu::buffer_about ( state.on, from );

	if ( !about )
		return false;

	int64_t bytes = about->size;

	if ( !pools_room ( state, list, side, bytes / side.unit, out ) )
		return false;

	if ( gpu::copy_buffer ( list, from, 0, side.data, out.first * side.unit, out.count * side.unit ) )
		return true;

	pools_give ( side, out );

	return false;

}

bool graphics::pools_room ( pool_state& state, gpu::commands list, pool_side& side, int64_t count, pool_hole& out ) {

	out.count = count;

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		for ( int32_t i = 0; i < side.holes.count ( ); i++ ) {

			pool_hole& hole = side.holes [ i ];

			if ( hole.count < out.count )
				continue;

			out.first = hole.first;
			hole.first += out.count;
			hole.count -= out.count;

			if ( hole.count == 0 )
				side.holes.remove ( i );

			return true;

		}

		if ( turn == 1 || !pools_grow ( state, list, side, out.count ) )
			return false;

	}

	return false;

}

bool graphics::pools_grow ( pool_state& state, gpu::commands list, pool_side& side, int64_t least ) {

	gpu::buffer_desc desc;
	int64_t room = side.room > 0 ? side.room : POOLS_FIRST_ROOM;

	while ( room < side.room + least )
		room *= 2;

	desc.size = room * side.unit;
	desc.uses = GPU_BUFFER_STORAGE | GPU_BUFFER_RAYS | GPU_BUFFER_COPY_TARGET | GPU_BUFFER_COPY_SOURCE;
	desc.name = "mirrored shapes";

	if ( desc.size > gpu::device_limits ( state.on ).storage_range_most )
		return false;

	gpu::buffer made = gpu::buffer_make ( state.on, desc );

	if ( !made.value || ( side.room > 0 && !gpu::copy_buffer ( list, side.data, 0, made, 0, side.room * side.unit ) ) ) {

		gpu::buffer_destroy ( state.on, made );

		return false;

	}

	gpu::buffer_destroy ( state.on, side.data );
	pools_give ( side, { side.room, room - side.room } );
	side.data = made;
	side.room = room;

	return true;

}

void graphics::pools_give ( pool_side& side, const pool_hole& back ) {

	int32_t at = 0;

	while ( at < side.holes.count ( ) && side.holes [ at ].first < back.first )
		at++;

	side.holes.insert ( at, back );

	for ( int32_t i = at + 1; i >= at; i-- ) {

		if ( i < 1 || i >= side.holes.count ( ) || side.holes [ i - 1 ].first + side.holes [ i - 1 ].count != side.holes [ i ].first )
			continue;

		side.holes [ i - 1 ].count += side.holes [ i ].count;
		side.holes.remove ( i );

	}

}

void graphics::pools_drop ( pool_state& state, pool_block& which ) {

	for ( const pool_shape& one : which.shapes )
		walking_drop ( *state.walk, one.mesh );

	pools_give ( state.points, which.points_at );
	pools_give ( state.indices, which.indices_at );

}