#include "workshop/browsing/browsing.h"
#include "workshop/hub/hub.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::browsing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_list",
			.title = "List content",
			.shape = gui::glyph::LIST,
			.description = "Lists a folder of the game's content, folders first: each entry's kind, size in bytes and name, one to a line.",
			.menu = "Game/Content/List content",
			.keywords = "files folder assets browse project",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = browsing_list,
			.arguments = { { .name = "folder", .tip = "A folder inside the game's folder, named from it (module/rules) or in full; the game's folder when left out" } }
		},
		{
			.name = "content_show",
			.title = "Show content",
			.shape = gui::glyph::CONTENT,
			.description = "Shows a folder of the game's content in the Content view.",
			.menu = "Game/Content/Show content",
			.keywords = "files folder assets browse open go",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = browsing_show,
			.arguments = { { .name = "folder", .tip = "A folder inside the game's folder, named from it (module/rules) or in full", .required = true } }
		},
		{
			.name = "content_tiles",
			.title = "Tile size",
			.description = "Sets how large the Content view draws the pictures in its tiles, for every project.",
			.keywords = "content view thumbnails previews icons small medium large bigger smaller zoom",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = browsing_tiles,
			.arguments = { { .name = "size", .kind = argument_kind::CHOICE, .tip = "How large the pictures are", .required = true, .choices = "small medium large" } }
		}
	};

	actions_rows ( registry, rows );

}

void workshop::browsing_tree ( const stock::text& root, const stock::list < stock::text >& opened, stock::list < folder_row >& out ) {

	out.clear ( );

	if ( os::file_is_folder ( root ) )
		browsing_tree_walk ( root, 0, opened, out );

}

void workshop::browsing_tree_walk ( const stock::text& folder, int32_t depth, const stock::list < stock::text >& opened, stock::list < folder_row >& out ) {

	stock::list < listing_entry > entries;
	stock::text why;
	folder_row row;

	if ( !listing_read ( folder, entries, why ) )
		entries.clear ( );

	row.path = folder;
	row.name = stock::path_name ( folder );
	row.depth = depth;
	row.inner = !entries.empty ( );
	row.open = row.inner && ( depth == 0 || opened.find ( folder ) >= 0 ) && depth < BROWSING_TREE_DEEPEST;
	out.push ( row );

	if ( !row.open )
		return;

	for ( const listing_entry& one : entries ) {

		if ( out.count ( ) >= BROWSING_TREE_MOST )
			return;

		if ( one.kind == listing_kind::FOLDER ) {

			browsing_tree_walk ( one.path, depth + 1, opened, out );

			continue;

		}

		folder_row file;

		file.path = one.path;
		file.name = one.name;
		file.depth = depth + 1;
		file.folder = false;
		file.kind = one.kind;
		out.push ( file );

	}

}

void workshop::browsing_open_to ( const stock::text& root, const stock::text& folder, stock::list < stock::text >& opened ) {

	stock::text at = folder;

	for ( int32_t step = 0; step < BROWSING_TREE_DEEPEST && stock::path_holds ( root, at ) && !( at == root ); step++ ) {

		if ( opened.find ( at ) < 0 )
			opened.push ( at );

		at = stock::path_parent ( at );

	}

}

stock::text workshop::browsing_root ( const project& game ) {

	return stock::path_normalize ( hub_place ( game.file, stock::text ( ) ) );

}

stock::text workshop::browsing_place ( const project& game, const stock::text& path ) {

	return stock::path_is_absolute ( path ) ? path : stock::path_join ( browsing_root ( game ), path );

}

stock::text workshop::browsing_within ( const project& game, const char* given ) {

	stock::text path = stock::path_normalize ( stock::text ( given ) );
	stock::text root = browsing_root ( game );
	stock::text within;

	return stock::path_is_absolute ( path ) && stock::path_within ( path, root, within ) ? within : stock::text ( given );

}

bool workshop::browsing_folder ( const action_context& at, const char* given, stock::text& folder, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	stock::text named ( given ? given : "" );

	folder = named.empty ( ) ? root : stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( root, named ) );

	if ( !stock::path_holds ( root, folder ) ) {

		why = stock::writer ( ).add ( folder ).add ( " is not inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !os::file_is_folder ( folder ) ) {

		why = stock::writer ( ).add ( folder ).add ( " is not a folder" ).take ( );

		return false;

	}

	return true;

}

bool workshop::browsing_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder;
	stock::list < listing_entry > entries;

	if ( !browsing_folder ( at, given.get ( "folder" ), folder, out.message ) || !listing_read ( folder, entries, out.message ) )
		return false;

	stock::writer lines;
	int32_t folders = 0;

	for ( const listing_entry& one : entries ) {

		lines.add ( listing_kind_name ( one.kind ) ).letter ( '\t' ).number ( one.size ).letter ( '\t' ).add ( one.name ).letter ( '\n' );
		folders += one.kind == listing_kind::FOLDER ? 1 : 0;

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( folders ).add ( folders == 1 ? " folder and " : " folders and " ).number ( entries.count ( ) - folders ).add ( entries.count ( ) - folders == 1 ? " file in " : " files in " ).add ( folder ).take ( );

	return true;

}

bool workshop::browsing_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder;

	if ( !browsing_folder ( at, given.get ( "folder" ), folder, out.message ) )
		return false;

	*at.content = folder;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CONTENT ) );
	out.message = stock::writer ( ).add ( "showing " ).add ( folder ).take ( );

	return true;

}

const char* workshop::browsing_tile_name ( int32_t size ) {

	const char* names [ BROWSING_TILES ] = { "small", "medium", "large" };

	return names [ stock::clamp ( size, 0, BROWSING_TILES - 1 ) ];

}

const char* workshop::browsing_tile_title ( int32_t size ) {

	const char* titles [ BROWSING_TILES ] = { "Small", "Medium", "Large" };

	return titles [ stock::clamp ( size, 0, BROWSING_TILES - 1 ) ];

}

int32_t workshop::browsing_tile_find ( const char* name ) {

	for ( int32_t i = 0; name && i < BROWSING_TILES; i++ )
		if ( stock::equal ( browsing_tile_name ( i ), name ) )
			return i;

	return -1;

}

bool workshop::browsing_tiles ( action_context& at, const action_values& given, action_result& out ) {

	int32_t size = browsing_tile_find ( given.get ( "size" ) );

	if ( size < 0 ) {

		out.message = stock::text ( "tiles are small, medium or large" );

		return false;

	}

	*at.tile_size = size;
	out.message = stock::writer ( ).add ( "the Content view shows " ).add ( browsing_tile_name ( size ) ).add ( " tiles" ).take ( );

	return true;

}