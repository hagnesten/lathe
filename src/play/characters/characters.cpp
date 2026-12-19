#include "play/characters/characters.h"
#include "animation/skeletal/poses/poses.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/math/scalar/scalar.h"
#include "world/queries/queries.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/positions/positions.h"

void play::characters_tick ( world::world& in, float step ) {

	if ( in.types.animator_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > animators;
	animation::animator_scratch scratch;
	animation::animator_output out;

	characters_remember ( in );
	characters_gather ( in, in.types.animator_3d, animators );

	for ( world::entity one : animators )
		characters_one ( in, one, step, scratch, out );

}

void play::characters_remember ( world::world& in ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.skeleton_3d, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			uint8_t* cell = world::world_write ( in, chunk.ids [ r ], in.types.skeleton_3d );
			world::store_handle now;
			world::store_handle before;

			stock::bytes_copy ( &now, cell, 8 );
			stock::bytes_copy ( &before, cell + 8, 8 );

			const uint8_t* bytes = world::store_bytes ( in.data, now );
			int32_t size = world::store_size ( in.data, now );

			if ( !bytes || size <= 0 )
				continue;

			world::store_put ( in.data, before, bytes, size );
			stock::bytes_copy ( cell + 8, &before, 8 );

		}

	}

}

void play::characters_gather ( world::world& in, int32_t type, stock::list < world::entity >& out ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	out.clear ( );
	world::query_add ( all, type, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			out.push ( chunk.ids [ r ] );

	stock::sort_stable ( out, [ & ] ( world::entity a, world::entity b ) {

		return world::scene_key ( in, a ) < world::scene_key ( in, b );

	} );

}

void play::characters_one ( world::world& in, world::entity one, float step, animation::animator_scratch& scratch, animation::animator_output& out ) {

	const animation::shelf_model* model = characters_model ( in, one );
	const uint8_t* cell = world::world_read ( in, one, in.types.animator_3d );

	if ( !model || model->failed || !cell || !world::world_has ( in, one, in.types.skeleton_3d ) )
		return;

	animation::animator_input input;
	world::store_handle machine_handle;

	characters_input_read ( in, cell, input );
	stock::bytes_copy ( &machine_handle, cell, 8 );

	const char* machine_path = world::store_text ( in.data, machine_handle );

	if ( machine_path && machine_path [ 0 ] ) {

		const animation::shelf_machine* found = animation::shelf_machine_find ( machine_path );

		if ( !found || found->failed )
			return;

		world::store_handle run_handle;
		animation::animator_run run;

		stock::bytes_copy ( &run_handle, cell + TYPES_ANIMATOR_3D_STATE, 8 );
		animation::animators_run_read ( world::store_bytes ( in.data, run_handle ), world::store_size ( in.data, run_handle ), run );
		animation::animators_step_machine ( *model, found->made, input, run, step, scratch, out );
		animation::animators_run_write ( run, scratch.bytes );
		world::store_put ( in.data, run_handle, scratch.bytes.data ( ), scratch.bytes.count ( ) );
		stock::bytes_copy ( world::world_write ( in, one, in.types.animator_3d ) + TYPES_ANIMATOR_3D_STATE, &run_handle, 8 );

	} else {

		animation::animators_step_plain ( *model, input, step, scratch, out );

	}

	characters_input_write ( in, one, input );

	if ( input.root_motion )
		characters_move ( in, one, out.moved );

	characters_pose_write ( in, one, out.posed, out.moved );
	characters_heard ( in, one, out.heard );

}

const animation::shelf_model* play::characters_model ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.model_3d >= 0 ? world::world_read ( in, one, in.types.model_3d ) : nullptr;
	world::store_handle handle;

	if ( !cell )
		return nullptr;

	stock::bytes_copy ( &handle, cell, 8 );

	return animation::shelf_model_find ( world::store_text ( in.data, handle ) );

}

bool play::characters_pose_read ( const world::world& in, world::entity one, const animation::skeleton& bones, animation::pose& out ) {

	const uint8_t* cell = in.types.skeleton_3d >= 0 ? world::world_read ( in, one, in.types.skeleton_3d ) : nullptr;
	world::store_handle handle;

	if ( !cell ) {

		animation::skeletons_rest ( bones, out );

		return false;

	}

	stock::bytes_copy ( &handle, cell, 8 );

	if ( animation::skeletons_pose_read ( world::store_bytes ( in.data, handle ), world::store_size ( in.data, handle ), bones.joints.count ( ), bones.weight_count, out ) )
		return true;

	animation::skeletons_rest ( bones, out );

	return false;

}

void play::characters_pose_write ( world::world& in, world::entity one, const animation::pose& posed, stock::vector3 moved ) {

	uint8_t* cell = world::world_write ( in, one, in.types.skeleton_3d );
	stock::list < uint8_t > bytes;
	world::store_handle handle;
	uint32_t joints = static_cast < uint32_t > ( posed.locals.count ( ) );
	uint32_t weights = static_cast < uint32_t > ( posed.weights.count ( ) );

	if ( !cell )
		return;

	animation::skeletons_pose_write ( posed, bytes );
	stock::bytes_copy ( &handle, cell, 8 );
	world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( cell, &handle, 8 );
	stock::bytes_copy ( cell + TYPES_SKELETON_3D_JOINTS, &joints, 4 );
	stock::bytes_copy ( cell + TYPES_SKELETON_3D_JOINTS + 4, &weights, 4 );
	stock::bytes_copy ( cell + TYPES_SKELETON_3D_MOVED, &moved, 12 );

}

void play::characters_input_read ( const world::world& in, const uint8_t* cell, animation::animator_input& out ) {

	world::store_handle clip;
	world::store_handle next;

	stock::bytes_copy ( &clip, cell + 8, 8 );
	stock::bytes_copy ( &next, cell + 16, 8 );

	const char* clip_name = world::store_text ( in.data, clip );
	const char* next_name = world::store_text ( in.data, next );

	out.clip = stock::text ( clip_name ? clip_name : "" );
	out.next = stock::text ( next_name ? next_name : "" );
	stock::bytes_copy ( &out.time, cell + 24, 4 );
	stock::bytes_copy ( &out.speed, cell + 28, 4 );
	stock::bytes_copy ( &out.next_time, cell + 32, 4 );
	stock::bytes_copy ( &out.fade, cell + 36, 4 );
	stock::bytes_copy ( &out.faded, cell + 40, 4 );
	out.loop = cell [ 44 ] != 0;
	out.playing = cell [ 45 ] != 0;
	out.root_motion = cell [ 46 ] != 0;
	stock::bytes_copy ( out.keys, cell + 48, ANIMATORS_KEYS * 4 );
	stock::bytes_copy ( out.values, cell + 48 + ANIMATORS_KEYS * 4, ANIMATORS_KEYS * 4 );

}

void play::characters_input_write ( world::world& in, world::entity one, const animation::animator_input& from ) {

	uint8_t* cell = world::world_write ( in, one, in.types.animator_3d );

	if ( !cell )
		return;

	stock::bytes_copy ( cell + 24, &from.time, 4 );
	stock::bytes_copy ( cell + 32, &from.next_time, 4 );
	stock::bytes_copy ( cell + 40, &from.faded, 4 );
	stock::bytes_copy ( cell + 48 + ANIMATORS_KEYS * 4, from.values, ANIMATORS_KEYS * 4 );
	stock::bytes_copy ( cell + 48, from.keys, ANIMATORS_KEYS * 4 );
	characters_text_set ( in, one, in.types.animator_3d, 8, from.clip );
	characters_text_set ( in, one, in.types.animator_3d, 16, from.next );

}

void play::characters_text_set ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::text& value ) {

	uint8_t* cell = world::world_write ( in, one, type );
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + offset, 8 );

	const char* now = world::store_text ( in.data, handle );

	if ( ( now ? stock::text ( now ) : stock::text ( ) ) == value )
		return;

	if ( value.empty ( ) && !handle.valid ( ) )
		return;

	world::store_text_set ( in.data, handle, value.get ( ) );
	stock::bytes_copy ( cell + offset, &handle, 8 );

}

void play::characters_move ( world::world& in, world::entity one, stock::vector3 moved ) {

	if ( in.types.position < 0 || !world::world_has ( in, one, in.types.position ) )
		return;

	stock::quaternion turn;
	stock::vector3 size = { 1.0f, 1.0f, 1.0f };
	stock::vector3d place;

	if ( in.types.rotation >= 0 && world::world_has ( in, one, in.types.rotation ) )
		stock::bytes_copy ( &turn, world::world_read ( in, one, in.types.rotation ), 16 );

	if ( in.types.scale >= 0 && world::world_has ( in, one, in.types.scale ) )
		stock::bytes_copy ( &size, world::world_read ( in, one, in.types.scale ), 12 );

	stock::vector3 step = stock::rotate ( stock::normalize ( turn ), moved * size );
	uint8_t* cell = world::world_write ( in, one, in.types.position );

	stock::bytes_copy ( &place, cell, 24 );
	place.x += static_cast < double > ( step.x );
	place.y += static_cast < double > ( step.y );
	place.z += static_cast < double > ( step.z );
	stock::bytes_copy ( cell, &place, 24 );

}

void play::characters_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	const uint8_t* cell = in.types.skeleton_3d >= 0 ? world::world_read ( in, one, in.types.skeleton_3d ) : nullptr;
	world::store_handle handle;
	world::store_handle earlier;
	uint32_t joints = 0;
	uint32_t weights = 0;
	animation::pose posed;
	animation::pose before;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell, 8 );
	stock::bytes_copy ( &earlier, cell + 8, 8 );
	stock::bytes_copy ( &joints, cell + TYPES_SKELETON_3D_JOINTS, 4 );
	stock::bytes_copy ( &weights, cell + TYPES_SKELETON_3D_JOINTS + 4, 4 );

	if ( joints == 0 || !animation::skeletons_pose_read ( world::store_bytes ( in.data, handle ), world::store_size ( in.data, handle ), static_cast < int32_t > ( joints ), static_cast < int32_t > ( weights ), posed ) )
		return;

	if ( in.smooth && in.smooth->blend < 1.0f && animation::skeletons_pose_read ( world::store_bytes ( in.data, earlier ), world::store_size ( in.data, earlier ), static_cast < int32_t > ( joints ), static_cast < int32_t > ( weights ), before ) ) {

		animation::poses_blend ( before, posed, stock::clamp ( in.smooth->blend, 0.0f, 1.0f ), nullptr );
		posed = stock::move ( before );

	}

	item.pose = stock::move ( posed.locals );
	item.weights = stock::move ( posed.weights );

}

void play::characters_heard ( world::world& in, world::entity one, const stock::list < animation::animator_heard >& heard ) {

	if ( in.types.animation_event_3d < 0 )
		return;

	for ( const animation::animator_heard& each : heard ) {

		uint8_t record [ TYPES_ANIMATION_EVENT_3D_SIZE ] = { };

		stock::bytes_copy ( record, &one, 8 );
		stock::bytes_copy ( record + 8, &each.clip, 4 );
		stock::bytes_copy ( record + 12, &each.key, 4 );
		stock::bytes_copy ( record + 16, &each.time, 4 );
		world::events_post ( in, in.types.animation_event_3d, record, TYPES_ANIMATION_EVENT_3D_SIZE );

	}

}