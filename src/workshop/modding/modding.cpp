#include "workshop/modding/modding.h"
#include "workshop/browsing/browsing.h"
#include "workshop/project/project.h"
#include "ship/mods/mods.h"
#include "content/packs/listing/listing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::modding_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "mod_make",
		.title = "Make mod",
		.description = "Packs a folder of files into a mod for the shipped game. A file with the path of one of the game's own stands in for it; the others are added.",
		.keywords = "mod modification workshop addon pack",
		.needs = ACTION_NEEDS_PROJECT,
		.journaled = false,
		.run = modding_make,
		.arguments = {
			{ .name = "folder", .tip = "The folder with the mod's files, laid out like the game's folder", .required = true },
			{ .name = "title", .tip = "The name players see; the folder's name when left out" },
			{ .name = "author", .tip = "Who made it" },
			{ .name = "version", .tip = "Its version, such as 1.2" },
			{ .name = "about", .tip = "What it does" },
			{ .name = "out", .tip = "The .billet file to write; beside the folder when left out" }
		}
	} );

}

bool workshop::modding_make ( action_context& at, const action_values& given, action_result& out ) {

	stock::text folder = stock::path_normalize ( stock::text ( given.get ( "folder" ) ) );
	stock::text to = stock::text ( given.get ( "out" ) );
	ship::mod_about about;
	int32_t files = 0;

	stock::text root = browsing_root ( *at.game );

	if ( folder.empty ( ) || folder == "." ) {

		out.message = stock::text ( "name the folder with the mod's files" );

		return false;

	}

	if ( !stock::path_is_absolute ( folder ) )
		folder = stock::path_join ( root, folder );

	if ( !to.empty ( ) && !stock::path_is_absolute ( to ) )
		to = stock::path_join ( root, to );

	about.title = stock::text ( given.get ( "title" ) );
	about.author = stock::text ( given.get ( "author" ) );
	about.version = stock::text ( given.get ( "version" ) );
	about.about = stock::text ( given.get ( "about" ) );
	about.game = at.game->name;

	if ( about.title.empty ( ) )
		about.title = stock::path_name ( folder );

	if ( to.empty ( ) )
		to = stock::writer ( ).add ( folder ).add ( BILLET_ENDING ).take ( );

	if ( !to.ends ( BILLET_ENDING ) ) {

		out.message = stock::text ( "a mod's file ends in .billet" );

		return false;

	}

	if ( !ship::mods_make ( folder, to, about, files, out.message ) )
		return false;

	out.value = to;
	out.message = stock::writer ( ).add ( "wrote " ).add ( to ).add ( " with " ).number ( files ).add ( files == 1 ? " file" : " files" ).take ( );

	return true;

}