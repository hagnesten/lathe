#include "workshop/parting/parting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/configuring/configuring.h"
#include "workshop/project/project.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::parting_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "part_list",
			.title = "Parts of the game",
			.description = "Lists the parts of the game that ship in packs of their own, one per line as name and folder.",
			.keywords = "part bundle pack ship download split list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = parting_list
		},
		{
			.name = "part_set",
			.title = "Set a part of the game",
			.description = "Makes a folder a part of the game: everything in it ships in a pack of its own, which players may get later or not at all. With was, changes a part that is there.",
			.keywords = "part bundle pack ship download split folder chunk",
			.needs = ACTION_NEEDS_PROJECT,
			.run = parting_set,
			.arguments = {
				{ .name = "folder", .tip = "The folder, named from the game's folder", .required = true },
				{ .name = "name", .tip = "The name of its pack, of letters, digits, - and _; made from the folder's own when left out" },
				{ .name = "was", .tip = "The name of the part to change" }
			}
		},
		{
			.name = "part_drop",
			.title = "Drop a part of the game",
			.description = "Puts a part's files back into the game's own pack from the next ship. No file changes.",
			.keywords = "part bundle pack ship remove join",
			.needs = ACTION_NEEDS_PROJECT,
			.run = parting_drop,
			.arguments = {
				{ .name = "name", .tip = "The part's name", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::parting_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::writer lines;
	int32_t count = at.game->parts.count ( );

	for ( const content::game_part& one : at.game->parts )
		lines.add ( one.name ).letter ( '\t' ).add ( one.folder ).letter ( '\n' );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " part" : " parts" ).take ( );

	return true;

}

bool workshop::parting_set ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text folder ( given.get ( "folder" ) );
	stock::text name ( given.get ( "name" ) );
	stock::text was ( given.get ( "was" ) );
	int32_t place = -1;

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	if ( !was.empty ( ) ) {

		place = content::parts_find ( changed.parts, was );

		if ( place < 0 ) {

			out.message = stock::writer ( ).add ( "the game has no part named " ).add ( was ).take ( );

			return false;

		}

		changed.parts.remove ( place );

	}

	if ( name.empty ( ) )
		name = was.empty ( ) ? content::parts_name ( changed.parts, folder ) : was;

	if ( !content::parts_add ( changed.parts, name, folder, out.message ) )
		return false;

	content::game_part made = changed.parts.back ( );

	if ( !os::file_is_folder ( stock::path_join ( browsing_root ( *at.game ), made.folder ) ) ) {

		out.message = stock::writer ( ).add ( "there is no folder " ).add ( made.folder ).add ( " in the game's folder" ).take ( );

		return false;

	}

	if ( place >= 0 ) {

		changed.parts.pop ( );
		changed.parts.insert ( place, made );

	}

	if ( !configuring_store ( *at.game, changed, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( made.folder ).add ( " ships as the part " ).add ( made.name ).take ( );

	return true;

}

bool workshop::parting_drop ( action_context& at, const action_values& given, action_result& out ) {

	project changed;
	stock::text name ( given.get ( "name" ) );

	if ( !project_open ( at.game->file, changed, out.message ) )
		return false;

	int32_t place = content::parts_find ( changed.parts, name );

	if ( place < 0 ) {

		out.message = stock::writer ( ).add ( "the game has no part named " ).add ( name ).take ( );

		return false;

	}

	stock::text folder = changed.parts [ place ].folder;

	changed.parts.remove ( place );

	if ( !configuring_store ( *at.game, changed, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( folder ).add ( " ships with the rest of the game again" ).take ( );

	return true;

}