#include "workshop/bookmarking/bookmarking.h"
#include "workshop/shell/shell.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text workshop::bookmarking_file ( const action_context& at ) {

	if ( !at.game || at.game->folder.empty ( ) || !at.doc )
		return stock::text ( );

	stock::text stem = stock::path_stem ( at.doc->name );

	return stock::path_join ( stock::path_join ( at.game->folder, BOOKMARKS_FOLDER ), stock::text ( stock::writer ( ).add ( stem.empty ( ) ? stock::text ( "untitled" ) : stem ).add ( ".lines" ).get ( ) ) );

}

void workshop::bookmarking_load ( action_context& at ) {

	bookmark_set& set = *at.bookmarks;
	stock::text scene = at.doc ? at.doc->name : stock::text ( );

	if ( set.read && set.scene == scene.get ( ) )
		return;

	set = bookmark_set ( );
	set.scene = scene;
	set.read = true;

	stock::list < uint8_t > bytes;
	stock::lines_document document;
	stock::text file = bookmarking_file ( at );

	if ( file.empty ( ) || os::file_load ( file, bytes ) != os::file_error::NONE || !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		double values [ 10 ] = { };
		int32_t count = 0;

		if ( !stock::lines_word_is ( document, line, 0, "mark" ) )
			continue;

		for ( int32_t i = 1; i < stock::lines_tokens ( document, line ) && count < 10; i++ ) {

			const stock::lines_token* token = stock::lines_token_at ( document, line, i );

			if ( token && token->kind == stock::lines_kind::NUMBER )
				values [ count++ ] = token->whole ? static_cast < double > ( token->integer ) : token->number;

		}

		int32_t slot = static_cast < int32_t > ( values [ 0 ] );

		if ( count < 10 || slot < 0 || slot >= BOOKMARKS_MOST )
			continue;

		view_bookmark& mark = set.marks [ slot ];

		mark.used = true;
		mark.x = values [ 1 ];
		mark.y = values [ 2 ];
		mark.scale = values [ 3 ];
		mark.pivot [ 0 ] = values [ 4 ];
		mark.pivot [ 1 ] = values [ 5 ];
		mark.pivot [ 2 ] = values [ 6 ];
		mark.yaw = values [ 7 ];
		mark.pitch = values [ 8 ];
		mark.distance = values [ 9 ];

	}

}

bool workshop::bookmarking_save ( const action_context& at, stock::text& why ) {

	stock::text file = bookmarking_file ( at );

	if ( file.empty ( ) )
		return true;

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "bookmarks" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( int32_t slot = 0; slot < BOOKMARKS_MOST; slot++ ) {

		const view_bookmark& mark = at.bookmarks->marks [ slot ];

		if ( !mark.used )
			continue;

		const double values [ 9 ] = { mark.x, mark.y, mark.scale, mark.pivot [ 0 ], mark.pivot [ 1 ], mark.pivot [ 2 ], mark.yaw, mark.pitch, mark.distance };

		stock::lines_word ( out, "mark" );
		stock::lines_integer ( out, slot );

		for ( double value : values )
			stock::lines_number ( out, value );

		stock::lines_end ( out );

	}

	stock::text folder = stock::path_parent ( file );

	os::folder_create ( stock::path_parent ( folder ) );
	os::folder_create ( folder );

	if ( os::file_replace ( file, out.out.get ( ), out.out.size ( ) ) == os::file_error::NONE )
		return true;

	why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

	return false;

}

void workshop::bookmarking_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument slot = actions_argument ( "slot", argument_kind::WHOLE, "The bookmark, a digit from 0 to 9", true, "" );

	slot.least = 0.0;
	slot.most = static_cast < double > ( BOOKMARKS_MOST - 1 );
	made.journaled = false;
	made.needs = ACTION_NEEDS_DOCUMENT;
	made.arguments.push ( slot );
	made.name = stock::text ( "view_bookmark_set" );
	made.title = stock::text ( "Set view bookmark" );
	made.description = stock::text ( "Keeps where the 2D and 3D scene views look under a number, for this scene; Ctrl and a digit in the editor do the same. Kept with the project." );
	made.keywords = stock::text ( "bookmark camera view remember save position" );
	made.run = bookmarking_set;
	actions_register ( registry, made, why );

	made.name = stock::text ( "view_bookmark_go" );
	made.title = stock::text ( "Go to view bookmark" );
	made.description = stock::text ( "Moves the 2D and 3D scene views back to where a bookmark kept them; a digit in the editor does the same." );
	made.keywords = stock::text ( "bookmark camera view jump recall go" );
	made.run = bookmarking_go;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.name = stock::text ( "view_bookmarks" );
	made.title = stock::text ( "List view bookmarks" );
	made.description = stock::text ( "Lists the scene's view bookmarks, one per line with where the 2D view and the 3D view look." );
	made.keywords = stock::text ( "bookmark camera view list" );
	made.run = bookmarking_list;
	actions_register ( registry, made, why );

}

bool workshop::bookmarking_slot ( action_context& at, const action_values& given, int32_t& slot, action_result& out ) {

	const char* typed = given.get ( "slot" );

	slot = typed ? static_cast < int32_t > ( typed [ 0 ] - '0' ) : -1;

	if ( !at.bookmarks || !at.flat_camera || !at.orbit ) {

		out.message = stock::text ( "there are no scene views here" );

		return false;

	}

	if ( !typed || typed [ 1 ] || slot < 0 || slot >= BOOKMARKS_MOST ) {

		out.message = stock::text ( "a bookmark is a digit, 0 to 9" );

		return false;

	}

	bookmarking_load ( at );

	return true;

}

bool workshop::bookmarking_set ( action_context& at, const action_values& given, action_result& out ) {

	int32_t slot = -1;

	if ( !bookmarking_slot ( at, given, slot, out ) )
		return false;

	view_bookmark& mark = at.bookmarks->marks [ slot ];

	mark.used = true;
	mark.x = at.flat_camera->x;
	mark.y = at.flat_camera->y;
	mark.scale = at.flat_camera->scale;
	mark.pivot [ 0 ] = at.orbit->pivot [ 0 ];
	mark.pivot [ 1 ] = at.orbit->pivot [ 1 ];
	mark.pivot [ 2 ] = at.orbit->pivot [ 2 ];
	mark.yaw = at.orbit->yaw;
	mark.pitch = at.orbit->pitch;
	mark.distance = at.orbit->distance;

	if ( !bookmarking_save ( at, out.message ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "kept the view as bookmark " ).number ( slot ).get ( ) );

	return true;

}

bool workshop::bookmarking_go ( action_context& at, const action_values& given, action_result& out ) {

	int32_t slot = -1;

	if ( !bookmarking_slot ( at, given, slot, out ) )
		return false;

	const view_bookmark& mark = at.bookmarks->marks [ slot ];

	if ( !mark.used ) {

		out.message = stock::text ( stock::writer ( ).add ( "there is no bookmark " ).number ( slot ).add ( " in this scene; Ctrl+" ).number ( slot ).add ( " keeps one" ).get ( ) );

		return false;

	}

	at.flat_camera->x = mark.x;
	at.flat_camera->y = mark.y;
	at.flat_camera->scale = mark.scale;
	at.flat_camera->framed = true;
	at.orbit->pivot [ 0 ] = mark.pivot [ 0 ];
	at.orbit->pivot [ 1 ] = mark.pivot [ 1 ];
	at.orbit->pivot [ 2 ] = mark.pivot [ 2 ];
	at.orbit->yaw = static_cast < float > ( mark.yaw );
	at.orbit->pitch = static_cast < float > ( mark.pitch );
	at.orbit->distance = static_cast < float > ( mark.distance );
	at.orbit->framed = true;
	out.message = stock::text ( stock::writer ( ).add ( "the scene views went to bookmark " ).number ( slot ).get ( ) );

	return true;

}

bool workshop::bookmarking_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::writer value;
	int32_t count = 0;

	if ( !at.bookmarks ) {

		out.message = stock::text ( "there are no scene views here" );

		return false;

	}

	bookmarking_load ( at );

	for ( int32_t slot = 0; slot < BOOKMARKS_MOST; slot++ ) {

		const view_bookmark& mark = at.bookmarks->marks [ slot ];

		if ( !mark.used )
			continue;

		value.add ( count > 0 ? "\n" : "" ).number ( slot ).add ( ": 2D at " ).real ( mark.x ).letter ( ' ' ).real ( mark.y ).add ( ", 3D around " ).real ( mark.pivot [ 0 ] ).letter ( ' ' ).real ( mark.pivot [ 1 ] ).letter ( ' ' ).real ( mark.pivot [ 2 ] ).add ( " from " ).real ( mark.distance );
		count++;

	}

	out.value = stock::text ( value.get ( ), value.size ( ) );
	out.message = stock::text ( stock::writer ( ).number ( count ).add ( count == 1 ? " bookmark" : " bookmarks" ).get ( ) );

	return true;

}

bool workshop::bookmarking_key ( const char* chord, int32_t& slot, bool& setting ) {

	stock::text keys ( chord ? chord : "" );

	setting = keys.starts ( "Ctrl+" );

	int32_t at = setting ? 5 : 0;

	if ( keys.size ( ) != at + 1 || keys [ at ] < '0' || keys [ at ] > '9' )
		return false;

	slot = static_cast < int32_t > ( keys [ at ] - '0' );

	return true;

}