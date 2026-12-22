#include "play/shaping/shaping.h"
#include "play/characters/characters.h"
#include "play/pacing/pacing.h"
#include "play/stances/stances.h"
#include "play/wiring/wiring.h"

void play::shaping_gather ( world::world& in, stock::list < world::entity >& out ) {

	stock::list < world::entity > standing;

	out.clear ( );

	if ( in.types.rig_3d >= 0 )
		characters_gather ( in, in.types.rig_3d, out );

	if ( in.types.stances_3d >= 0 )
		characters_gather ( in, in.types.stances_3d, standing );

	for ( world::entity one : standing )
		if ( in.types.rig_3d < 0 || !world::world_has ( in, one, in.types.rig_3d ) )
			out.push ( one );

}

bool play::shaping_pose ( const world::world& in, world::entity one, float time, animation::pose& posed ) {

	bool stood = stances_pose ( in, one, posed );
	bool rigged = wiring_pose ( in, one, time, posed );

	return stood || rigged;

}

void play::shaping_tick ( world::world& in, world::entity only, posed_sight* sight ) {

	if ( in.types.skeleton_3d < 0 )
		return;

	stock::list < world::entity > shaped;
	animation::pose posed;
	float time = wiring_time ( in );

	shaping_gather ( in, shaped );

	for ( world::entity one : shaped ) {

		const animation::shelf_model* model = characters_model ( in, one );

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) || !pacing_poses ( in, one, only ) || ( only.valid ( ) && one != only ) )
			continue;

		if ( !world::world_has ( in, one, in.types.animator_3d ) )
			posed = model->rest;
		else if ( !characters_pose_read ( in, one, model->bones, posed, sight ) )
			continue;

		if ( shaping_pose ( in, one, time, posed ) )
			characters_pose_write ( in, one, posed, sight );

	}

}