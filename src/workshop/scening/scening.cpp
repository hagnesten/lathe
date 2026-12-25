#include "workshop/scening/scening.h"
#include "workshop/browsing/browsing.h"
#include "os/files/files/files.h"
#include "world/lines/lines.h"
#include "world/scenes/scenes.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::scening_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "The .scene file", .required = true };

	const action_row rows [ ] = {
		{
			.name = "scene_beside_open",
			.title = "Open scene beside",
			.shape = gui::glyph::SCENE,
			.description = "Opens another scene beside the open one, to see and edit both at once. Each saves to its own file.",
			.keywords = "additive multi several scenes load together level",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = scening_add,
			.arguments = { path }
		},
		{
			.name = "scene_beside_close",
			.title = "Close scene beside",
			.description = "Saves a scene that is open beside the main one and closes it. Its steps leave the undo history.",
			.keywords = "additive multi several scenes unload remove",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = scening_remove,
			.arguments = { path }
		},
		{
			.name = "scene_active",
			.title = "Make scene active",
			.description = "Picks which open scene new entities go into.",
			.keywords = "additive multi several scenes target current",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = scening_use,
			.arguments = { path }
		},
		{
			.name = "scene_beside_list",
			.title = "List open scenes",
			.description = "Lists the open scenes, the main one first, one per line as path, main or beside, active, and changed.",
			.keywords = "additive multi several scenes",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = scening_list
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::scening_ready ( const document& doc, stock::text& why ) {

	if ( doc.shared )
		why = stock::text ( "a shared scene is edited on its own" );
	else if ( doc.open )
		why = stock::text ( "a step is still being made" );
	else
		return true;

	return false;

}

stock::text workshop::scening_path ( const action_context& at, const char* given ) {

	stock::text path ( given ? given : "" );

	return stock::path_normalize ( at.game ? browsing_place ( *at.game, path ) : path );

}

uint32_t workshop::scening_find ( const document& doc, const stock::text& path ) {

	if ( stock::path_normalize ( doc.name ) == path )
		return doc.scene;

	for ( const scene_beside& one : doc.beside )
		if ( one.path == path )
			return one.scene;

	return SCENE_NONE;

}

stock::text workshop::scening_name ( const document& doc, uint32_t scene ) {

	for ( const scene_beside& one : doc.beside )
		if ( one.scene == scene )
			return stock::path_name ( one.path );

	return stock::path_name ( doc.name );

}

bool workshop::scening_add ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = scening_path ( at, given.get ( "path" ) );

	if ( !scening_ready ( *at.doc, out.message ) || !scening_open ( *at.doc, path, out.message ) )
		return false;

	out.value = path;
	out.message = stock::writer ( ).add ( "opened " ).add ( stock::path_name ( path ) ).add ( " beside " ).add ( stock::path_name ( at.doc->name ) ).take ( );

	return true;

}

bool workshop::scening_remove ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	stock::text path = scening_path ( at, given.get ( "path" ) );
	uint32_t scene = scening_find ( doc, path );

	if ( !scening_ready ( doc, out.message ) )
		return false;

	if ( scene == SCENE_NONE || scene == doc.scene ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( scene == doc.scene ? " is the main scene; open another in its place" : " is not open" ).take ( );

		return false;

	}

	if ( !scening_close ( doc, scene, out.message ) )
		return false;

	stock::list < uint64_t > kept;

	for ( uint64_t id : at.selection )
		if ( journal_entity ( doc, id ).valid ( ) )
			kept.push ( id );

	at.selection = stock::move ( kept );
	out.message = stock::writer ( ).add ( "closed " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::scening_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = scening_path ( at, given.get ( "path" ) );
	uint32_t scene = scening_find ( *at.doc, path );

	if ( scene == SCENE_NONE ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is not open" ).take ( );

		return false;

	}

	at.doc->active = scene;
	out.message = stock::writer ( ).add ( "new entities go into " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::scening_list ( action_context& at, const action_values&, action_result& out ) {

	const document& doc = *at.doc;
	uint32_t active = journal_into ( doc );
	stock::writer lines;

	for ( int32_t i = -1; i < doc.beside.count ( ); i++ ) {

		uint32_t scene = i < 0 ? doc.scene : doc.beside [ i ].scene;

		lines.add ( i < 0 ? doc.name : doc.beside [ i ].path ).add ( i < 0 ? "\tmain" : "\tbeside" );
		lines.add ( scene == active ? "\tactive" : "\t" ).add ( journal_touched ( doc, scene ) ? "\tchanged\n" : "\t\n" );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( doc.beside.count ( ) + 1 ).add ( doc.beside.empty ( ) ? " scene is open" : " scenes are open" ).take ( );

	return true;

}

bool workshop::scening_open ( document& doc, const stock::text& path, stock::text& why ) {

	stock::list < uint8_t > bytes;
	scene_beside made;

	if ( !path.ends ( ".scene" ) ) {

		why = stock::text ( "only a .scene file can be opened as a scene" );

		return false;

	}

	if ( scening_find ( doc, path ) != SCENE_NONE ) {

		why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is already open" ).take ( );

		return false;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	made.path = path;
	made.text = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	made.scene = world::scenes_load ( *doc.in, *doc.set, path.get ( ), made.text.get ( ), made.text.size ( ), why );

	if ( made.scene == SCENE_NONE )
		return false;

	doc.beside.push ( stock::move ( made ) );

	return true;

}

bool workshop::scening_save ( document& doc, stock::text& why ) {

	for ( scene_beside& one : doc.beside )
		if ( journal_touched ( doc, one.scene ) && !scening_write ( doc, one, why ) )
			return false;

	return true;

}

bool workshop::scening_write ( document& doc, scene_beside& one, stock::text& why ) {

	stock::list < uint8_t > bytes;
	stock::lines_writer now;

	if ( os::file_load ( one.path, bytes ) == os::file_error::NONE && !( stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) == one.text ) ) {

		why = stock::writer ( ).add ( stock::path_name ( one.path ) ).add ( " was changed outside while it was open beside; nothing is saved over it. Put the file back or move it away to save yours" ).take ( );

		return false;

	}

	world::scenes_save ( *doc.in, one.scene, now );

	if ( os::file_replace ( one.path, now.out.get ( ), now.out.size ( ) ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( one.path ).take ( );

		return false;

	}

	one.text = stock::text ( now.out.get ( ), now.out.size ( ) );

	return true;

}

bool workshop::scening_close ( document& doc, uint32_t scene, stock::text& why ) {

	for ( int32_t i = 0; i < doc.beside.count ( ); i++ ) {

		if ( doc.beside [ i ].scene != scene )
			continue;

		if ( journal_touched ( doc, scene ) && !scening_write ( doc, doc.beside [ i ], why ) )
			return false;

		scening_forget ( doc, scene );
		world::scenes_unload ( *doc.in, *doc.set, scene );
		doc.beside.remove ( i );

		if ( doc.active == scene )
			doc.active = SCENE_NONE;

		return true;

	}

	why = stock::text ( "that scene is not open beside this one" );

	return false;

}

void workshop::scening_forget ( document& doc, uint32_t scene ) {

	int32_t at = doc.at;
	int32_t saved = doc.saved;

	for ( int32_t i = doc.steps.count ( ) - 1; i >= 0; i-- ) {

		stock::list < journal_op >& ops = doc.steps [ i ].ops;

		for ( int32_t k = ops.count ( ) - 1; k >= 0; k-- )
			if ( !ops [ k ].write && ops [ k ].scene == scene )
				ops.remove ( k );

		if ( !ops.empty ( ) )
			continue;

		doc.steps.remove ( i );

		if ( i < doc.at )
			at--;

		if ( i < doc.saved )
			saved--;

	}

	doc.at = at;
	doc.saved = saved;

}