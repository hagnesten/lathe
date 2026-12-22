#include "play/posture/posture.h"
#include "play/characters/characters.h"
#include "play/pacing/pacing.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "play/probing/probing.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/leaning/leaning.h"
#include "world/queries/queries.h"
#include "world/store/store.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "physics/dynamics/queries/queries.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"

void play::posture_tick ( world::world& in, world::entity only, posed_sight* sight ) {

	posture_reach ( in, only, sight );
	posture_feet ( in, only, sight );

}

void play::posture_goals ( world::world& in, int32_t type, int32_t order_offset, world::entity only, stock::list < posture_goal >& out ) {

	out.clear ( );

	if ( type < 0 || in.types.skeleton_3d < 0 )
		return;

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, type, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			posture_goal made;

			made.holder = chunk.ids [ r ];
			made.character = world::hierarchy_parent ( in, made.holder );

			if ( !made.character.valid ( ) || !world::world_has ( in, made.character, in.types.skeleton_3d ) || !pacing_poses ( in, made.character, only ) )
				continue;

			stock::bytes_copy ( &made.order, world::world_read ( in, made.holder, type ) + order_offset, 4 );
			made.key = world::scene_key ( in, made.holder );
			out.push ( made );

		}

	}

	stock::sort_stable ( out, [ ] ( const posture_goal& a, const posture_goal& b ) {

		return a.order != b.order ? a.order < b.order : a.key < b.key;

	} );

}

bool play::posture_goal_read ( const world::world& in, world::entity holder, const animation::shelf_model& model, const world::placed_transform& body, animation::limb_goal& out, const posed_sight* sight ) {

	const uint8_t* cell = world::world_read ( in, holder, in.types.ik_3d );
	world::entity target;
	stock::vector3 offset;

	if ( !cell )
		return false;

	out = animation::limb_goal ( );
	stock::bytes_copy ( &out.kind, cell, 4 );
	out.joint = posture_joint ( in, cell, 8, model.bones );
	stock::bytes_copy ( &target, cell + 16, 8 );
	stock::bytes_copy ( &offset, cell + 24, 12 );
	stock::bytes_copy ( &out.pole, cell + 36, 12 );
	stock::bytes_copy ( &out.axis, cell + 48, 12 );
	stock::bytes_copy ( &out.weight, cell + 60, 4 );
	stock::bytes_copy ( &out.chain, cell + 64, 4 );
	stock::bytes_copy ( out.weights, cell + 68, LIMBS_CHAIN_MOST * 4 );
	stock::bytes_copy ( &out.limit, cell + 68 + LIMBS_CHAIN_MOST * 4, 4 );
	target = world::world_link ( in, target );

	stock::vector3d point = { static_cast < double > ( offset.x ), static_cast < double > ( offset.y ), static_cast < double > ( offset.z ) };

	if ( target.valid ( ) && world::entities_alive ( in.entities, target ) ) {

		world::placed_transform aimed = world::transforms_world ( in, target, sight ? &sight->moved : nullptr );
		stock::vector3 turned = stock::rotate ( aimed.rotation, offset * aimed.scale );

		point = { aimed.position.x + static_cast < double > ( turned.x ), aimed.position.y + static_cast < double > ( turned.y ), aimed.position.z + static_cast < double > ( turned.z ) };

	}

	out.target = posture_to_model ( body, point );

	return out.joint >= 0 && out.kind <= LIMBS_HOLD;

}

bool play::posture_lean ( const world::world& in, const stock::list < posture_goal >& goals, world::entity character, const animation::shelf_model& model, const world::placed_transform& body, animation::pose& posed, const posed_sight* sight ) {

	const int32_t feet [ 2 ] = { model.body.parts [ animation::anatomy_part ( 0, ANATOMY_FOOT ) ], model.body.parts [ animation::anatomy_part ( 1, ANATOMY_FOOT ) ] };
	const int32_t toes [ 2 ] = { model.body.parts [ animation::anatomy_part ( 0, ANATOMY_TOE ) ], model.body.parts [ animation::anatomy_part ( 1, ANATOMY_TOE ) ] };
	stock::list < animation::limb_goal > whole;
	stock::list < stock::transform > places;
	bool reaching = false;

	for ( const posture_goal& goal : goals ) {

		animation::limb_goal limb;

		if ( goal.character != character || !posture_goal_read ( in, goal.holder, model, body, limb, sight ) || limb.kind < LIMBS_BODY )
			continue;

		reaching = reaching || ( limb.kind == LIMBS_BODY && limb.weight > 0.0f );
		whole.push ( limb );

	}

	if ( !reaching )
		return false;

	animation::skeletons_places ( model.bones, posed, places );

	for ( int32_t f = 0; f < 2; f++ ) {

		if ( feet [ f ] < 0 )
			continue;

		animation::limb_goal hold;
		stock::vector3 forward = toes [ f ] >= 0 ? places [ toes [ f ] ].position - places [ feet [ f ] ].position : stock::vector3 { 0.0f, 0.0f, 1.0f };

		hold.kind = LIMBS_HOLD;
		hold.joint = feet [ f ];
		hold.pole = animation::leaning_bend ( model.bones, places, feet [ f ], { forward.x, 0.0f, forward.z } );
		whole.push ( hold );

	}

	return animation::leaning_solve ( model.bones, posed, model.motion_root, whole );

}

void play::posture_reach ( world::world& in, world::entity only, posed_sight* sight ) {

	stock::list < posture_goal > goals;
	stock::list < world::entity > leaned;
	animation::pose posed;

	posture_goals ( in, in.types.ik_3d, TYPES_IK_3D_ORDER, only, goals );

	for ( const posture_goal& goal : goals ) {

		const animation::shelf_model* model = characters_model ( in, goal.character );
		animation::limb_goal limb;

		if ( !model || model->failed || ( only.valid ( ) && goal.character != only ) )
			continue;

		world::placed_transform body = world::transforms_world ( in, goal.character, sight ? &sight->moved : nullptr );

		if ( !characters_pose_read ( in, goal.character, model->bones, posed, sight ) || !posture_goal_read ( in, goal.holder, *model, body, limb, sight ) )
			continue;

		bool solved = false;

		if ( limb.kind < LIMBS_BODY ) {

			solved = animation::limbs_solve ( model->bones, posed, limb );

		} else if ( !leaned.has ( goal.character ) ) {

			solved = posture_lean ( in, goals, goal.character, *model, body, posed, sight );
			leaned.push ( goal.character );

		}

		if ( solved )
			characters_pose_write ( in, goal.character, posed, sight );

	}

}

void play::posture_feet ( world::world& in, world::entity only, posed_sight* sight ) {

	if ( in.types.feet_3d < 0 || in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > walkers;

	if ( !only.valid ( ) )
		characters_gather ( in, in.types.feet_3d, walkers );
	else if ( world::world_has ( in, only, in.types.feet_3d ) )
		walkers.push ( only );

	if ( walkers.empty ( ) )
		return;

	shared_reading around ( in, false );
	animation::pose posed;
	stock::list < physics::moved_body > bodies;
	physics::query_filter seen;

	if ( sight )
		probing_moved ( in, around.of, sight->moved, bodies );

	seen.moved = &bodies;

	for ( world::entity one : walkers ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( !model || model->failed || !pacing_poses ( in, one, only ) || !characters_pose_read ( in, one, model->bones, posed, sight ) )
			continue;

		const uint8_t* cell = world::world_read ( in, one, in.types.feet_3d );
		world::placed_transform body = enclosing_seen ( in, enclosing_of ( in, one ), one, sight ? &sight->moved : nullptr );
		const int32_t feet [ 2 ] = { posture_joint ( in, cell, 0, model->bones ), posture_joint ( in, cell, 8, model->bones ) };
		stock::vector3 wanted [ 2 ];
		float drops [ 2 ] = { 0.0f, 0.0f };
		bool found [ 2 ] = { false, false };
		float weight = 1.0f;
		stock::vector3 pole;

		stock::bytes_copy ( &weight, cell + 32, 4 );
		stock::bytes_copy ( &pole, cell + 36, 12 );

		seen.frame = enclosing_find ( around.of, enclosing_of ( in, one ) );

		for ( int32_t f = 0; f < 2; f++ )
			found [ f ] = feet [ f ] >= 0 && posture_foot ( around.of, seen, one, *model, body, posed, feet [ f ], cell, wanted [ f ], drops [ f ] );

		if ( !found [ 0 ] && !found [ 1 ] )
			continue;

		float lower = stock::min ( 0.0f, stock::min ( found [ 0 ] ? drops [ 0 ] : 0.0f, found [ 1 ] ? drops [ 1 ] : 0.0f ) ) * stock::clamp ( weight, 0.0f, 1.0f );
		int32_t hips = model->motion_root;

		if ( cell [ 48 ] && hips >= 0 && lower < 0.0f ) {

			stock::list < stock::transform > places;
			int32_t parent = model->bones.joints [ hips ].parent;

			animation::skeletons_places ( model->bones, posed, places );

			stock::quaternion above = parent >= 0 ? places [ parent ].rotation : stock::quaternion ( );

			posed.locals [ hips ].position = posed.locals [ hips ].position + stock::rotate ( stock::conjugate ( above ), { 0.0f, lower, 0.0f } );

		}

		for ( int32_t f = 0; f < 2; f++ )
			if ( found [ f ] )
				animation::limbs_two_bone ( model->bones, posed, feet [ f ], wanted [ f ], pole, stock::clamp ( weight, 0.0f, 1.0f ) );

		characters_pose_write ( in, one, posed, sight );

	}

}

bool play::posture_foot ( const shared_space& around, const physics::query_filter& seen, world::entity character, const animation::shelf_model& model, const world::placed_transform& body, animation::pose& posed, int32_t foot, const uint8_t* cell, stock::vector3& wanted, float& drop ) {

	stock::list < stock::transform > places;
	float height = 0.0f;
	float above = 0.5f;
	float reach = 0.6f;
	uint32_t layers = 0xFFFFFFFFu;

	stock::bytes_copy ( &height, cell + 16, 4 );
	stock::bytes_copy ( &above, cell + 20, 4 );
	stock::bytes_copy ( &reach, cell + 24, 4 );
	stock::bytes_copy ( &layers, cell + 28, 4 );
	animation::skeletons_places ( model.bones, posed, places );

	if ( !( height > 0.0f ) && foot < model.rest_worlds.count ( ) )
		height = model.rest_worlds [ foot ].columns [ 3 ].y;

	stock::vector3 here = places [ foot ].position;
	stock::vector3d placed = posture_to_world ( body, here );
	stock::vector3 up = stock::rotate ( body.rotation, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 start = stock::vector3 { static_cast < float > ( placed.x ), static_cast < float > ( placed.y ), static_cast < float > ( placed.z ) } + up * above;
	stock::vector3 end = stock::vector3 { static_cast < float > ( placed.x ), static_cast < float > ( placed.y ), static_cast < float > ( placed.z ) } - up * reach;
	physics::query_filter filter = seen;
	physics::query_hit hit;

	filter.layers = layers;
	filter.skip = sharing_find ( around, character );

	if ( !physics::queries_ray ( around.space, start, end, filter, hit ) || !hit.hit )
		return false;

	stock::vector3 ground = posture_to_model ( body, { static_cast < double > ( hit.point.x ), static_cast < double > ( hit.point.y ), static_cast < double > ( hit.point.z ) } );

	wanted = here;
	wanted.y = ground.y + height;
	drop = wanted.y - here.y;

	return true;

}

stock::vector3 play::posture_to_model ( const world::placed_transform& body, stock::vector3d point ) {

	stock::vector3 apart = { static_cast < float > ( point.x - body.position.x ), static_cast < float > ( point.y - body.position.y ), static_cast < float > ( point.z - body.position.z ) };
	stock::vector3 turned = stock::rotate ( stock::conjugate ( stock::normalize ( body.rotation ) ), apart );

	return {

		stock::abs ( body.scale.x ) > POSTURE_SHORTEST ? turned.x / body.scale.x : turned.x,
		stock::abs ( body.scale.y ) > POSTURE_SHORTEST ? turned.y / body.scale.y : turned.y,
		stock::abs ( body.scale.z ) > POSTURE_SHORTEST ? turned.z / body.scale.z : turned.z

	};

}

stock::vector3d play::posture_to_world ( const world::placed_transform& body, stock::vector3 point ) {

	stock::vector3 turned = stock::rotate ( stock::normalize ( body.rotation ), point * body.scale );

	return { body.position.x + static_cast < double > ( turned.x ), body.position.y + static_cast < double > ( turned.y ), body.position.z + static_cast < double > ( turned.z ) };

}

int32_t play::posture_joint ( const world::world& in, const uint8_t* cell, int32_t offset, const animation::skeleton& bones ) {

	world::store_handle handle;

	stock::bytes_copy ( &handle, cell + offset, 8 );

	const char* name = world::store_text ( in.data, handle );

	return name && name [ 0 ] ? animation::skeletons_find ( bones, name ) : -1;

}