#include "workshop/parcels/parcels.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/linking/linking.h"
#include "workshop/querying/querying.h"
#include "code/build/driver/driver.h"
#include "content/parcels/parcels.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::parcels_register ( action_registry& registry ) {

	const action_row rows [ ] = {

		{
			.name = "content_export",
			.title = "Export files",
			.description = "Writes files and folders of the game, and every file those need, into one .parcel file that another project imports. Ids, import settings and notes go with them. Code goes only when it is picked itself.",
			.keywords = "parcel package share move copy project asset dependencies",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = parcels_export,
			.arguments = {
				{ .name = "files", .tip = "The files or folders, named from the game's folder, split by |", .required = true },
				{ .name = "to", .tip = "The .parcel file to write; one in build/exports named after the first file when left out", .fallback = "" }
			}
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::parcels_export ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_links own;
	content::asset_links* links = nullptr;
	stock::list < stock::text > picked;
	stock::text to ( given.get ( "to" ) );

	imports_split ( given.get ( "files" ), picked );

	if ( picked.empty ( ) ) {

		out.message = stock::text ( "no files were named" );

		return false;

	}

	if ( !linking_read ( at, own, links, out.message ) )
		return false;

	stock::text root = browsing_root ( *at.game );

	if ( to.empty ( ) )
		to = content::parcels_name ( stock::path_join ( root, PARCELS_FOLDER ), stock::path_is_absolute ( picked [ 0 ] ) ? picked [ 0 ] : stock::path_join ( root, picked [ 0 ] ) );
	else if ( !content::parcels_is ( to ) )
		to = stock::writer ( ).add ( to ).add ( PARCELS_ENDING ).take ( );

	to = code::build_absolute ( to );
	out.value = to;

	return parcels_send ( *links, picked, to, out.message );

}

bool workshop::parcels_send ( const content::asset_links& links, const stock::list < stock::text >& picked, const stock::text& to, stock::text& said ) {

	stock::list < content::parcel_item > items;
	content::billet_report report;
	int32_t missing = 0;

	if ( !content::parcels_gather ( links, picked, items, said ) || !content::parcels_write ( links.root, items, to, report, said ) )
		return false;

	for ( const content::parcel_item& one : items ) {

		int32_t at = content::links_find ( links, one.file );

		missing += at >= 0 ? links.files [ at ].missing.count ( ) : 0;

	}

	stock::writer out;

	out.add ( "exported " ).number ( items.count ( ) ).add ( items.count ( ) == 1 ? " file to " : " files to " ).add ( querying_relative ( links.root, to ) ).add ( ", " ).bytes ( report.written );

	if ( missing > 0 )
		out.add ( "; " ).number ( missing ).add ( missing == 1 ? " file they name is missing" : " files they name are missing" );

	said = out.take ( );

	return true;

}

bool workshop::parcels_clash_of ( const stock::list < content::import_result >& done, parcel_clash& out ) {

	out = parcel_clash ( );

	for ( const content::import_result& one : done ) {

		if ( one.left != content::import_left::CLASH && one.left != content::import_left::CODE )
			continue;

		if ( out.path.empty ( ) )
			out.path = one.from;

		if ( !( one.from == out.path ) )
			continue;

		if ( one.left == content::import_left::CODE )
			out.code++;
		else if ( out.count++ == 0 )
			out.first = stock::path_name ( one.to );

	}

	return out.count > 0 || out.code > 0;

}

bool workshop::parcels_answer ( const char* words, content::import_clash& out ) {

	const char* names [ ] = { "stop", "keep", "take" };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !stock::equal ( words, names [ i ] ) )
			continue;

		out = static_cast < content::import_clash > ( i );

		return true;

	}

	return false;

}