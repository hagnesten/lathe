#include "workshop/imports/imports.h"
#include "workshop/rejoining/rejoining.h"
#include "workshop/browsing/browsing.h"
#include "workshop/labeling/labeling.h"
#include "workshop/listing/listing.h"
#include "workshop/making/making.h"
#include "workshop/parcels/parcels.h"
#include "workshop/querying/querying.h"
#include "content/guests/bringing/bringing.h"
#include "content/guests/crates/crates.h"
#include "content/sheens/sheens.h"
#include "content/importing/importing.h"
#include "content/origins/origins.h"
#include "content/database/database.h"
#include "content/naming/naming.h"
#include "world/assets/assets.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::imports_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "content_import",
			.title = "Import files",
			.description = "Copies files and folders into the game's content and gives every picture, model, sound and font a .asset file beside it with its permanent id and import settings. A name already taken gets a number. A .parcel another project exported brings its files to the places they had there. A Unity project's folder or a .unitypackage brings its scenes, prefabs and assets, and a list of the scripts to write again. A MaterialX file brings its materials with their graphs and pictures.",
			.menu = "Game/Content/Import files",
			.keywords = "import add bring copy assets files drag drop",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = imports_files,
			.arguments = {
				{ .name = "files", .tip = "The files or folders to bring in, in full, split by |", .required = true },
				{ .name = "folder", .tip = "A folder inside the game's folder, named from it (art/heroes) or in full; the folder the Content view shows when left out, else the game's folder" },
				{ .name = "clash", .kind = argument_kind::CHOICE, .tip = "What to do when a .parcel, a Unity project, a .unitypackage or a MaterialX file holds a file that differs from the game's own at the same place: stop and bring nothing, keep the game's, or take the other and put the game's in .lathe/replaced", .fallback = "stop", .choices = "stop keep take" },
				{ .name = "code", .kind = argument_kind::TRUTH, .tip = "Brings the code and programs a .parcel holds too; the editor builds and runs the game's code, so say yes only to a parcel you trust", .fallback = "false" }
			}
		},
		{
			.name = "content_again",
			.title = "Import again",
			.description = "Takes the files the game's files were imported from once more where they changed, in place: the id, the import settings and every use stay. A file changed in the game too is left alone unless clash says what to do. A file a project, a .unitypackage, a .parcel or a MaterialX file brought has that imported again.",
			.menu = "Game/Content/Import again",
			.keywords = "reimport update refresh source changed import",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = imports_again,
			.arguments = {
				{ .name = "files", .tip = "The game's files, named from its folder or in full, split by |; every file whose source changed when left out" },
				{ .name = "clash", .kind = argument_kind::CHOICE, .tip = "What to do with a file changed in the game too: stop and leave it, keep the game's from now on, or take the new one and put the game's in .lathe/replaced", .fallback = "stop", .choices = "stop keep take" }
			}
		},
		{
			.name = "content_scan",
			.title = "Scan content",
			.description = "Walks the game's folder and keeps every asset's .asset file right: new files get one with a new id, a file moved without it takes the one it left behind when the name is the same, a copied id gets a new one, and .asset files whose file is gone are removed.",
			.menu = "Game/Content/Scan content",
			.keywords = "refresh reimport assets ids database sidecar",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = imports_scan
		},
		{
			.name = "content_import_pick",
			.title = "Import",
			.description = "Opens the system's file dialog to pick files to import into the folder the Content view shows.",
			.menu = "Game/Import",
			.keywords = "import add browse dialog open assets files",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = imports_ask
		}
	};

	actions_rows ( registry, rows );

}

void workshop::imports_split ( const char* given, stock::list < stock::text >& out ) {

	stock::text all ( given ? given : "" );
	int32_t from = 0;

	out.clear ( );

	for ( int32_t at = 0; at <= all.size ( ); at++ ) {

		if ( at < all.size ( ) && all [ at ] != IMPORTS_SPLIT )
			continue;

		int32_t first = from;
		int32_t last = at;

		while ( first < last && ( all [ first ] == ' ' || all [ first ] == '\t' ) )
			first++;

		while ( last > first && ( all [ last - 1 ] == ' ' || all [ last - 1 ] == '\t' ) )
			last--;

		if ( last > first )
			out.push ( all.part ( first, last - first ) );

		from = at + 1;

	}

}

bool workshop::imports_files ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	stock::text folder;
	content::import_site site;

	imports_split ( given.get ( "files" ), files );

	if ( files.empty ( ) ) {

		out.message = stock::text ( "no files were named" );

		return false;

	}

	if ( !imports_folder ( at, given.get ( "folder" ), folder, out.message ) )
		return false;

	if ( at.intake )
		at.intake->worker.join ( );

	if ( !parcels_answer ( given.get ( "clash" ), site.clash ) ) {

		out.message = stock::text ( "clash is stop, keep or take" );

		return false;

	}

	site.root = browsing_root ( *at.game );
	site.base = at.intake ? &at.intake->base : nullptr;
	site.code = stock::equal ( given.get ( "code" ), "true" );

	rejoining_shapes shapes;

	if ( at.doc && at.doc->in )
		shapes.types = at.doc->in->types;

	site.plain = at.doc && at.doc->in ? rejoining_plain : nullptr;
	site.plain_given = &shapes;
	content::importing_files ( files, folder, done, nullptr, &site );

	if ( at.parcel ) {

		parcels_clash_of ( done, *at.parcel );
		at.parcel->folder = folder;

	}

	if ( !labeling_brought ( at.game->folder, site.root, done, out.message ) )
		return false;

	return imports_report ( done, folder, site.root, out );

}

bool workshop::imports_again ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < stock::text > files;
	stock::list < content::import_result > done;
	content::import_site site;
	rejoining_shapes shapes;

	imports_split ( given.get ( "files" ), files );

	if ( at.intake )
		at.intake->worker.join ( );

	if ( !parcels_answer ( given.get ( "clash" ), site.clash ) ) {

		out.message = stock::text ( "clash is stop, keep or take" );

		return false;

	}

	site.root = browsing_root ( *at.game );
	site.base = at.intake ? &at.intake->base : nullptr;

	for ( stock::text& one : files ) {

		stock::text relative;

		if ( !making_relative ( site.root, one, relative ) || !os::file_exists ( stock::path_join ( site.root, relative ) ) ) {

			out.message = stock::writer ( ).add ( one ).add ( " is not a file in the game's folder" ).take ( );

			return false;

		}

		one = stock::path_join ( site.root, relative );

	}

	if ( at.doc && at.doc->in )
		shapes.types = at.doc->in->types;

	site.plain = at.doc && at.doc->in ? rejoining_plain : nullptr;
	site.plain_given = &shapes;
	content::origins_again ( files, done, site );

	if ( done.empty ( ) ) {

		out.message = stock::text ( "nothing that was imported has changed" );

		return true;

	}

	return imports_report ( done, site.root, site.root, out );

}

bool workshop::imports_folder ( const action_context& at, const char* named, stock::text& folder, stock::text& why ) {

	if ( ( !named || !named [ 0 ] ) && at.content && stock::path_holds ( browsing_root ( *at.game ), *at.content ) )
		named = at.content->get ( );

	return browsing_folder ( at, named, folder, why );

}

int32_t workshop::imports_follow ( const content::asset_database& base, world::world& in ) {

	int32_t followed = world::assets_follow ( in, content::naming_look, &base );

	for ( const content::asset_record& record : base.records )
		world::assets_learn ( in, content::naming_value ( base, record ), content::ids_text ( record.id ) );

	return followed;

}

bool workshop::imports_report ( const stock::list < content::import_result >& done, const stock::text& folder, const stock::text& root, action_result& out ) {

	int32_t fine = 0;
	int32_t tried = 0;
	int32_t same = 0;
	int32_t kept = 0;
	int32_t ruled = 0;
	int32_t packed = 0;
	int32_t joined = 0;
	int32_t held = 0;
	stock::text project;
	bool sheen = false;
	bool noted = false;
	parcel_clash clash;
	stock::text first_why;
	stock::writer lines;

	for ( const content::import_result& one : done ) {

		if ( one.folder )
			continue;

		packed += one.packed ? 1 : 0;

		if ( one.packed && project.empty ( ) && !content::parcels_is ( one.from ) )
			project = stock::path_join ( folder, models::mtlx_is ( one.from ) || content::crates_is ( one.from ) ? stock::path_stem ( one.from ) : stock::path_name ( one.from ) );

		sheen = sheen || ( one.packed && models::mtlx_is ( one.from ) );
		noted = noted || ( one.packed && one.fine && stock::path_name ( one.to ) == SHEENS_NOTES );

		joined += one.fine && one.joined ? 1 : 0;
		held += one.kept;
		same += one.left == content::import_left::SAME ? 1 : 0;
		kept += one.left == content::import_left::KEPT ? 1 : 0;
		ruled += one.left == content::import_left::RULED ? 1 : 0;

		if ( one.left != content::import_left::NONE )
			continue;

		tried++;

		if ( one.fine ) {

			fine++;
			lines.add ( one.to ).letter ( '\t' ).add ( content::kinds_name ( one.kind ) ).letter ( '\t' ).add ( content::ids_empty ( one.id ) ? "-" : content::ids_text ( one.id ).get ( ) ).letter ( '\n' );

			continue;

		}

		if ( first_why.empty ( ) )
			first_why = one.why;

	}

	for ( const content::import_result& one : done )
		if ( one.folder && !one.fine && first_why.empty ( ) )
			first_why = one.why;

	out.value = stock::text ( lines.get ( ), lines.size ( ) );

	stock::writer said;

	if ( parcels_clash_of ( done, clash ) && clash.count > 0 ) {

		said.number ( clash.count ).add ( clash.count == 1 ? " file in " : " files in " ).add ( stock::path_name ( clash.path ) ).add ( clash.count == 1 ? " differs from the game's own: " : " differ from the game's own, first " ).add ( clash.first ).add ( "; import it with clash=keep or clash=take" );
		out.message = said.take ( );

		return false;

	}

	stock::text shown = querying_relative ( root, !project.empty ( ) ? project : folder );

	said.add ( "imported " ).number ( fine );

	if ( fine != tried )
		said.add ( " of " ).number ( tried );

	said.add ( tried == 1 ? " file into " : " files into " ).add ( project.empty ( ) && packed == done.count ( ) && packed > 0 ? stock::text ( "the places they had" ) : root == shown ? stock::text ( "the game's folder" ) : shown );

	if ( noted && sheen )
		said.add ( "; " SHEENS_NOTES " there says what differs from the original" );
	else if ( !project.empty ( ) && !sheen )
		said.add ( "; " BRINGING_LIST " there lists what is left to do" );

	if ( same > 0 )
		said.add ( "; " ).number ( same ).add ( " already here" );

	if ( kept > 0 )
		said.add ( "; " ).number ( kept ).add ( " of the game's own kept" );

	if ( joined > 0 )
		said.add ( "; " ).number ( joined ).add ( joined == 1 ? " file joined with what was changed here" : " files joined with what was changed here" );

	if ( held > 0 )
		said.add ( "; " ).number ( held ).add ( held == 1 ? " value changed on both sides, kept as it is here" : " values changed on both sides, kept as they are here" );

	if ( ruled > 0 )
		said.add ( "; " ).number ( ruled ).add ( " left out by a rule" );

	if ( clash.code > 0 )
		said.add ( "; " ).number ( clash.code ).add ( clash.code == 1 ? " code file left out, code=true brings it" : " code files left out, code=true brings them" );

	if ( !first_why.empty ( ) )
		said.add ( "; " ).add ( first_why );

	out.message = stock::text ( said.get ( ) );

	return fine > 0 || ( tried == 0 && first_why.empty ( ) );

}

bool workshop::imports_scan ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_database base;
	content::asset_scan report;
	stock::text root = browsing_root ( *at.game );

	if ( at.intake )
		at.intake->worker.join ( );

	if ( !content::database_scan ( base, root, report, out.message ) )
		return false;

	stock::writer lines;

	for ( const content::asset_record& one : base.records ) {

		stock::text named;

		if ( !stock::path_relative_to ( one.path, root, named ) )
			named = one.path;

		lines.add ( content::ids_text ( one.id ) ).letter ( '\t' ).add ( content::kinds_name ( one.kind ) ).letter ( '\t' ).add ( named ).letter ( '\n' );

	}

	for ( const stock::text& one : report.problems )
		lines.add ( "problem\t" ).add ( one ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( report.found ).add ( report.found == 1 ? " asset: " : " assets: " ).number ( report.made ).add ( " new, " ).number ( report.adopted ).add ( " moved, " ).number ( report.renewed ).add ( " given new ids, " ).number ( report.dropped ).add ( " left behind removed" ).take ( );

	return true;

}

bool workshop::imports_ask ( action_context& at, const action_values& given, action_result& out ) {

	*at.import_asked = true;
	out.message = stock::text ( "picking files to import" );

	return true;

}