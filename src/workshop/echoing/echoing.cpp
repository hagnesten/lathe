#include "workshop/echoing/echoing.h"
#include "play/drawing/drawing.h"
#include "play/spatial/echoes/echoes.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/journal/journal.h"
#include "world/lines/lines.h"

void workshop::echoing_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "echo_point_create" );
	made.title = stock::text ( "Create echo point" );
	made.description = stock::text ( "Makes an entity named Echo point with an echo_point_3d, one for each room to be heard. The first one in a scene also gets an echoes_3d, which turns the scene's echoes on. Move it into the room, then bake. It is one step." );
	made.menu = stock::text ( "Entity/Sound/Echo point" );
	made.keywords = stock::text ( "echo reverb room hall cave acoustics sound add new" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.run = echoing_create;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "echoes_bake" );
	made.title = stock::text ( "Bake echoes" );
	made.description = stock::text ( "Traces how the scene's colliders echo from every echo_point_3d in it and keeps the answers in the points, so the game reads them instead of tracing. It is one step." );
	made.menu = stock::text ( "Entity/Sound/Bake echoes" );
	made.keywords = stock::text ( "echo reverb room bake trace acoustics sound" );
	made.run = echoing_bake;
	actions_register ( registry, made, why );

}

bool workshop::echoing_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t parent = actions_id ( given.get ( "parent" ) );
	stock::list < world::entity > known;

	echoing_points ( *at.doc->in, journal_span ( *at.doc ), at.doc->in->types.echoes_3d, known );

	uint64_t id = journal_create ( *at.doc );

	if ( !journal_set ( *at.doc, id, "name.value", "\"Echo point\"" ) || !journal_set ( *at.doc, id, "position.value", "0.0 1.5 0.0" ) || !journal_add ( *at.doc, id, "echo_point_3d" ) )
		return false;

	if ( known.empty ( ) && !journal_add ( *at.doc, id, "echoes_3d" ) )
		return false;

	if ( parent && !journal_move ( *at.doc, id, parent, 0 ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "made an echo point; move it into the room, then bake" );

	return true;

}

bool workshop::echoing_bake ( action_context& at, const action_values&, action_result& out ) {

	world::world& in = *at.doc->in;
	stock::list < world::entity > points;
	play::walls between;

	echoing_points ( in, journal_span ( *at.doc ), in.types.echo_point_3d, points );

	if ( points.empty ( ) ) {

		out.message = stock::text ( "there is no echo_point_3d in the scene; Entity, Echo point makes one" );

		return false;

	}

	play::walls_build ( between, in );

	play::air around = play::air_find ( in );

	for ( world::entity one : points )
		echoing_bake_one ( *at.doc, one, between, around );

	out.message = stock::writer ( ).add ( "baked " ).number ( points.count ( ) ).add ( points.count ( ) == 1 ? " echo point" : " echo points" ).take ( );

	return true;

}

void workshop::echoing_points ( const world::world& in, uint32_t scene, int32_t type, stock::list < world::entity >& out ) {

	out.clear ( );

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::world_has ( in, one, type ) && world::scene_within ( in, one, scene ) )
			out.push ( one );

	}

}

void workshop::echoing_bake_one ( document& doc, world::entity one, const play::walls& between, const play::air& around ) {

	world::world& in = *doc.in;
	stock::text before = journal_capture ( in, one, in.types.echo_point_3d );
	lathe::echo_point_3d made = play::echoes_bake ( between, play::drawing_place ( in, one ).position, around );

	stock::bytes_copy ( world::world_write ( in, one, in.types.echo_point_3d ), &made, sizeof ( made ) );
	journal_record ( doc, world::scene_key ( in, one ), in.types.echo_point_3d, before, "Bake echoes" );

}