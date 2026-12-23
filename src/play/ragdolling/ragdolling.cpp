#include "play/ragdolling/ragdolling.h"
#include "play/characters/characters.h"
#include "play/hitting/hitting.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/sharing/sharing.h"
#include "animation/skeletal/muscles/muscles.h"
#include "animation/skeletal/poses/poses.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "physics/dynamics/space/space.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void play::ragdolling_tick ( world::world& in, float step, jobs::pool* workers ) {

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
		stock::bytes_copy ( &made.layer, cell + 16, 4 );
		stock::bytes_copy ( &kept, cell + 40, 8 );

		if ( !ragdolling_plan ( in, cell, *model, made.plan ) )
			continue;

		stock::vector3 block = physics::frames_block ( enclosing_place ( in, one ).position );

		if ( !cell [ 1 ] || !animation::ragdolls_state_read ( world::store_bytes ( in.data, kept ), world::store_size ( in.data, kept ), made.plan.parts.count ( ), made.state ) )
			animation::ragdolls_start ( *model, made.plan, posed, ragdolling_body ( in, one, block ), block, made.state );

		world::cells_read ( in, one, in.types.ragdoll_3d, made.set );

		if ( made.set.muscle > 0.0f || made.set.carry > 0.0f )
			animation::ragdolls_start ( *model, made.plan, posed, ragdolling_body ( in, one, made.state.block ), made.state.block, made.wanted );

		world::world_write ( in, one, in.types.ragdoll_3d ) [ 1 ] = 1;
		dolls.push ( stock::move ( made ) );

	}

	if ( !dolls.empty ( ) )
		ragdolling_simulate ( in, dolls, pushes, step, workers );

}

stock::transform play::ragdolling_body ( const world::world& in, world::entity one, stock::vector3 block ) {

	world::placed_transform placed = enclosing_place ( in, one );
	stock::transform made;

	made.position = stock::relative ( placed.position, stock::precise ( block ) );
	made.rotation = stock::normalize ( placed.rotation );
	made.scale = placed.scale;

	return made;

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

	if ( !path [ 0 ] )
		return animation::ragdolls_plan_make ( model, mass, out );

	const animation::shelf_ragdoll* kept = animation::shelf_ragdoll_find ( model, path );

	if ( !kept || kept->failed )
		return false;

	out = kept->plan;

	return true;

}

void play::ragdolling_calm ( world::world& in, world::entity one, const animation::shelf_model& model, const stock::list < ragdolling_push >& pushes, float step ) {

	uint8_t* cell = world::world_write ( in, one, in.types.ragdoll_3d );
	world::store_handle reacting;
	stock::list < animation::reaction_joint > reactions;
	stock::list < uint8_t > bytes;
	animation::pose posed;
	float recover = 0.5f;
	float faded = 0.0f;
	float react = 5.0f;
	float stiffness = 80.0f;
	float damping = 12.0f;

	stock::bytes_copy ( &recover, cell + 4, 4 );
	stock::bytes_copy ( &faded, cell + 8, 4 );
	stock::bytes_copy ( &react, cell + 20, 4 );
	stock::bytes_copy ( &stiffness, cell + 24, 4 );
	stock::bytes_copy ( &damping, cell + 28, 4 );
	stock::bytes_copy ( &reacting, cell + 56, 8 );
	characters_pose_read ( in, one, model.bones, posed );

	if ( cell [ 1 ] ) {

		animation::pose left;

		animation::poses_copy ( posed, left );

		if ( ragdolling_limp_pose ( in, one, model, left ) ) {

			animation::skeletons_pose_write ( left, bytes );
			characters_buffer_set ( in, one, in.types.ragdoll_3d, 48, bytes );

		}

		cell [ 1 ] = 0;
		faded = 0.0f;

	}

	faded = stock::min ( faded + step, stock::max ( recover, 0.0f ) );
	stock::bytes_copy ( cell + 8, &faded, 4 );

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
		animation::ragdolls_react_write ( reactions, bytes );
		characters_buffer_set ( in, one, in.types.ragdoll_3d, 56, bytes );

	}

	if ( ragdolling_calm_pose ( in, one, model, posed ) )
		characters_pose_write ( in, one, posed );

}

void play::ragdolling_repose ( world::world& in ) {

	if ( in.types.ragdoll_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > characters;
	animation::pose posed;

	characters_gather ( in, in.types.ragdoll_3d, characters );

	for ( world::entity one : characters ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) || !characters_pose_read ( in, one, model->bones, posed ) )
			continue;

		bool limp = world::world_read ( in, one, in.types.ragdoll_3d ) [ 1 ] != 0;

		if ( limp ? ragdolling_limp_pose ( in, one, *model, posed ) : ragdolling_calm_pose ( in, one, *model, posed ) )
			characters_pose_write ( in, one, posed );

	}

}

bool play::ragdolling_limp_pose ( const world::world& in, world::entity one, const animation::shelf_model& model, animation::pose& posed ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.ragdoll_3d );
	world::store_handle kept;
	animation::ragdoll_plan plan;
	animation::ragdoll_state state;

	stock::bytes_copy ( &kept, cell + 40, 8 );

	if ( !ragdolling_plan ( in, cell, model, plan ) || !animation::ragdolls_state_read ( world::store_bytes ( in.data, kept ), world::store_size ( in.data, kept ), plan.parts.count ( ), state ) )
		return false;

	animation::ragdolls_pose ( model, plan, state, ragdolling_body ( in, one, state.block ), posed );

	return true;

}

bool play::ragdolling_calm_pose ( const world::world& in, world::entity one, const animation::shelf_model& model, animation::pose& posed ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.ragdoll_3d );
	world::store_handle left;
	world::store_handle reacting;
	stock::list < animation::reaction_joint > reactions;
	animation::pose before;
	float recover = 0.0f;
	float faded = 0.0f;

	stock::bytes_copy ( &recover, cell + 4, 4 );
	stock::bytes_copy ( &faded, cell + 8, 4 );
	stock::bytes_copy ( &left, cell + 48, 8 );
	stock::bytes_copy ( &reacting, cell + 56, 8 );
	animation::ragdolls_react_read ( world::store_bytes ( in.data, reacting ), world::store_size ( in.data, reacting ), reactions );
	animation::ragdolls_react_apply ( model.bones, reactions, posed );

	if ( !( faded < recover ) || !animation::skeletons_pose_read ( world::store_bytes ( in.data, left ), world::store_size ( in.data, left ), model.bones.joints.count ( ), model.bones.weight_count, before ) )
		return !reactions.empty ( );

	animation::poses_blend ( posed, before, 1.0f - faded / recover, nullptr );

	return true;

}

void play::ragdolling_simulate ( world::world& in, stock::list < ragdolling_doll >& dolls, const stock::list < ragdolling_push >& pushes, float step, jobs::pool* workers ) {

	physics::space space;

	{

		shared_reading around ( in, false );

		space = around.of.space;

		for ( ragdolling_doll& doll : dolls ) {

			doll.frame = enclosing_find ( around.of, enclosing_of ( in, doll.one ) );
			physics::space_remove_body ( space, sharing_find ( around.of, doll.one ) );

		}

	}

	bodies_settings ( in, false, space.settings );

	for ( ragdolling_doll& doll : dolls ) {

		uint32_t layer = doll.layer < SHAPES_LAYERS ? doll.layer : SHAPES_LAYERS - 1;
		uint64_t key = RAGDOLLING_KEY | ( static_cast < uint64_t > ( doll.one.index ) << 8 );
		world::entity within = enclosing_of ( in, doll.one );

		space.settings.layers [ layer ] &= ~( 1u << layer );
		animation::ragdolls_build ( space, doll.plan, doll.state, doll.frame, layer, key, doll.bodies, doll.joints );

		if ( doll.set.muscle > 0.0f || doll.set.carry > 0.0f )
			animation::muscles_drive ( space, doll.plan, doll.wanted, doll.bodies, doll.frame, key + RAGDOLLS_PARTS_MOST * 2, doll.set.muscle, doll.set.carry, step );

		for ( const ragdolling_push& push : pushes ) {

			if ( !( push.who == doll.one ) )
				continue;

			stock::vector3 point = stock::relative ( enclosing_point_back ( in, within, stock::precise ( push.point ) ), stock::precise ( doll.state.block ) );
			int32_t part = animation::ragdolls_part_near ( doll.plan, doll.state, point );

			if ( part >= 0 && part < doll.bodies.count ( ) )
				physics::space_impulse ( space, doll.bodies [ part ], enclosing_way_back ( in, within, push.push ), point );

		}

	}

	physics::space_step ( space, step, workers );

	for ( ragdolling_doll& doll : dolls ) {

		animation::pose posed;
		stock::list < uint8_t > bytes;

		animation::ragdolls_take ( space, doll.bodies, doll.joints, doll.state );
		characters_pose_read ( in, doll.one, doll.model->bones, posed );
		animation::ragdolls_pose ( *doll.model, doll.plan, doll.state, ragdolling_body ( in, doll.one, doll.state.block ), posed );
		characters_pose_write ( in, doll.one, posed );
		animation::ragdolls_state_write ( doll.state, bytes );
		characters_buffer_set ( in, doll.one, in.types.ragdoll_3d, 40, bytes );

	}

}