#include "workshop/keeping/keeping.h"
#include "workshop/actions/actions.h"
#include "workshop/naming/naming.h"
#include "world/lines/lines.h"
#include "stock/strings/writer/writer.h"

void workshop::keeping_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_PLAYING;
	made.name = stock::text ( "play_keep" );
	made.title = stock::text ( "Keep after play" );
	made.description = stock::text ( "Marks a component of an entity to keep: when play stops, the scene takes that component as it is in the play world, all kept components as one undoable step. Run again, or with keep=false, to stop keeping it." );
	made.menu = stock::text ( "Play/Keep after play" );
	made.keywords = stock::text ( "keep changes play mode values copy component runtime save" );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity whose component to keep", true, nullptr ) );
	made.arguments.push ( actions_argument ( "type", argument_kind::TEXT, "The component to keep", true, nullptr ) );
	made.arguments.push ( actions_argument ( "keep", argument_kind::TRUTH, "true keeps it, false stops keeping it; left out, it switches", false, nullptr ) );
	made.run = keeping_keep;
	actions_register ( registry, made, why );

}

int32_t workshop::keeping_find ( const stock::list < play_kept >& kept, uint64_t id, const char* type ) {

	for ( int32_t i = 0; i < kept.count ( ); i++ )
		if ( kept [ i ].id == id && kept [ i ].type == type )
			return i;

	return -1;

}

bool workshop::keeping_keep ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.kept || !at.play || !at.play->in ) {

		out.message = stock::text ( "there is nothing to keep components in" );

		return false;

	}

	const world::world& played = *at.play->in;
	uint64_t id = actions_id ( given.get ( "id" ) );
	const char* name = given.get ( "type" ) ? given.get ( "type" ) : "";
	world::entity one = world::scenes_find ( played, id );
	int32_t type = world::types_find ( played.types, name );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the play world has no entity @" ).natural ( id ).get ( ) );

		return false;

	}

	if ( type == TYPES_NONE || !world::scene_saved ( played, type ) || !world::world_has ( played, one, type ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "that entity has no " ).add ( name ).add ( " to keep" ).get ( ) );

		return false;

	}

	int32_t found = keeping_find ( *at.kept, id, name );
	const char* wanted = given.get ( "keep" );
	bool keep = wanted && wanted [ 0 ] ? stock::text ( wanted ) == "true" : found < 0;

	if ( keep && found < 0 ) {

		play_kept made;

		made.id = id;
		made.type = stock::text ( name );
		at.kept->push ( made );

	} else if ( !keep && found >= 0 ) {

		at.kept->remove ( found );

	}

	out.message = stock::text ( stock::writer ( ).add ( keep ? "keeping " : "no longer keeping " ).add ( name ).add ( " of " ).add ( naming_title ( played, one ) ).add ( keep ? " for when play stops" : "" ).get ( ) );

	return true;

}

int32_t workshop::keeping_apply ( document& doc, const world::world& played, const stock::list < play_kept >& kept, const char* actor ) {

	int32_t applied = 0;

	if ( kept.empty ( ) || !doc.in )
		return 0;

	journal_begin ( doc, "Keep play changes", actor ? actor : "" );

	for ( const play_kept& one : kept ) {

		world::entity from = world::scenes_find ( played, one.id );
		world::entity into = journal_entity ( doc, one.id );
		int32_t played_type = world::types_find ( played.types, one.type.get ( ) );
		int32_t type = journal_type ( doc, one.type.get ( ) );

		if ( !from.valid ( ) || !into.valid ( ) || played_type == TYPES_NONE || type == TYPES_NONE )
			continue;

		journal_op op;

		op.id = one.id;
		op.type = one.type;
		op.before = journal_capture ( *doc.in, into, type );
		op.after = journal_capture ( played, from, played_type );

		if ( op.after.empty ( ) || op.after == op.before || !journal_apply ( doc, op, true ) )
			continue;

		doc.pending.ops.push ( stock::move ( op ) );
		applied++;

	}

	if ( applied > 0 )
		journal_end ( doc );
	else
		journal_cancel ( doc );

	return applied;

}