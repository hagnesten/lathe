#include "workshop/flattening/flattening.h"
#include "workshop/playing/playing.h"
#include "play/flattening/flatten/flatten.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "world/links/transforms/transforms.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/entities/entities.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::flattening_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.arguments.push ( actions_argument ( "by", argument_kind::WHOLE, "How many turn steps: 1 turns the view right by the flatten's step, -1 left", false, "1" ) );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity with the flatten, as @id; none for the selected one or the scene's first", false, "none" ) );
	made.arguments [ 0 ].least = -FLATTENING_STEPS_MOST;
	made.arguments [ 0 ].most = FLATTENING_STEPS_MOST;
	made.name = stock::text ( "flatten_turn" );
	made.title = stock::text ( "Turn flattened view" );
	made.description = stock::text ( "Turns a flattened 3D scene's view about the up axis by its turn step, a quarter turn by default. While playing, the game turns on its next tick, rebuilding the 2D collision for the new view; in the editor it changes the scene's view and its camera as one step." );
	made.menu = stock::text ( "Entity/Turn flattened view" );
	made.keywords = stock::text ( "flatten rotate turn view quarter 2d 3d perspective world camera" );
	made.needs = ACTION_NEEDS_DOCUMENT;
	made.journaled = true;
	made.run = flattening_turn;
	actions_register ( registry, made, why );

}

world::entity workshop::flattening_level ( const world::world& in, uint64_t asked, const stock::list < uint64_t >& selection ) {

	if ( in.types.flatten_3d < 0 )
		return world::entity ( );

	if ( asked ) {

		world::entity one = world::scenes_find ( in, asked );

		return one.valid ( ) && world::world_has ( in, one, in.types.flatten_3d ) ? one : world::entity ( );

	}

	for ( uint64_t id : selection ) {

		world::entity one = world::scenes_find ( in, id );

		if ( one.valid ( ) && world::world_has ( in, one, in.types.flatten_3d ) )
			return one;

	}

	return play::flatten_find ( in );

}

bool workshop::flattening_turn ( action_context& at, const action_values& given, action_result& out ) {

	int32_t steps = static_cast < int32_t > ( playing_whole ( given.get ( "by" ) ) );
	uint64_t asked = actions_id ( given.get ( "id" ) );

	if ( steps == 0 ) {

		out.message = stock::text ( "a turn of no steps leaves the view as it is" );

		return false;

	}

	if ( at.play && at.play->playing && at.play->in ) {

		world::world& in = *at.play->in;
		world::entity level = flattening_level ( in, asked, at.selection );
		lathe::flatten_3d settings;

		if ( !play::flatten_read ( in, level, settings ) ) {

			out.message = stock::text ( "the game has no flatten_3d to turn" );

			return false;

		}

		settings.request += steps;
		play::flatten_write ( in, level, settings );
		out.message = stock::text ( stock::writer ( ).add ( "the view turns by " ).real ( settings.step * static_cast < float > ( steps ) ).add ( " degrees on the next tick" ).get ( ) );
		out.value = stock::text ( stock::writer ( ).number ( settings.request ).get ( ) );

		return true;

	}

	world::entity level = flattening_level ( *at.doc->in, asked, at.selection );

	if ( !level.valid ( ) ) {

		out.message = stock::text ( "there is no entity with a flatten_3d to turn" );

		return false;

	}

	return flattening_turn_stopped ( at, level, steps, out );

}

bool workshop::flattening_turn_stopped ( action_context& at, world::entity level, int32_t steps, action_result& out ) {

	const world::world& in = *at.doc->in;
	lathe::flatten_3d settings;

	play::flatten_read ( in, level, settings );
	play::flatten_turn ( settings, steps );
	settings.turning = 0.0f;
	settings.from = settings.turn;

	play::flat_view view = play::silhouettes_view ( settings.turn );
	uint64_t id = world::scene_key ( in, level );
	stock::writer turn;
	stock::writer right;
	stock::writer toward;

	turn.real ( settings.turn );
	right.real ( view.right.x ).letter ( ' ' ).real ( view.right.y ).letter ( ' ' ).real ( view.right.z );
	toward.real ( view.toward.x ).letter ( ' ' ).real ( view.toward.y ).letter ( ' ' ).real ( view.toward.z );

	bool fine = journal_set ( *at.doc, id, "flatten_3d.turn", turn.get ( ) ) && journal_set ( *at.doc, id, "flatten_3d.right", right.get ( ) ) && journal_set ( *at.doc, id, "flatten_3d.toward", toward.get ( ) );
	world::entity camera = play::flatten_camera ( in, level );

	if ( fine && camera.valid ( ) && !world::hierarchy_parent ( in, camera ).valid ( ) ) {

		stock::quaternion yaw = play::silhouettes_yaw ( settings.turn );
		stock::vector3d where = world::transforms_world ( in, camera ).position;
		world::entity follow;
		stock::writer rotation;

		stock::bytes_copy ( &follow, &settings.follow, 8 );

		if ( follow.valid ( ) && world::entities_alive ( in.entities, follow ) && world::transforms_placed ( in, follow ) ) {

			stock::vector3d target = world::transforms_world ( in, follow ).position;
			double back = static_cast < double > ( settings.distance );

			where = { target.x + view.toward.x * back, target.y, target.z + view.toward.z * back };

		}

		stock::writer position;

		position.real ( where.x ).letter ( ' ' ).real ( where.y ).letter ( ' ' ).real ( where.z );
		rotation.real ( yaw.x ).letter ( ' ' ).real ( yaw.y ).letter ( ' ' ).real ( yaw.z ).letter ( ' ' ).real ( yaw.w );

		uint64_t eye = world::scene_key ( in, camera );

		fine = journal_set ( *at.doc, eye, "rotation.value", rotation.get ( ) ) && journal_set ( *at.doc, eye, "position.value", position.get ( ) );

	}

	if ( !fine )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "the view looks from " ).real ( settings.turn ).add ( " degrees" ).get ( ) );
	out.value = stock::text ( stock::writer ( ).real ( settings.turn ).get ( ) );

	return true;

}