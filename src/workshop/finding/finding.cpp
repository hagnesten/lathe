#include "workshop/finding/finding.h"
#include "workshop/naming/naming.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::finding_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.name = stock::text ( "finder_open" );
	made.title = stock::text ( "Find" );
	made.description = stock::text ( "Opens the finder over the editor: typing finds actions to run, entities to select and the game's files." );
	made.menu = stock::text ( "Edit/Find" );
	made.shortcut = stock::text ( "Ctrl+K" );
	made.keywords = stock::text ( "search look go quick open palette" );
	made.run = finding_open;
	actions_register ( registry, made, why );

}

bool workshop::finding_open ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.finding ) {

		out.message = stock::text ( "there is no finder here" );

		return false;

	}

	*at.finding = true;
	out.message = stock::text ( "finding" );

	return true;

}

void workshop::finding_files ( const stock::text& root, stock::list < stock::text >& out ) {

	stock::list < os::folder_entry > found;

	out.clear ( );

	if ( root.empty ( ) || os::folder_walk ( root, found ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& one : found ) {

		if ( one.folder || one.name.empty ( ) || one.name [ 0 ] == '.' || one.name.find ( "/." ) >= 0 || one.name.find ( "\\." ) >= 0 )
			continue;

		out.push ( one.name );

		if ( out.count ( ) >= FINDING_FILES_MOST )
			return;

	}

}

void workshop::finding_search ( const action_registry& registry, const action_context& at, const world::world* in, uint32_t scene, const stock::text& root, const stock::list < stock::text >& files, const char* query, stock::list < find_hit >& out ) {

	out.clear ( );

	if ( !query || !query [ 0 ] )
		return;

	for ( const action_definition& one : registry.actions ) {

		if ( out.count ( ) >= FINDING_MOST )
			return;

		stock::writer haystack;
		stock::text why;

		haystack.add ( one.name ).letter ( ' ' ).add ( one.title ).letter ( ' ' ).add ( one.keywords );

		if ( one.name == "finder_open" || !stock::contains_folded ( haystack.get ( ), query ) )
			continue;

		find_hit hit;
		bool open = false;

		for ( const action_argument& argument : one.arguments )
			open = open || ( argument.required && !( argument.kind == argument_kind::ENTITY && argument.name == "id" && !at.selection.empty ( ) ) );

		hit.kind = FINDING_ACTION;
		hit.words = one.title;
		hit.detail = one.shortcut.empty ( ) ? stock::text ( "action" ) : stock::text ( stock::writer ( ).add ( "action  " ).add ( one.shortcut ).get ( ) );
		hit.line = one.name;

		for ( const action_argument& argument : one.arguments )
			if ( argument.required && argument.kind == argument_kind::ENTITY && argument.name == "id" && !at.selection.empty ( ) )
				hit.line = stock::text ( stock::writer ( ).add ( hit.line ).add ( " id=@" ).natural ( at.selection [ 0 ] ).get ( ) );

		hit.asks = open;
		hit.ready = actions_needs_met ( one, at, why );

		if ( open )
			hit.line = stock::text ( stock::writer ( ).add ( hit.line ).letter ( ' ' ).get ( ) );

		out.push ( hit );

	}

	if ( in ) {

		for ( int32_t index = 0; index < in->entities.slots.count ( ) && out.count ( ) < FINDING_MOST; index++ ) {

			world::entity one = world::entities_at ( in->entities, static_cast < uint32_t > ( index ) );

			if ( !one.valid ( ) || world::scene_of ( *in, one ) != scene )
				continue;

			stock::text title = naming_title ( *in, one );

			if ( !stock::contains_folded ( title.get ( ), query ) )
				continue;

			find_hit hit;

			hit.kind = FINDING_ENTITY;
			hit.words = title;
			hit.id = world::scene_key ( *in, one );
			hit.detail = stock::text ( stock::writer ( ).add ( "entity  @" ).natural ( hit.id ).get ( ) );
			out.push ( hit );

		}

	}

	for ( const stock::text& file : files ) {

		if ( out.count ( ) >= FINDING_MOST )
			return;

		if ( !stock::contains_folded ( file.get ( ), query ) )
			continue;

		find_hit hit;

		hit.kind = FINDING_FILE;
		hit.words = stock::path_name ( file );
		hit.detail = stock::text ( stock::writer ( ).add ( "file  " ).add ( file ).get ( ) );
		hit.path = stock::path_join ( root, file );
		out.push ( hit );

	}

}