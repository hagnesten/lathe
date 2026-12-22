#include "play/tying/tying.h"
#include "play/characters/characters.h"
#include "play/posture/posture.h"
#include "world/cells/cells.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"

void play::tying_tick ( world::world& in, world::entity only, posed_sight* sight ) {

	stock::list < posture_goal > holders;
	animation::pose posed;

	posture_goals ( in, in.types.tie_3d, TYPES_TIE_3D_ORDER, only, holders );

	for ( const posture_goal& one : holders ) {

		const animation::shelf_model* model = characters_model ( in, one.character );
		animation::tie_rule rule;

		if ( !model || model->failed || ( only.valid ( ) && one.character != only ) || !tying_rule ( in, one.holder, one.character, model->bones, rule, sight ) || !characters_pose_read ( in, one.character, model->bones, posed, sight ) )
			continue;

		if ( animation::ties_solve ( model->bones, posed, rule ) )
			characters_pose_write ( in, one.character, posed, sight );

	}

}

bool play::tying_rule ( const world::world& in, world::entity holder, world::entity character, const animation::skeleton& bones, animation::tie_rule& out, const posed_sight* sight ) {

	const float degree = stock::pi_float / 180.0f;
	lathe::tie_3d kept;
	world::entity target;

	if ( !world::cells_read ( in, holder, in.types.tie_3d, kept ) )
		return false;

	const char* joint = world::cells_text ( in, kept.joint );
	const char* source = world::cells_text ( in, kept.source );

	out.kind = kept.kind;
	out.joint = joint [ 0 ] ? animation::skeletons_find ( bones, joint ) : -1;
	out.source = -1;
	out.offset = { kept.offset.x, kept.offset.y, kept.offset.z };
	out.turned = stock::from_euler ( kept.turned.x * degree, kept.turned.y * degree, kept.turned.z * degree );
	out.across = { kept.across.x, kept.across.y, kept.across.z };
	out.turn = kept.turn;
	out.axis = { kept.axis.x, kept.axis.y, kept.axis.z };
	out.up = { kept.up.x, kept.up.y, kept.up.z };
	out.weight = kept.weight;
	out.keep = kept.keep;
	stock::bytes_copy ( &target, &kept.target, sizeof ( target ) );
	target = world::world_link ( in, target );

	if ( !target.valid ( ) || target == character ) {

		out.source = source [ 0 ] ? animation::skeletons_find ( bones, source ) : -1;

		return out.joint >= 0 && out.source >= 0;

	}

	return out.joint >= 0 && tying_place ( in, target, source, world::transforms_world ( in, character, sight ? &sight->moved : nullptr ), out.place, sight );

}

bool play::tying_place ( const world::world& in, world::entity target, const char* source, const world::placed_transform& body, stock::transform& out, const posed_sight* sight ) {

	if ( !world::entities_alive ( in.entities, target ) )
		return false;

	world::placed_transform placed = world::transforms_world ( in, target, sight ? &sight->moved : nullptr );

	if ( source [ 0 ] ) {

		const animation::shelf_model* model = characters_model ( in, target );
		animation::pose posed;
		stock::list < stock::transform > places;

		if ( !model || model->failed || !characters_pose_read ( in, target, model->bones, posed, sight ) )
			return false;

		int32_t joint = animation::skeletons_find ( model->bones, source );

		if ( joint < 0 )
			return false;

		animation::skeletons_places ( model->bones, posed, places );
		placed.position = posture_to_world ( placed, places [ joint ].position );
		placed.rotation = stock::normalize ( placed.rotation * places [ joint ].rotation );
		placed.scale = placed.scale * places [ joint ].scale;

	}

	out.position = posture_to_model ( body, placed.position );
	out.rotation = stock::normalize ( stock::conjugate ( stock::normalize ( body.rotation ) ) * placed.rotation );
	out.scale = {

		stock::abs ( body.scale.x ) > POSTURE_SHORTEST ? placed.scale.x / body.scale.x : placed.scale.x,
		stock::abs ( body.scale.y ) > POSTURE_SHORTEST ? placed.scale.y / body.scale.y : placed.scale.y,
		stock::abs ( body.scale.z ) > POSTURE_SHORTEST ? placed.scale.z / body.scale.z : placed.scale.z

	};

	return true;

}