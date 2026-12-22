#include "play/hitting/hitting.h"
#include "animation/posing/posing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"

stock::transform play::hitting_body ( const world::world& in, world::entity one, const posed_sight* sight ) {

	world::placed_transform placed = world::transforms_world ( in, one, sight ? &sight->moved : nullptr );
	stock::transform made;

	made.position = { static_cast < float > ( placed.position.x ), static_cast < float > ( placed.position.y ), static_cast < float > ( placed.position.z ) };
	made.rotation = stock::normalize ( placed.rotation );
	made.scale = placed.scale;

	return made;

}

bool play::hitting_boxes ( const world::world& in, world::entity one, stock::list < animation::hit_capsule >& out, const posed_sight* sight ) {

	const animation::shelf_model* model = characters_model ( in, one );
	stock::list < animation::bone_capsule > bones;
	animation::pose posed;

	out.clear ( );

	if ( !model || model->failed || !characters_pose_read ( in, one, model->bones, posed, sight ) )
		return false;

	animation::hitboxes_bones ( *model, bones );
	animation::hitboxes_place ( *model, bones, posed, hitting_body ( in, one, sight ), out );

	return true;

}

bool play::hitting_ray ( world::world& in, stock::vector3 from, stock::vector3 toward, float reach, world::entity& who, animation::hit_found& out, world::entity skip, const hitting_poser* poser ) {

	stock::list < world::entity > characters;
	stock::list < animation::hit_capsule > capsules;
	posed_sight* sight = poser ? poser->sight : nullptr;
	bool found = false;

	who = world::entity ( );
	out = animation::hit_found ( );

	if ( in.types.skeleton_3d < 0 )
		return false;

	characters_gather ( in, in.types.skeleton_3d, characters );

	for ( world::entity one : characters ) {

		animation::hit_found hit;

		if ( one == skip || !hitting_crosses ( in, one, from, toward, reach, sight ) )
			continue;

		if ( poser )
			poser->pose ( poser->given, in, one );

		if ( !hitting_boxes ( in, one, capsules, sight ) || !animation::hitboxes_ray ( capsules, from, toward, reach, hit ) || ( found && hit.distance >= out.distance ) )
			continue;

		found = true;
		who = one;
		out = hit;

	}

	return found;

}

bool play::hitting_crosses ( const world::world& in, world::entity one, stock::vector3 from, stock::vector3 toward, float reach, const posed_sight* sight ) {

	const animation::shelf_model* model = characters_model ( in, one );
	stock::list < float > lengths;
	float longest = 0.0f;

	if ( !model || model->failed )
		return false;

	lengths.fill ( model->bones.joints.count ( ), 0.0f );

	for ( int32_t joint : model->bones.order ) {

		const animation::skeleton_joint& bone = model->bones.joints [ joint ];

		lengths [ joint ] = ( bone.parent >= 0 ? lengths [ bone.parent ] : 0.0f ) + stock::length ( bone.rest.position );
		longest = stock::max ( longest, lengths [ joint ] );

	}

	stock::transform body = hitting_body ( in, one, sight );
	float size = stock::max ( stock::abs ( body.scale.x ), stock::max ( stock::abs ( body.scale.y ), stock::abs ( body.scale.z ) ) );
	float radius = ( longest * HITTING_STRETCH + HITTING_MARGIN ) * size;
	stock::vector3 line = stock::normalize ( toward );
	stock::vector3 apart = body.position - from;
	stock::vector3 nearest = apart - line * stock::clamp ( stock::dot ( apart, line ), 0.0f, reach );

	return stock::dot ( nearest, nearest ) <= radius * radius;

}

bool play::hitting_parts ( world::world& in, const lathe::part_ray& ray, lathe::part_hit& out ) {

	return hitting_parts_posed ( in, ray, nullptr, out );

}

bool play::hitting_parts_posed ( world::world& in, const lathe::part_ray& ray, const hitting_poser* poser, lathe::part_hit& out ) {

	world::entity skip;
	world::entity who;
	animation::hit_found found;

	stock::bytes_copy ( &skip, &ray.ignore, 8 );
	out = lathe::part_hit ( );

	if ( !hitting_ray ( in, { ray.from.x, ray.from.y, ray.from.z }, { ray.direction.x, ray.direction.y, ray.direction.z }, ray.distance, who, found, skip, poser ) )
		return false;

	stock::bytes_copy ( &out.what, &who, 8 );
	out.bone = animation::posing_key ( characters_model ( in, who )->bones.joints [ found.joint ].name.get ( ) );
	out.point = { found.point.x, found.point.y, found.point.z };
	out.normal = { found.normal.x, found.normal.y, found.normal.z };
	out.distance = found.distance;

	return true;

}