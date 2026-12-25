#include "play/characters/characters.h"
#include "play/pacing/pacing.h"
#include "play/passing/passing.h"
#include "animation/skeletal/poses/poses.h"
#include "animation/skeletal/sending/sending.h"
#include "world/links/smoothing/smoothing.h"
#include "stock/math/scalar/scalar.h"
#include "world/queries/queries.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "world/lines/lines.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/positions/positions.h"

void play::characters_tick ( world::world& in, float step ) {

	if ( in.types.animator_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < character_work > works;

	characters_works ( in, works );
	characters_remember ( in, works );
	characters_rooms ( in, works );
	characters_spread ( works, [ & ] ( character_work& one, animation::animator_scratch& scratch, animation::pose& posed ) {

		characters_work_step ( one, step );

		if ( one.poses )
			characters_work_pose ( in, one, scratch, posed );

	} );

	for ( const character_work& one : works )
		characters_work_keep ( in, one );

}

void play::characters_repose ( world::world& in ) {

	if ( in.types.animator_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < character_work > works;

	characters_works ( in, works );
	characters_rooms ( in, works );
	characters_spread ( works, [ & ] ( character_work& one, animation::animator_scratch& scratch, animation::pose& posed ) {

		if ( one.made && !animation::animators_fits ( *one.made, one.run ) )
			animation::animators_reset ( *one.made, one.run );

		characters_work_pose ( in, one, scratch, posed );

	} );

}

void play::characters_remember ( world::world& in, const stock::list < character_work >& posing ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < uint8_t > swapped;

	swapped.fill ( in.entities.slots.count ( ), 0 );

	for ( const character_work& one : posing ) {

		swapped [ static_cast < int32_t > ( one.one.index ) ] = 1;

		if ( !one.poses )
			continue;

		characters_shown ( in, one );

		uint8_t* cell = world::world_write ( in, one.one, in.types.skeleton_3d );
		uint8_t now [ 8 ];

		stock::bytes_copy ( now, cell, 8 );
		stock::bytes_copy ( cell, cell + 8, 8 );
		stock::bytes_copy ( cell + 8, now, 8 );

	}

	world::query_add ( all, in.types.skeleton_3d, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			if ( swapped [ static_cast < int32_t > ( chunk.ids [ r ].index ) ] || !pacing_poses ( in, chunk.ids [ r ] ) )
				continue;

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

void play::characters_shown ( world::world& in, const character_work& one ) {

	lathe::pace_3d pace;
	lathe::skeleton_3d kept;
	animation::pose posed;
	animation::pose before;
	int32_t joints = one.model->bones.joints.count ( );
	int32_t weights = one.model->bones.weight_count;

	if ( !world::cells_read ( in, one.one, in.types.pace_3d, pace ) || !( pace.shown < 1.0f ) || !world::cells_read ( in, one.one, in.types.skeleton_3d, kept ) )
		return;

	world::store_handle now = world::cells_handle ( kept.pose );
	world::store_handle earlier = world::cells_handle ( kept.before );

	if ( !animation::skeletons_pose_read ( world::store_bytes ( in.data, now ), world::store_size ( in.data, now ), joints, weights, posed ) || !animation::skeletons_pose_read ( world::store_bytes ( in.data, earlier ), world::store_size ( in.data, earlier ), joints, weights, before ) )
		return;

	animation::poses_blend ( before, posed, pace.shown, nullptr );
	characters_pose_write ( in, one.one, before );

}

void play::characters_gather ( world::world& in, int32_t type, stock::list < world::entity >& out ) {

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < character_key > keyed;

	out.clear ( );
	world::query_add ( all, type, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			keyed.push ( { world::scene_key ( in, chunk.ids [ r ] ), chunk.ids [ r ] } );

	stock::sort_stable ( keyed, [ ] ( const character_key& a, const character_key& b ) {

		return a.key < b.key;

	} );

	for ( const character_key& one : keyed )
		out.push ( one.one );

}

void play::characters_works ( world::world& in, stock::list < character_work >& out ) {

	stock::list < world::entity > animators;

	characters_gather ( in, in.types.animator_3d, animators );
	out.reserve ( animators.count ( ) );

	for ( world::entity one : animators ) {

		character_work made;

		if ( characters_work_read ( in, one, made ) )
			out.push ( stock::move ( made ) );

	}

}

void play::characters_rooms ( world::world& in, const stock::list < character_work >& works ) {

	for ( const character_work& one : works )
		characters_pose_room ( in, one.one, one.model->bones.joints.count ( ), one.model->bones.weight_count );

}

bool play::characters_work_read ( const world::world& in, world::entity one, character_work& out ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.animator_3d );
	world::store_handle machine;

	out.one = one;
	out.poses = pacing_poses ( in, one );
	out.model = characters_model ( in, one );

	if ( !out.model || out.model->failed || !cell || !world::world_has ( in, one, in.types.skeleton_3d ) )
		return false;

	characters_input_read ( in, cell, out.input );
	stock::bytes_copy ( &machine, cell, 8 );

	const char* path = world::store_text ( in.data, machine );

	if ( path [ 0 ] ) {

		const animation::shelf_machine* found = animation::shelf_machine_find ( path );
		world::store_handle run;

		if ( !found || found->failed )
			return false;

		out.made = &found->made;
		stock::bytes_copy ( &run, cell + TYPES_ANIMATOR_3D_STATE, 8 );
		animation::animators_run_read ( world::store_bytes ( in.data, run ), world::store_size ( in.data, run ), out.run );
		world::cells_read ( in, one, in.types.gesture_3d, out.gesture );

	}

	return true;

}

void play::characters_work_out ( const character_work& one, animation::animator_scratch& scratch, animation::pose& posed ) {

	if ( one.made )
		animation::animators_pose_machine ( *one.model, *one.made, one.input, one.run, scratch, posed );
	else
		animation::animators_pose_plain ( *one.model, one.input, scratch, posed );

}

void play::characters_work_pose ( world::world& in, const character_work& one, animation::animator_scratch& scratch, animation::pose& posed ) {

	world::store_handle handle;

	characters_work_out ( one, scratch, posed );
	stock::bytes_copy ( &handle, world::world_read ( in, one.one, in.types.skeleton_3d ), 8 );
	animation::skeletons_pose_write ( posed, world::store_bytes ( in.data, handle ) );

}

void play::characters_work_state ( world::world& in, const character_work& one ) {

	stock::list < uint8_t > bytes;

	if ( one.made ) {

		animation::animators_run_write ( one.run, bytes );
		characters_buffer_set ( in, one.one, in.types.animator_3d, TYPES_ANIMATOR_3D_STATE, bytes );

	}

	characters_input_write ( in, one.one, one.input );
	characters_work_gesture ( in, one );

}

void play::characters_work_step ( character_work& one, float step ) {

	if ( one.made )
		animation::animators_step_machine ( *one.model, *one.made, one.input, one.run, step, one.out );
	else
		animation::animators_step_plain ( *one.model, one.input, step, one.out );

}

void play::characters_work_run ( character_work& one, float step ) {

	characters_work_step ( one, step );

	if ( one.made )
		passing_step ( *one.model, *one.made, step, one.gesture );

}

void play::characters_work_gesture ( world::world& in, const character_work& one ) {

	lathe::gesture_3d now;
	bool kept = world::cells_read ( in, one.one, in.types.gesture_3d, now );

	if ( !one.made || in.types.gesture_3d < 0 || ( kept ? stock::bytes_equal ( &now, &one.gesture, sizeof ( now ) ) : !passing_going ( one.gesture ) ) )
		return;

	if ( kept )
		world::cells_write ( in, one.one, in.types.gesture_3d, one.gesture );
	else
		world::cells_put ( in, one.one, in.types.gesture_3d, one.gesture );

}

bool play::characters_work_write ( const character_work& one, stock::pack_writer& out ) {

	if ( !one.made )
		animation::sending_plain_write ( *one.model, one.input, out );

	if ( !one.made )
		return true;

	if ( !animation::animators_fits ( *one.made, one.run ) )
		return false;

	animation::sending_machine_write ( *one.made, one.input, one.run, out );
	passing_write ( *one.made, one.gesture, out );

	return true;

}

bool play::characters_work_take ( character_work& one, stock::pack_reader& from ) {

	if ( !one.made )
		return animation::sending_plain_read ( *one.model, from, one.input );

	return animation::sending_machine_read ( *one.made, from, one.input, one.run ) && passing_read ( *one.model, *one.made, from, one.gesture );

}

bool play::characters_state_write ( const world::world& in, world::entity one, stock::pack_writer& out ) {

	character_work work;

	return characters_work_read ( in, one, work ) && characters_work_write ( work, out );

}

bool play::characters_state_read ( world::world& in, world::entity one, stock::pack_reader& from ) {

	character_work work;

	if ( !characters_work_read ( in, one, work ) || !characters_work_take ( work, from ) )
		return false;

	characters_work_state ( in, work );

	return true;

}

void play::characters_work_keep ( world::world& in, const character_work& one ) {

	characters_work_state ( in, one );

	if ( one.input.root_motion )
		characters_move ( in, one.one, one.out.moved, 1.0f );

	stock::bytes_copy ( world::world_write ( in, one.one, in.types.skeleton_3d ) + TYPES_SKELETON_3D_MOVED, &one.out.moved, 12 );
	characters_heard ( in, one.one, one.out.heard );

}

void play::characters_buffer_set ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::list < uint8_t >& bytes ) {

	uint8_t* cell = world::world_write ( in, one, type );
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + offset, 8 );
	world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( cell + offset, &handle, 8 );

}

uint8_t* play::characters_pose_room ( world::world& in, world::entity one, int32_t joints, int32_t weights ) {

	uint8_t* cell = world::world_write ( in, one, in.types.skeleton_3d );
	world::store_handle handle;
	int32_t size = joints * SKELETONS_TRANSFORM_BYTES + weights * 4;

	if ( !cell )
		return nullptr;

	stock::bytes_copy ( &handle, cell, 8 );

	if ( !world::store_bytes ( in.data, handle ) )
		handle = world::store_make ( in.data, size );
	else
		world::store_resize ( in.data, handle, size );

	stock::bytes_copy ( cell, &handle, 8 );
	stock::bytes_copy ( cell + TYPES_SKELETON_3D_JOINTS, &joints, 4 );
	stock::bytes_copy ( cell + TYPES_SKELETON_3D_JOINTS + 4, &weights, 4 );

	return world::store_bytes ( in.data, handle );

}

const animation::shelf_model* play::characters_model ( const world::world& in, world::entity one ) {

	const uint8_t* cell = in.types.model_3d >= 0 ? world::world_read ( in, one, in.types.model_3d ) : nullptr;
	world::store_handle handle;

	if ( !cell )
		return nullptr;

	stock::bytes_copy ( &handle, cell, 8 );

	return animation::shelf_model_find ( world::store_text ( in.data, handle ) );

}

bool play::characters_pose_read ( const world::world& in, world::entity one, const animation::skeleton& bones, animation::pose& out, const posed_sight* sight ) {

	for ( int32_t i = 0; sight && i < sight->poses.count ( ); i++ ) {

		if ( !( sight->poses [ i ].one == one ) )
			continue;

		out = sight->poses [ i ].posed;

		return true;

	}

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

void play::characters_pose_write ( world::world& in, world::entity one, const animation::pose& posed, posed_sight* sight ) {

	if ( sight ) {

		posed_character* kept = nullptr;

		for ( posed_character& each : sight->poses )
			if ( each.one == one )
				kept = &each;

		if ( !kept )
			kept = &sight->poses.emplace ( );

		kept->one = one;
		kept->posed = posed;

		return;

	}

	uint8_t* bytes = characters_pose_room ( in, one, posed.locals.count ( ), posed.weights.count ( ) );

	if ( bytes )
		animation::skeletons_pose_write ( posed, bytes );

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
	stock::bytes_copy ( cell + 28, &from.speed, 4 );
	stock::bytes_copy ( cell + 32, &from.next_time, 4 );
	stock::bytes_copy ( cell + 36, &from.fade, 4 );
	stock::bytes_copy ( cell + 40, &from.faded, 4 );
	cell [ 44 ] = from.loop;
	cell [ 45 ] = from.playing;
	cell [ 46 ] = from.root_motion;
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

void play::characters_move ( world::world& in, world::entity one, stock::vector3 moved, float share ) {

	if ( in.types.position < 0 || !world::world_has ( in, one, in.types.position ) )
		return;

	lathe::walker walks;

	if ( world::cells_read ( in, one, in.types.walker, walks ) ) {

		world::placed_transform at = world::transforms_world ( in, one );
		stock::vector3 way = stock::rotate ( stock::normalize ( at.rotation ), moved * at.scale );

		walks.carry = { walks.carry.x + way.x, walks.carry.y + way.y, walks.carry.z + way.z };
		walks.carried = stock::max ( walks.carried, share );
		world::cells_write ( in, one, in.types.walker, walks );

		return;

	}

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

bool play::characters_still ( const world::world& in, world::entity one ) {

	const world::entity_slot* slot = world::entities_slot ( in.entities, one );

	if ( !slot || !in.smooth || in.smooth->edition != in.edition )
		return false;

	const world::table& rows = in.tables [ slot->table ];
	const int32_t types [ 2 ] = { in.types.skeleton_3d, in.types.pace_3d };

	for ( int32_t type : types ) {

		int32_t column = world::table_column_of ( rows, type );

		if ( column != TABLE_NO_COLUMN && rows.chunks [ slot->chunk ].written [ column ] >= in.smooth->tick )
			return false;

	}

	return true;

}

bool play::characters_pose_shown ( const world::world& in, world::entity one, animation::pose& out ) {

	const uint8_t* cell = in.types.skeleton_3d >= 0 ? world::world_read ( in, one, in.types.skeleton_3d ) : nullptr;
	world::store_handle handle;
	world::store_handle earlier;
	uint32_t joints = 0;
	uint32_t weights = 0;
	animation::pose before;

	if ( !cell )
		return false;

	stock::bytes_copy ( &handle, cell, 8 );
	stock::bytes_copy ( &earlier, cell + 8, 8 );
	stock::bytes_copy ( &joints, cell + TYPES_SKELETON_3D_JOINTS, 4 );
	stock::bytes_copy ( &weights, cell + TYPES_SKELETON_3D_JOINTS + 4, 4 );

	if ( joints == 0 || !animation::skeletons_pose_read ( world::store_bytes ( in.data, handle ), world::store_size ( in.data, handle ), static_cast < int32_t > ( joints ), static_cast < int32_t > ( weights ), out ) )
		return false;

	float blend = pacing_blend ( in, one, in.smooth && !characters_still ( in, one ) ? stock::clamp ( in.smooth->blend, 0.0f, 1.0f ) : 1.0f );

	if ( blend < 1.0f && animation::skeletons_pose_read ( world::store_bytes ( in.data, earlier ), world::store_size ( in.data, earlier ), static_cast < int32_t > ( joints ), static_cast < int32_t > ( weights ), before ) ) {

		animation::poses_blend ( before, out, blend, nullptr );
		out = stock::move ( before );

	}

	return true;

}

bool play::characters_pose_moved ( const world::world& in, world::entity one, float back, stock::list < stock::transform >& shown, stock::list < stock::transform >& before ) {

	const world::entity_slot* slot = world::entities_slot ( in.entities, one );
	lathe::skeleton_3d cell;
	lathe::stepped_3d stepped;
	lathe::pace_3d kept;
	animation::pose now;
	animation::pose then;
	animation::pose drawn;

	shown.clear ( );
	before.clear ( );

	if ( !slot || !in.last || !world::cells_read ( in, one, in.types.skeleton_3d, cell ) || cell.joints == 0 )
		return false;

	if ( world::cells_read ( in, one, in.types.stepped_3d, stepped ) && stepped.rate > 0.0f )
		return false;

	const world::table& rows = in.tables [ slot->table ];
	const int32_t types [ 2 ] = { in.types.skeleton_3d, in.types.pace_3d };
	bool written = false;

	for ( int32_t type : types ) {

		int32_t column = world::table_column_of ( rows, type );

		written |= column != TABLE_NO_COLUMN && rows.chunks [ slot->chunk ].written [ column ] >= in.last->tick;

	}

	world::store_handle latest = world::cells_handle ( cell.pose );
	world::store_handle earlier = world::cells_handle ( cell.before );
	int32_t joints = static_cast < int32_t > ( cell.joints );
	int32_t weights = static_cast < int32_t > ( cell.weights );

	if ( !written || !animation::skeletons_pose_read ( world::store_bytes ( in.data, latest ), world::store_size ( in.data, latest ), joints, weights, now ) || !animation::skeletons_pose_read ( world::store_bytes ( in.data, earlier ), world::store_size ( in.data, earlier ), joints, weights, then ) )
		return false;

	if ( now.locals.count ( ) != then.locals.count ( ) || stock::bytes_equal ( now.locals.data ( ), then.locals.data ( ), static_cast < int64_t > ( now.locals.count ( ) ) * static_cast < int64_t > ( sizeof ( stock::transform ) ) ) || !characters_pose_shown ( in, one, drawn ) || drawn.locals.count ( ) != now.locals.count ( ) )
		return false;

	if ( world::cells_read ( in, one, in.types.pace_3d, kept ) && kept.span > 1 )
		back /= static_cast < float > ( kept.span );

	for ( int32_t j = 0; j < now.locals.count ( ); j++ ) {

		const stock::transform& at = now.locals [ j ];
		const stock::transform& was = then.locals [ j ];
		stock::transform made = drawn.locals [ j ];

		made.position = made.position - ( at.position - was.position ) * back;
		made.rotation = stock::slerp ( made.rotation, stock::normalize ( was.rotation * stock::conjugate ( at.rotation ) * made.rotation ), back );
		made.scale = made.scale - ( at.scale - was.scale ) * back;
		before.push ( made );

	}

	shown = stock::move ( drawn.locals );

	return true;

}

void play::characters_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	animation::pose posed;

	if ( !characters_pose_shown ( in, one, posed ) )
		return;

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