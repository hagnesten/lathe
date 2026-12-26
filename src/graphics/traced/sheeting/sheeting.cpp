#include "graphics/traced/sheeting/sheeting.h"
#include "graphics/traced/walking/walking.h"
#include "gpu/frames/frames.h"

void graphics::sheeting_begin ( sheeting_state& state, gpu::device on ) {

	state = sheeting_state ( );
	state.on = on;

}

void graphics::sheeting_end ( sheeting_state& state, pool_state& pool ) {

	for ( sheeting_body& one : state.bodies ) {

		sheeting_clear ( state, pool, one );
		pools_give ( pool.points, one.points_at );
		pools_give ( pool.indices, one.indices_at );

	}

	state = sheeting_state ( );

}

void graphics::sheeting_turn ( sheeting_state& state, pool_state& pool ) {

	state.triangles = 0;
	state.filled = 0;

	for ( int32_t i = state.bodies.count ( ) - 1; i >= 0; i-- ) {

		sheeting_body& one = state.bodies [ i ];

		if ( pool.frame - one.used <= POOLS_REST_FRAMES )
			continue;

		sheeting_clear ( state, pool, one );
		pools_give ( pool.points, one.points_at );
		pools_give ( pool.indices, one.indices_at );
		state.bodies.remove_fast ( i );

	}

}

void graphics::sheeting_keep ( sheeting_state& state, const pool_state& pool, uint64_t key ) {

	for ( sheeting_body& one : state.bodies )
		if ( one.key == key )
			one.used = pool.frame;

}

void graphics::sheeting_clear ( sheeting_state& state, pool_state& pool, sheeting_body& which ) {

	for ( const sheeting_shape& one : which.shapes )
		walking_drop ( *pool.walk, one.mesh );

	which.shapes.clear ( );

}

int32_t graphics::sheeting_find ( const sheeting_state& state, const pool_state& pool, uint64_t key, int64_t points, int64_t corners ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < state.bodies.count ( ); i++ ) {

		const sheeting_body& one = state.bodies [ i ];

		if ( one.key == key )
			return i;

		if ( one.used == pool.frame || one.points_at.count < points || one.indices_at.count < corners || one.points_at.count > points * 3 || one.indices_at.count > corners * 3 )
			continue;

		if ( found < 0 || ( one.points == points && one.corners == corners ) )
			found = i;

	}

	return found;

}

int32_t graphics::sheeting_body_of ( sheeting_state& state, pool_state& pool, gpu::commands list, const mesh_sheet& sheet, const sheet_place& from ) {

	int64_t points = sheet.points.count ( ) / SHEET_POINT_FLOATS;
	int64_t corners = sheet.corners.count ( );
	int32_t at = sheeting_find ( state, pool, sheet.key, points, corners );

	if ( at >= 0 && state.bodies [ at ].key == sheet.key ) {

		state.bodies [ at ].used = pool.frame;

		return at;

	}

	if ( at < 0 ) {

		sheeting_body made;

		if ( !pools_room ( pool, list, pool.points, points + points / 4, made.points_at ) )
			return -1;

		if ( !pools_room ( pool, list, pool.indices, corners + corners / 4, made.indices_at ) ) {

			pools_give ( pool.points, made.points_at );

			return -1;

		}

		at = state.bodies.count ( );
		state.bodies.push ( stock::move ( made ) );

	}

	sheeting_body& body = state.bodies [ at ];

	if ( body.points != points || body.corners != corners )
		sheeting_clear ( state, pool, body );

	for ( sheeting_shape& one : body.shapes )
		one.built = false;

	body.key = 0;
	body.points = points;
	body.corners = corners;

	if ( !gpu::copy_buffer ( list, from.buffer, from.points, pool.points.data, body.points_at.first * POOLS_POINT_BYTES, points * POOLS_POINT_BYTES ) || !gpu::copy_buffer ( list, from.buffer, from.corners, pool.indices.data, body.indices_at.first * 4, corners * 4 ) )
		return -1;

	body.key = sheet.key;
	body.used = pool.frame;
	body.filled = pool.frame;
	state.filled++;

	return at;

}

bool graphics::sheeting_take ( sheeting_state& state, pool_state& pool, gpu::commands list, const mesh_sheet& sheet, const sheet_place& from, int32_t first_index, int32_t index_count, pool_find& out ) {

	int32_t at = sheeting_body_of ( state, pool, list, sheet, from );
	sheeting_shape* found = nullptr;

	if ( at < 0 )
		return false;

	sheeting_body& body = state.bodies [ at ];

	if ( body.pool_points != pool.points.data.value || body.pool_indices != pool.indices.data.value )
		sheeting_clear ( state, pool, body );

	body.pool_points = pool.points.data.value;
	body.pool_indices = pool.indices.data.value;

	for ( sheeting_shape& one : body.shapes )
		if ( one.first_index == first_index && one.index_count == index_count )
			found = &one;

	if ( !found ) {

		gpu::ray_mesh_desc desc;
		sheeting_shape made;

		desc.points = pool.points.data;
		desc.points_offset = body.points_at.first * POOLS_POINT_BYTES;
		desc.point_bytes = POOLS_POINT_BYTES;
		desc.point_count = static_cast < int32_t > ( body.points );
		desc.indices = pool.indices.data;
		desc.indices_offset = ( body.indices_at.first + first_index ) * 4;
		desc.index_count = index_count;
		desc.name = "mirrored sheet";
		made.first_index = first_index;
		made.index_count = index_count;
		made.mesh = walking_make ( *pool.walk, desc );

		if ( !made.mesh.value )
			return false;

		found = &body.shapes.push ( made );

	}

	if ( !found->built ) {

		if ( state.triangles > 0 && state.triangles + index_count / 3 > SHEETING_TRIANGLES_A_FRAME )
			return false;

		if ( !walking_build ( *pool.walk, list, found->mesh ) )
			return false;

		found->built = true;
		state.triangles += index_count / 3;

	}

	out.mesh = found->mesh;
	out.first_point = static_cast < uint32_t > ( body.points_at.first );
	out.first_index = static_cast < uint32_t > ( body.indices_at.first + first_index );
	out.moved = body.filled == pool.frame;

	return true;

}