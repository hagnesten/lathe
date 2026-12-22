#include "workshop/linking/linking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "content/intake/intake.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::linking_register ( action_registry& registry ) {

	const argument_row file = { .name = "file", .tip = "A file, named from the game's folder", .required = true };

	const action_row rows [ ] = {

		{
			.name = "content_uses",
			.title = "Files this uses",
			.description = "Lists the files of the game that a scene, model, map, code or other file names, one path per line.",
			.keywords = "dependencies references uses needs asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_uses,
			.arguments = { file }
		},

		{
			.name = "content_users",
			.title = "Files that use this",
			.description = "Lists the files of the game that name a file, one path per line: what would break without it.",
			.keywords = "references used by dependents who asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_users,
			.arguments = { file }
		},

		{
			.name = "content_unused",
			.title = "Unused files",
			.description = "Lists the pictures, models, sounds, fonts and maps that no scene, code or other file of the game leads to, one per line with its size in bytes. A file whose name the game puts together while it runs is listed too.",
			.keywords = "unused orphans clean size asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_unused
		},

		{
			.name = "content_missing",
			.title = "Missing files",
			.description = "Lists the files that are named but not there, one per line: the file that names it, then the name.",
			.keywords = "missing broken references lost asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_missing
		}

	};

	actions_rows ( registry, rows );

}

bool workshop::linking_read ( action_context& at, content::asset_links& own, content::asset_links*& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );

	if ( at.intake )
		at.intake->worker.join ( );

	out = at.intake ? &at.intake->links : &own;

	if ( content::links_scan ( *out, root ) )
		return true;

	why = stock::writer ( ).add ( "cannot walk " ).add ( root ).take ( );

	return false;

}

bool workshop::linking_beside ( action_context& at, const action_values& given, action_result& out, bool users ) {

	content::asset_links own;
	content::asset_links* links = nullptr;
	stock::text named ( given.get ( "file" ) );
	stock::writer lines;

	if ( !linking_read ( at, own, links, out.message ) )
		return false;

	int32_t found = content::links_find ( *links, stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( links->root, named ) ) );

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( "there is no " ).add ( named ).add ( " in the game's folder" ).take ( );

		return false;

	}

	const content::link_file& one = links->files [ found ];
	const stock::list < int32_t >& others = users ? one.users : one.uses;

	for ( int32_t other : others )
		lines.add ( querying_relative ( links->root, links->files [ other ].path ) ).letter ( '\n' );

	stock::writer said;

	if ( users )
		said.number ( others.count ( ) ).add ( others.count ( ) == 1 ? " file uses " : " files use " ).add ( stock::path_name ( one.path ) );
	else
		said.add ( stock::path_name ( one.path ) ).add ( " uses " ).number ( others.count ( ) ).add ( others.count ( ) == 1 ? " file" : " files" );

	out.value = lines.take ( );
	out.message = said.take ( );

	return true;

}

bool workshop::linking_uses ( action_context& at, const action_values& given, action_result& out ) {

	return linking_beside ( at, given, out, false );

}

bool workshop::linking_users ( action_context& at, const action_values& given, action_result& out ) {

	return linking_beside ( at, given, out, true );

}

bool workshop::linking_unused ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_links own;
	content::asset_links* links = nullptr;
	stock::writer lines;
	int32_t count = 0;
	int64_t bytes = 0;

	if ( !linking_read ( at, own, links, out.message ) )
		return false;

	for ( const content::link_file& one : links->files ) {

		if ( !content::links_unused ( one ) )
			continue;

		lines.add ( querying_relative ( links->root, one.path ) ).letter ( '\t' ).number ( one.size ).letter ( '\n' );
		count++;
		bytes += one.size;

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " file is" : " files are" ).add ( " not used, " ).number ( bytes ).add ( " bytes" ).take ( );

	return true;

}

bool workshop::linking_missing ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_links own;
	content::asset_links* links = nullptr;
	stock::writer lines;
	int32_t count = 0;

	if ( !linking_read ( at, own, links, out.message ) )
		return false;

	for ( const content::link_file& one : links->files )
		for ( const stock::text& name : one.missing ) {

			lines.add ( querying_relative ( links->root, one.path ) ).letter ( '\t' ).add ( name ).letter ( '\n' );
			count++;

		}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " named file is missing" : " named files are missing" ).take ( );

	return true;

}