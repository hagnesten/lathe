#include "play/altering/altering.h"
#include "play/recording/recording.h"
#include "play/typing/typing.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/writer/writer.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"

bool play::altering_open ( const play_state& state, stock::text& why ) {

	if ( !state.playing || !state.in ) {

		why = stock::text ( "nothing is playing" );

		return false;

	}

	if ( state.watch.on ) {

		why = stock::text ( "a recording shows what happened, so nothing in it can be changed" );

		return false;

	}

	return true;

}

bool play::altering_write ( world::world& in, uint64_t id, const char* path, const char* values, stock::text& why ) {

	world::entity one = world::scenes_find ( in, id );
	stock::text whole ( path );
	stock::text given ( values );
	int32_t dot = whole.find ( "." );
	stock::text name = dot > 0 ? whole.part ( 0, dot ) : whole;
	int32_t type = world::types_find ( in.types, name.get ( ) );

	if ( !one.valid ( ) ) {

		why = stock::writer ( ).add ( "the play world has no entity @" ).natural ( id ).take ( );

		return false;

	}

	if ( dot <= 0 || type == TYPES_NONE || !world::scene_saved ( in, type ) ) {

		why = stock::text ( "a field is named as type.field, of a type kept in scenes" );

		return false;

	}

	if ( type == in.types.parent ) {

		why = stock::text ( "an entity's parent cannot be changed while the game plays" );

		return false;

	}

	if ( !world::world_has ( in, one, type ) ) {

		why = stock::writer ( ).add ( "that entity has no " ).add ( name ).take ( );

		return false;

	}

	if ( whole.find ( "\n" ) >= 0 || whole.find ( "\r" ) >= 0 || given.find ( "\n" ) >= 0 || given.find ( "\r" ) >= 0 ) {

		why = stock::text ( "a field's name and values are one line; they cannot hold a line break" );

		return false;

	}

	uint32_t scene = world::scene_of ( in, one );
	stock::lines_writer before;
	stock::writer line;

	world::scene_write_component ( in, one, type, before );
	line.letter ( '@' ).natural ( id ).letter ( ' ' ).add ( whole ).letter ( ' ' ).add ( given ).letter ( '\n' );

	if ( world::scene_apply ( in, scene, line.get ( ), line.size ( ), why ) )
		return true;

	stock::text ignored;
	int32_t colon = why.find ( ": " );

	world::scene_apply ( in, scene, before.out.get ( ), before.out.size ( ), ignored );

	if ( why.starts ( "line " ) && colon > 0 )
		why = why.part ( colon + 2, why.size ( ) - colon - 2 );

	return false;

}

bool play::altering_set ( play_state& state, uint64_t id, const char* path, const char* values, stock::text& why ) {

	if ( !altering_open ( state, why ) || !altering_write ( *state.in, id, path, values, why ) )
		return false;

	altering_note ( state, id, stock::text ( path ), stock::text ( values ) );

	return true;

}

void play::altering_note ( play_state& state, uint64_t id, const stock::text& path, const stock::text& values ) {

	if ( state.recording )
		recording_end ( state );

	if ( !state.remembering )
		return;

	play_past& past = state.past;

	if ( state.ticks < past.last )
		play_forget_after ( state, state.ticks );

	play_change made;

	made.tick = state.ticks;
	made.id = id;
	made.path = path;
	made.values = values;

	if ( id != 0 && !past.changes.empty ( ) && past.changes.back ( ).tick == made.tick && past.changes.back ( ).id == id && past.changes.back ( ).path == made.path )
		past.changes.pop ( );

	past.changes.push ( stock::move ( made ) );

}

bool play::altering_again ( play_state& state, stock::text& why ) {

	for ( const play_change& one : state.past.changes ) {

		if ( one.tick != state.ticks )
			continue;

		if ( one.id == 0 ) {

			typing_answer answer;

			typing_apply ( *state.in, one.path, answer );
			why = answer.words;

			if ( !answer.fine )
				return false;

		} else if ( !altering_write ( *state.in, one.id, one.path.get ( ), one.values.get ( ), why ) ) {

			return false;

		}

	}

	return true;

}

void play::altering_forget ( play_past& past, int64_t before, int64_t after ) {

	stock::list < play_change > kept;

	for ( play_change& one : past.changes )
		if ( one.tick >= before && one.tick <= after )
			kept.push ( stock::move ( one ) );

	past.changes = stock::move ( kept );

}