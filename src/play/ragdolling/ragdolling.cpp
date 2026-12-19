#include "play/ragdolling/ragdolling.h"
#include "play/characters/characters.h"
#include "play/hitting/hitting.h"
#include "play/bodies/bodies.h"
#include "animation/skeletal/poses/poses.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"
#include "os/files/files/files.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void play::ragdolling_tick ( world::world& in, float step ) {

	if ( in.types.ragdoll_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < ragdolling_push > pushes;
	stock::list < world::entity > characters;
	stock::list < ragdolling_doll > dolls;
	animation::pose posed;

	ragdolling_hits ( in, pushes );
	characters_gather ( in, in.types.ragdoll_3d, characters );

	for ( world::entity one : characters ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) || !characters_pose_read ( in, one, model->bones, posed ) )
			continue;

		const uint8_t* cell = world::world_read ( in, one, in.types.ragdoll_3d );

		if ( !cell [ 0 ] ) {

			ragdolling_calm ( in, one, *model, pushes, step );

			continue;

		}

		ragdolling_doll made;
		world::store_handle kept;

		made.one = one;
		made.model = model;
		made.body = hitting_body ( in, one );
		stock::bytes_copy ( &made.layer, cell + 16, 4 );
		stock::bytes_copy ( &kept, cell + 40, 8 );

		if ( !ragdolling_plan ( in, cell, *model, made.plan ) )
			continue;

		if ( !cell [ 1 ] || !animation::ragdolls_state_read ( world::store_bytes ( in.data, kept ), world::store_size ( in.data, kept ), made.plan.parts.count ( ), made.state ) )
			animation::ragdolls_start ( *model, made.plan, posed, made.body, made.state );

		world::world_write ( in, one, in.types.ragdoll_3d ) [ 1 ] = 1;
		dolls.push ( stock::move ( made ) );

	}

	if ( !dolls.empty ( ) )
		ragdolling_simulate ( in, dolls, pushes, step );

}

void play::ragdolling_hits ( world::world& in, stock::list < ragdolling_push >& out ) {

	int32_t count = 0;
	const uint8_t* events = in.types.hit_3d >= 0 ? world::events_read ( in, in.types.hit_3d, count ) : nullptr;

	out.clear ( );

	for ( int32_t e = 0; events && e < count; e++ ) {

		ragdolling_push made;
		const uint8_t* at = events + e * TYPES_HIT_3D_SIZE;

		stock::bytes_copy ( &made.who, at, 8 );
		stock::bytes_copy ( &made.point, at + 8, 12 );
		stock::bytes_copy ( &made.push, at + 20, 12 );
		out.push ( made );

	}

}

bool play::ragdolling_plan ( const world::world& in, const uint8_t* cell, const animation::shelf_model& model, animation::ragdoll_plan& out ) {

	world::store_handle described;
	float mass = 70.0f;

	stock::bytes_copy ( &described, cell + 32, 8 );
	stock::bytes_copy ( &mass, cell + 12, 4 );

	const char* path = world::store_text ( in.data, described );

	if ( !path || !path [ 0 ] )
		return animation::ragdolls_plan_make ( model, mass, out );

	stock::list < uint8_t > bytes;
	stock::text why;

	if ( os::file_load ( animation::shelf_full ( path ), bytes ) != os::file_error::NONE )
		return false;

	return animation::ragdolls_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), model, out, why );

}

void play::ragdolling_calm ( world::world& in, world::entity one, const animation::shelf_model& model, const stock::list < ragdolling_push >& pushes, float step ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.ragdoll_3d );
	world::store_handle kept;
	world::store_handle back;
	world::store_handle reacting;
	stock::list < animation::reaction_joint > reactions;
	stock::list < uint8_t > bytes;
	animation::pose posed;
	animation::pose before;
	float recover = 0.5f;
	float faded = 0.0f;
	float react = 5.0f;
	float stiffness = 80.0f;
	float damping = 12.0f;
	bool changed = false;

	stock::bytes_copy ( &recover, cell + 4, 4 );
	stock::bytes_copy ( &faded, cell + 8, 4 );
	stock::bytes_copy ( &react, cell + 20, 4 );
	stock::bytes_copy ( &stiffness, cell + 24, 4 );
	stock::bytes_copy ( &damping, cell + 28, 4 );
	stock::bytes_copy ( &kept, cell + 40, 8 );
	stock::bytes_copy ( &back, cell + 48, 8 );
	stock::bytes_copy ( &reacting, cell + 56, 8 );
	characters_pose_read ( in, one, model.bones, posed );

	if ( cell [ 1 ] ) {

		animation::ragdoll_plan plan;
		animation::ragdoll_state state;

		if ( ragdolling_plan ( in, cell, model, plan ) && animation::ragdolls_state_read ( world::store_bytes ( in.data, kept ), world::store_size ( in.data, kept ), plan.parts.count ( ), state ) ) {

			animation::poses_copy ( posed, before );
			animation::ragdolls_pose ( model, plan, state, hitting_body ( in, one ), before );
			animation::skeletons_pose_write ( before, bytes );
			ragdolling_buffer ( in, one, in.types.ragdoll_3d, 48, bytes );
			stock::bytes_copy ( &back, world::world_read ( in, one, in.types.ragdoll_3d ) + 48, 8 );

		}

		uint8_t* writing = world::world_write ( in, one, in.types.ragdoll_3d );
		float zero = 0.0f;

		writing [ 1 ] = 0;
		stock::bytes_copy ( writing + 8, &zero, 4 );
		faded = 0.0f;

	}

	animation::ragdolls_react_read ( world::store_bytes ( in.data, reacting ), world::store_size ( in.data, reacting ), reactions );

	bool pushed = false;

	for ( const ragdolling_push& one_push : pushes ) {

		if ( !( one_push.who == one ) )
			continue;

		stock::list < animation::hit_capsule > capsules;
		stock::list < stock::transform > places;
		stock::transform body = hitting_body ( in, one );

		if ( !hitting_boxes ( in, one, capsules ) || capsules.empty ( ) )
			continue;

		int32_t nearest = animation::hitboxes_nearest ( capsules, one_push.point );

		animation::skeletons_places ( model.bones, posed, places );

		for ( stock::transform& place : places )
			place = stock::transform_combine ( body, place );

		animation::ragdolls_react_hit ( model.bones, places, capsules [ nearest ].joint, one_push.point, one_push.push, react, reactions );
		pushed = true;

	}

	if ( !reactions.empty ( ) || pushed ) {

		animation::ragdolls_react_step ( reactions, stiffness, damping, step );
		animation::ragdolls_react_apply ( model.bones, reactions, posed );
		animation::ragdolls_react_write ( reactions, bytes );
		ragdolling_buffer ( in, one, in.types.ragdoll_3d, 56, bytes );
		changed = true;

	}

	if ( recover > 0.0f && faded < recover && animation::skeletons_pose_read ( world::store_bytes ( in.data, back ), world::store_size ( in.data, back ), model.bones.joints.count ( ), model.bones.weight_count, before ) ) {

		animation::poses_blend ( before, posed, faded / recover, nullptr );
		animation::poses_copy ( before, posed );
		faded = stock::min ( faded + step, recover );
		stock::bytes_copy ( world::world_write ( in, one, in.types.ragdoll_3d ) + 8, &faded, 4 );
		changed = true;

	}

	if ( !changed )
		return;

	stock::vector3 moved;

	stock::bytes_copy ( &moved, world::world_read ( in, one, in.types.skeleton_3d ) + TYPES_SKELETON_3D_MOVED, 12 );
	characters_pose_write ( in, one, posed, moved );

}

void play::ragdolling_simulate ( world::world& in, stock::list < ragdolling_doll >& dolls, const stock::list < ragdolling_push >& pushes, float step ) {

	physics::space space;
	stock::list < world::entity > owners;
	stock::list < uint8_t > resting;

	if ( !bodies_build ( in, false, space, owners, resting ) )
		return;

	for ( int32_t i = owners.count ( ) - 1; i >= 0; i-- )
		for ( const ragdolling_doll& doll : dolls )
			if ( owners [ i ] == doll.one )
				physics::space_remove_body ( space, i );

	for ( ragdolling_doll& doll : dolls ) {

		uint32_t layer = doll.layer < SHAPES_LAYERS ? doll.layer : SHAPES_LAYERS - 1;
		uint64_t key = RAGDOLLING_KEY | ( static_cast < uint64_t > ( doll.one.index ) << 8 );

		space.settings.layers [ layer ] &= ~( 1u << layer );
		animation::ragdolls_build ( space, doll.plan, doll.state, layer, key, doll.bodies, doll.joints );

		for ( const ragdolling_push& push : pushes ) {

			if ( !( push.who == doll.one ) )
				continue;

			int32_t part = animation::ragdolls_part_near ( doll.plan, doll.state, push.point );

			if ( part >= 0 && part < doll.bodies.count ( ) )
				physics::space_impulse ( space, doll.bodies [ part ], push.push, push.point );

		}

	}

	physics::space_step ( space, step );

	for ( ragdolling_doll& doll : dolls ) {

		animation::pose posed;
		stock::list < uint8_t > bytes;
		stock::vector3 moved;

		animation::ragdolls_take ( space, doll.bodies, doll.joints, doll.state );
		animation::ragdolls_limit ( doll.plan, doll.state );
		characters_pose_read ( in, doll.one, doll.model->bones, posed );
		animation::ragdolls_pose ( *doll.model, doll.plan, doll.state, doll.body, posed );
		stock::bytes_copy ( &moved, world::world_read ( in, doll.one, in.types.skeleton_3d ) + TYPES_SKELETON_3D_MOVED, 12 );
		characters_pose_write ( in, doll.one, posed, moved );
		animation::ragdolls_state_write ( doll.state, bytes );
		ragdolling_buffer ( in, doll.one, in.types.ragdoll_3d, 40, bytes );

	}

}

void play::ragdolling_buffer ( world::world& in, world::entity one, int32_t type, int32_t offset, const stock::list < uint8_t >& bytes ) {

	uint8_t* cell = world::world_write ( in, one, type );
	world::store_handle handle;

	if ( !cell )
		return;

	stock::bytes_copy ( &handle, cell + offset, 8 );
	world::store_put ( in.data, handle, bytes.data ( ), bytes.count ( ) );
	stock::bytes_copy ( cell + offset, &handle, 8 );

}