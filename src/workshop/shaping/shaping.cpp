#include "workshop/shaping/shaping.h"
#include "workshop/figures/figures.h"
#include "play/characters/characters.h"
#include "play/shaping/shaping.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

void workshop::shaping_shown ( const world::world& in, world::entity one, const animation::shelf_model& model, const shown_figure& shown, animation::pose& out ) {

	stock::text why;

	if ( !shown.id || world::scenes_find ( in, shown.id ) != one || !figures_preview_pose ( model, figures_machine ( in, one ), shown, out, why ) )
		out = model.rest;

	play::shaping_pose ( in, one, 0.0f, out );

}

void workshop::shaping_still ( world::world& in, const shown_figure& shown, stock::list < uint64_t >& posed ) {

	stock::list < world::entity > shaped;
	stock::list < uint64_t > ids;

	if ( in.types.skeleton_3d < 0 )
		return;

	play::shaping_gather ( in, shaped );

	for ( world::entity one : shaped )
		ids.push ( world::scene_key ( in, one ) );

	for ( uint64_t id : posed ) {

		world::entity one = world::scenes_find ( in, id );

		if ( !ids.has ( id ) && one.valid ( ) && world::world_has ( in, one, in.types.skeleton_3d ) )
			shaped.push ( one );

	}

	for ( world::entity one : shaped ) {

		const animation::shelf_model* model = play::characters_model ( in, one );
		animation::pose now;
		animation::pose wanted;

		if ( !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) )
			continue;

		shaping_shown ( in, one, *model, shown, wanted );

		if ( !play::characters_pose_read ( in, one, model->bones, now ) || animation::skeletons_pose_hash ( now ) != animation::skeletons_pose_hash ( wanted ) )
			play::characters_pose_write ( in, one, wanted );

	}

	posed = stock::move ( ids );

}