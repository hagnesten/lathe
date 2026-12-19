#include "play/hitting/hitting.h"
#include "play/characters/characters.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/quaternions/quaternions.h"

stock::transform play::hitting_body ( const world::world& in, world::entity one ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	stock::transform made;

	made.position = { static_cast < float > ( placed.position.x ), static_cast < float > ( placed.position.y ), static_cast < float > ( placed.position.z ) };
	made.rotation = stock::normalize ( placed.rotation );
	made.scale = placed.scale;

	return made;

}

bool play::hitting_boxes ( const world::world& in, world::entity one, stock::list < animation::hit_capsule >& out ) {

	const animation::shelf_model* model = characters_model ( in, one );
	stock::list < animation::bone_capsule > bones;
	animation::pose posed;

	out.clear ( );

	if ( !model || model->failed || !characters_pose_read ( in, one, model->bones, posed ) )
		return false;

	animation::hitboxes_bones ( *model, bones );
	animation::hitboxes_place ( *model, bones, posed, hitting_body ( in, one ), out );

	return true;

}

bool play::hitting_ray ( world::world& in, stock::vector3 from, stock::vector3 toward, float reach, world::entity& who, animation::hit_found& out ) {

	stock::list < world::entity > characters;
	stock::list < animation::hit_capsule > capsules;
	bool found = false;

	who = world::entity ( );
	out = animation::hit_found ( );

	if ( in.types.skeleton_3d < 0 )
		return false;

	characters_gather ( in, in.types.skeleton_3d, characters );

	for ( world::entity one : characters ) {

		animation::hit_found hit;

		if ( !hitting_boxes ( in, one, capsules ) || !animation::hitboxes_ray ( capsules, from, toward, reach, hit ) || ( found && hit.distance >= out.distance ) )
			continue;

		found = true;
		who = one;
		out = hit;

	}

	return found;

}