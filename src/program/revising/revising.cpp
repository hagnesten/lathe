#include "program/revising/revising.h"
#include "content/packs/mounting/mounting.h"
#include "match/online/online.h"
#include "play/session/session.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/adopting/adopting.h"
#include "workshop/journal/journal.h"
#include "world/patterns/patterns.h"
#include "world/scenes/scenes.h"

void program::revising_start ( tailing_state& state, ship::player_state& played ) {

	if ( state.folder.empty ( ) || !state.scene.empty ( ) || !revising_text ( stock::path_join ( state.folder, played.game.scene ), state.scene ) )
		return;

	revising_take ( state, state.from.scene, played );

	if ( !state.from.actions.empty ( ) )
		revising_take ( state, state.from.actions, played );

}

bool program::revising_names ( const tailing_state& state, const stock::text& relative, const stock::text& file ) {

	return !file.empty ( ) && ( relative == file || stock::path_normalize ( stock::path_join ( state.source, relative ) ) == stock::path_normalize ( workshop::project_path ( state.from, file ) ) );

}

bool program::revising_take ( tailing_state& state, const stock::text& relative, ship::player_state& played ) {

	stock::text why;
	bool taken = false;

	if ( revising_names ( state, relative, state.from.scene ) )
		taken = revising_scene ( state, played, why );
	else if ( revising_names ( state, relative, state.from.actions ) )
		taken = revising_controls ( state, played, why );
	else if ( relative.ends ( PATTERNS_EXTENSION ) )
		taken = revising_pattern ( stock::path_normalize ( relative ), played, why );

	if ( !why.empty ( ) )
		tailing_say ( stock::writer ( ).add ( relative ).add ( ", " ).add ( why ).add ( "; the game keeps what it had" ).take ( ) );

	return taken;

}

bool program::revising_scene ( tailing_state& state, ship::player_state& played, stock::text& why ) {

	workshop::document doc;
	workshop::adopted_count count;
	stock::list < uint8_t > fresh;
	stock::text now;

	if ( &match::online_shown ( played.online ) != &played.play || !played.play.in ) {

		why = stock::text ( "a changed scene is taken in only while the game is played alone" );

		return false;

	}

	if ( !revising_text ( workshop::project_path ( state.from, state.from.scene ), now ) || now == state.scene )
		return false;

	workshop::journal_open ( doc, played.game.scene.get ( ), *played.play.in, played.set, world::scenes_named ( played.set, played.game.scene.get ( ) ) );

	if ( !ship::player_scene_read ( played, played.game.scene, now.get ( ), now.size ( ), fresh, why ) || !workshop::adopting_scene ( doc, state.scene, now, count, why ) )
		return false;

	state.scene = now;
	played.online.game.world = stock::move ( fresh );

	return count.changed > 0;

}

bool program::revising_pattern ( const stock::text& relative, ship::player_state& played, stock::text& why ) {

	world::world* shown = match::online_shown ( played.online ).in;

	if ( !ship::player_stock ( played, relative, why ) )
		return false;

	if ( played.play.in )
		world::patterns_share ( *played.authored, *played.play.in );

	if ( shown && shown != played.play.in )
		world::patterns_share ( *played.authored, *shown );

	return true;

}

bool program::revising_controls ( const tailing_state& state, ship::player_state& played, stock::text& why ) {

	stock::text now;

	return revising_text ( workshop::project_path ( state.from, state.from.actions ), now ) && play::play_controls ( played.play, now.get ( ), now.size ( ), why );

}

bool program::revising_text ( const stock::text& path, stock::text& out ) {

	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}