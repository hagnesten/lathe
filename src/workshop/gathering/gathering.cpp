#include "workshop/gathering/gathering.h"
#include "workshop/mixing/mixing.h"
#include "workshop/project/project.h"
#include "content/kinds/kinds.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::gathering_register ( action_registry& registry ) {

	const action_row rows [ ] = { {
		.name = "sound_set_make",
		.title = "Make sound set",
		.description = "Writes a .sounds file of several sounds, to play one at random, in order or all together wherever a sound is named.",
		.keywords = "sound random variation sequence shuffle layer footsteps",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = gathering_make,
		.arguments = {
			{ .name = "path", .tip = "The set's file in the project's folder; .sounds is added when left out", .required = true },
			{ .name = "sounds", .tip = "The sounds in it, by their files in the project's folder, with commas between; a name ending in * takes every sound that starts so", .required = true },
			{ .name = "order", .kind = argument_kind::CHOICE, .tip = "How it picks", .fallback = "random", .choices = "random shuffle sequence together" }
		}
	} };

	actions_rows ( registry, rows );

}

bool workshop::gathering_make ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = stock::text ( given.get ( "path" ) );
	stock::text sounds = stock::text ( given.get ( "sounds" ) );
	sound::sound_set made;

	if ( !sound::sets_known ( path ) )
		path = stock::writer ( ).add ( path ).add ( SETS_EXTENSION ).take ( );

	stock::text full = project_path ( *at.game, path );

	if ( os::file_exists ( full ) ) {

		out.message = stock::writer ( ).add ( "there is already a file " ).add ( path ).take ( );

		return false;

	}

	for ( int32_t from = 0; from < sounds.size ( ); ) {

		int32_t comma = sounds.find ( ",", from );
		int32_t end = comma < 0 ? sounds.size ( ) : comma;

		if ( !gathering_add ( *at.game, stock::text ( sounds.get ( ) + from, end - from ), made, out.message ) )
			return false;

		from = end + 1;

	}

	for ( int32_t o = 0; o < SETS_ORDERS; o++ )
		if ( stock::text ( given.get ( "order" ) ) == sound::sets_orders [ o ] )
			made.order = static_cast < sound::set_order > ( o );

	if ( !mixing_write ( full, sound::sets_text ( made ), out.message ) )
		return false;

	out.value = path;
	out.message = stock::writer ( ).add ( "made " ).add ( path ).add ( " of " ).number ( made.entries.count ( ) ).add ( made.entries.count ( ) == 1 ? " sound" : " sounds" ).take ( );

	return true;

}

bool workshop::gathering_add ( const project& game, const stock::text& named, sound::sound_set& into, stock::text& why ) {

	int32_t before = into.entries.count ( );
	sound::set_entry one;

	if ( !named.ends ( "*" ) ) {

		if ( content::kinds_of ( named ) != content::asset_kind::SOUND || !os::file_exists ( project_path ( game, named ) ) ) {

			why = stock::writer ( ).add ( "there is no sound " ).add ( named ).take ( );

			return false;

		}

		one.path = named;
		into.entries.push ( one );

		return true;

	}

	int32_t name = named.find_last ( '/' ) + 1;
	stock::text folder = stock::path_parent ( named );
	stock::text start = stock::text ( named.get ( ) + name, named.size ( ) - name - 1 );
	stock::list < os::folder_entry > found;

	os::folder_list ( folder.empty ( ) ? game.folder : project_path ( game, folder ), found );
	os::folder_sort ( found );

	for ( const os::folder_entry& each : found ) {

		if ( each.folder || !each.name.starts ( start.get ( ) ) || sound::sets_known ( each.name ) || content::kinds_of ( each.name ) != content::asset_kind::SOUND )
			continue;

		one.path = stock::path_join ( folder, each.name );
		into.entries.push ( one );

	}

	if ( into.entries.count ( ) == before )
		why = stock::writer ( ).add ( "no sound fits " ).add ( named ).take ( );

	return into.entries.count ( ) > before;

}