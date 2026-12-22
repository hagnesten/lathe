#include "play/swaying/swaying.h"
#include "play/pacing/pacing.h"
#include "play/posture/posture.h"
#include "play/hitting/hitting.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "world/links/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"

void play::swaying_tick ( world::world& in, float step ) {

	stock::list < posture_goal > holders;
	stock::list < int32_t > chain;
	stock::list < animation::hit_capsule > around;
	stock::list < animation::sway_tip > tips;
	animation::pose posed;

	posture_goals ( in, in.types.sway_3d, TYPES_SWAY_3D_ORDER, world::entity ( ), holders );

	for ( const posture_goal& one : holders ) {

		const animation::shelf_model* model = characters_model ( in, one.character );

		if ( !model || model->failed || !characters_pose_read ( in, one.character, model->bones, posed ) )
			continue;

		animation::sway_rule rule = swaying_rule ( in, one.holder, model->bones );

		if ( rule.joint < 0 )
			continue;

		world::placed_transform placed = world::transforms_world ( in, one.character );
		stock::transform body;

		body.rotation = stock::normalize ( placed.rotation );
		body.scale = placed.scale;
		around.clear ( );
		animation::swaying_chain ( model->bones, rule.joint, chain );

		if ( rule.clear )
			swaying_around ( in, one.character, chain, around );

		swaying_tips_read ( in, one.holder, tips );
		animation::swaying_step ( model->bones, posed, body, placed.position, rule, chain, around, pacing_step ( in, one.character, step ), tips );
		swaying_tips_write ( in, one.holder, tips );
		characters_pose_write ( in, one.character, posed );

	}

}

animation::sway_rule play::swaying_rule ( const world::world& in, world::entity holder, const animation::skeleton& bones ) {

	lathe::sway_3d kept;
	animation::sway_rule made;

	if ( !world::cells_read ( in, holder, in.types.sway_3d, kept ) )
		return made;

	const char* joint = world::cells_text ( in, kept.joint );

	made.joint = joint [ 0 ] ? animation::skeletons_find ( bones, joint ) : -1;
	made.pull = kept.pull;
	made.damping = kept.damping;
	made.air = kept.air;
	made.gravity = kept.gravity;
	made.limit = kept.limit;
	made.weight = kept.weight;
	made.clear = kept.clear;

	return made;

}

void play::swaying_around ( const world::world& in, world::entity character, const stock::list < int32_t >& chain, stock::list < animation::hit_capsule >& out ) {

	stock::vector3d origin = world::transforms_world ( in, character ).position;
	stock::vector3 away = { static_cast < float > ( origin.x ), static_cast < float > ( origin.y ), static_cast < float > ( origin.z ) };

	hitting_boxes ( in, character, out );

	for ( int32_t i = out.count ( ) - 1; i >= 0; i-- ) {

		if ( chain.find ( out [ i ].joint ) >= 0 ) {

			out.remove ( i );

			continue;

		}

		out [ i ].a = out [ i ].a - away;
		out [ i ].b = out [ i ].b - away;

	}

}

void play::swaying_tips_read ( const world::world& in, world::entity holder, stock::list < animation::sway_tip >& out ) {

	lathe::sway_3d kept;

	world::cells_read ( in, holder, in.types.sway_3d, kept );

	world::store_handle handle = world::cells_handle ( kept.state );
	int32_t size = world::store_size ( in.data, handle );

	out.clear ( );
	out.resize ( size / static_cast < int32_t > ( sizeof ( animation::sway_tip ) ) );

	if ( !out.empty ( ) )
		stock::bytes_copy ( out.data ( ), world::store_bytes ( in.data, handle ), out.count ( ) * static_cast < int32_t > ( sizeof ( animation::sway_tip ) ) );

}

void play::swaying_tips_write ( world::world& in, world::entity holder, const stock::list < animation::sway_tip >& tips ) {

	stock::list < uint8_t > bytes;

	bytes.resize ( tips.count ( ) * static_cast < int32_t > ( sizeof ( animation::sway_tip ) ) );
	stock::bytes_copy ( bytes.data ( ), tips.data ( ), bytes.count ( ) );
	characters_buffer_set ( in, holder, in.types.sway_3d, TYPES_SWAY_3D_STATE, bytes );

}