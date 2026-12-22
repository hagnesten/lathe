#include "workshop/flattening/flattening.h"
#include "workshop/playing/playing.h"
#include "play/flattening/flatten/flatten.h"
#include "play/flattening/handover/handover.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "world/links/transforms/transforms.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/entities/entities.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void workshop::flattening_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "flatten_turn",
			.title = "Turn flattened view",
			.description = "Turns a flattened 3D scene's view about the up axis by its turn step, a quarter turn by default. While playing, the game turns on its next tick, rebuilding the 2D collision for the new view; in the editor it changes the scene's view and its camera as one step.",
			.menu = "Entity/Turn flattened view",
			.keywords = "flatten rotate turn view quarter 2d 3d perspective world camera",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = flattening_turn,
			.arguments = {
				{ .name = "by", .kind = argument_kind::WHOLE, .tip = "How many turn steps: 1 turns the view right by the flatten's step, -1 left", .fallback = "1", .least = -FLATTENING_STEPS_MOST, .most = FLATTENING_STEPS_MOST },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the flatten, as @id; none for the selected one or the scene's first", .fallback = "none" }
			}
		},
		{
			.name = "plane_hold",
			.title = "Hold to a plane",
			.description = "Gives a 3D body a plane_3d, so it moves only across a plane and turns only about the plane's normal: a world axis's plane through where it stands, or the flattened view's. It is one step.",
			.menu = "Entity/Hold to a plane",
			.keywords = "plane lock axis constrain 2d 3d physics body flat side",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = flattening_hold,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The 3D body to hold to a plane, as @id", .required = true },
				{ .name = "facing", .kind = argument_kind::CHOICE, .tip = "The plane's normal: x, y or z for a world axis, view for the flattened view's normal", .fallback = "z", .choices = "x y z view" }
			}
		},
		{
			.name = "handover_leave",
			.title = "Leave the plane",
			.description = "While playing, sends a 2D body out of its plane: on the next tick it becomes a 3D body with the same speed across the plane, this speed out of it and the same spin, and comes back to 2D when it crosses the plane again.",
			.menu = "Play/Leave the plane",
			.keywords = "handover throw knock out 2d 3d plane leave flatten",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = flattening_leave,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The 2D body that leaves its plane, as @id", .required = true },
				{ .name = "speed", .kind = argument_kind::NUMBER, .tip = "Its speed out of the plane in meters a second; above 0 toward the camera or +z, below 0 away", .fallback = "4" }
			}
		},
		{
			.name = "flat_make",
			.title = "Make a flat",
			.description = "Gives a sprite or a tile map a flat_3d, so it is drawn in the 3D scene where its entity stands: lit by the same lights, casting and taking shadows and hidden by what stands in front of it, as thick as asked. It is one step.",
			.menu = "Entity/Make a flat",
			.keywords = "flat 2d art 3d card paper sprite tile map plane relief thickness diorama",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = flattening_flat,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with a sprite_2d or a tile_map_2d, as @id", .required = true },
				{ .name = "thickness", .kind = argument_kind::NUMBER, .tip = "Its paper thickness in meters; 0 for a card", .fallback = "0", .least = 0.0, .most = 10.0 }
			}
		},
		{
			.name = "depth_make",
			.title = "Give art depth",
			.description = "Gives 2D art in a 3D scene a depth_3d, so each of its pixels stands as far back as a depth picture says: other things pass behind its near pixels and in front of its far ones, and it casts the shadow of its shape. It is one step.",
			.menu = "Entity/Give art depth",
			.keywords = "depth sprite picture 2d art 3d card occlude shadow relief per pixel",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = flattening_depth,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with a sprite_3d, or a sprite_2d or tile_map_2d and a flat_3d, as @id", .required = true },
				{ .name = "path", .tip = "The depth picture in the game's folder, laid out like the art: black nearest, white farthest", .required = true },
				{ .name = "near", .kind = argument_kind::NUMBER, .tip = "How far behind the card's plane black lies, in meters; below 0 is in front of it", .fallback = "0" },
				{ .name = "far", .kind = argument_kind::NUMBER, .tip = "How far behind the card's plane white lies, in meters", .fallback = "1" },
				{ .name = "thickness", .kind = argument_kind::NUMBER, .tip = "How far back from its surface the art is solid when it casts shadows, in meters", .fallback = "0.5", .least = 0.0 }
			}
		}
	};

	actions_rows ( registry, rows );
}

bool workshop::flattening_depth ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const world::world& in = *at.doc->in;
	const char* numbers [ 3 ] = { "near", "far", "thickness" };

	if ( !one.valid ( ) || !( world::world_has ( in, one, in.types.sprite_3d ) || world::world_has ( in, one, in.types.flat_3d ) ) ) {

		out.message = stock::text ( "depth_make needs an entity with a sprite_3d or a flat_3d" );

		return false;

	}

	bool fine = journal_set ( *at.doc, id, "depth_3d.picture", actions_quoted ( stock::text ( given.get ( "path" ) ) ).get ( ) );

	for ( const char* name : numbers )
		fine = fine && journal_set ( *at.doc, id, stock::writer ( ).add ( "depth_3d." ).add ( name ).get ( ), stock::writer ( ).real ( playing_real ( given.get ( name ) ) ).get ( ) );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "its pixels stand from " ).add ( given.get ( "near" ) ).add ( " to " ).add ( given.get ( "far" ) ).add ( " m behind its plane" ).get ( ) );

	return fine;

}

bool workshop::flattening_flat ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const world::world& in = *at.doc->in;
	bool art = one.valid ( ) && ( ( in.types.sprite_2d >= 0 && world::world_has ( in, one, in.types.sprite_2d ) ) || ( in.types.tile_map_2d >= 0 && world::world_has ( in, one, in.types.tile_map_2d ) ) );

	if ( !art ) {

		out.message = stock::text ( "flat_make needs an entity with a sprite_2d or a tile_map_2d" );

		return false;

	}

	stock::writer thick;

	thick.real ( playing_real ( given.get ( "thickness" ) ) );

	if ( !journal_set ( *at.doc, id, "flat_3d.thickness", thick.get ( ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "it is drawn in the 3D scene now, " ).add ( thick.get ( ) ).add ( " m thick" ).get ( ) );

	return true;

}

bool workshop::flattening_hold ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const world::world& in = *at.doc->in;
	stock::text facing ( given.get ( "facing" ) ? given.get ( "facing" ) : "z" );
	stock::vector3 across = { 1.0f, 0.0f, 0.0f };
	stock::vector3 up = { 0.0f, 1.0f, 0.0f };

	if ( !one.valid ( ) || !( in.types.rigid_body_3d >= 0 && world::world_has ( in, one, in.types.rigid_body_3d ) ) ) {

		out.message = stock::text ( "plane_hold needs an entity with a rigid_body_3d" );

		return false;

	}

	if ( facing == "x" ) {

		across = { 0.0f, 0.0f, -1.0f };

	} else if ( facing == "y" ) {

		up = { 0.0f, 0.0f, -1.0f };

	} else if ( facing == "view" ) {

		lathe::flatten_3d settings;

		if ( !play::flatten_read ( in, play::flatten_find ( in ), settings ) ) {

			out.message = stock::text ( "there is no flatten_3d whose view the plane could face" );

			return false;

		}

		play::flat_view view = play::silhouettes_view ( settings.turn );

		across = view.right;

	}

	stock::writer first;
	stock::writer second;

	first.real ( across.x ).letter ( ' ' ).real ( across.y ).letter ( ' ' ).real ( across.z );
	second.real ( up.x ).letter ( ' ' ).real ( up.y ).letter ( ' ' ).real ( up.z );

	if ( !journal_set ( *at.doc, id, "plane_3d.across", first.get ( ) ) || !journal_set ( *at.doc, id, "plane_3d.up", second.get ( ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "held it to the plane facing " ).add ( facing ).get ( ) );

	return true;

}

bool workshop::flattening_leave ( action_context& at, const action_values& given, action_result& out ) {

	world::world& in = *at.play->in;
	world::entity one = world::scenes_find ( in, actions_id ( given.get ( "id" ) ) );
	lathe::handover_2d state;
	float speed = static_cast < float > ( playing_real ( given.get ( "speed" ) ) );

	if ( !one.valid ( ) || !( in.types.rigid_body_2d >= 0 && world::world_has ( in, one, in.types.rigid_body_2d ) ) ) {

		out.message = stock::text ( "handover_leave needs a 2D body in the play world" );

		return false;

	}

	if ( !world::world_has ( in, one, in.types.handover_2d ) ) {

		uint8_t* cell = world::world_add ( in, one, in.types.handover_2d );

		if ( cell )
			stock::bytes_copy ( cell, &state, sizeof ( state ) );

	}

	play::handover_read ( in, one, state );

	if ( state.free ) {

		out.message = stock::text ( "it is out of its plane already" );

		return false;

	}

	state.leave = speed;
	play::handover_write ( in, one, state );
	out.message = stock::text ( stock::writer ( ).add ( "it leaves its plane on the next tick at " ).real ( speed ).add ( " m/s" ).get ( ) );

	return true;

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