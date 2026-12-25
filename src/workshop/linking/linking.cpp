#include "workshop/linking/linking.h"
#include "workshop/adopting/adopting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "content/holding/holding.h"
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
			.name = "content_replace",
			.title = "Use another file",
			.description = "Makes every scene, map, model, material, code or other text file of the game that names one file name another of the same kind instead, the open scene included. The replaced file stays where it is, and may be one that is missing. Undo puts every file back.",
			.keywords = "replace references swap relink missing merge duplicate asset",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.run = linking_replace,
			.arguments = { file, { .name = "with", .tip = "The file to use instead, named from the game's folder", .required = true } }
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
		},

		{
			.name = "content_check",
			.title = "Check the files",
			.description = "Looks through every file of the game with the project's checks and lists what is wrong, one per line: the check (missing, unreadable, letters, copies, parts, or own for a check in the game's code), the file, then what is wrong with it. A second run opens only what changed.",
			.keywords = "validate verify broken damaged missing duplicate asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_check
		},

		{
			.name = "content_held",
			.title = "Files loaded ahead",
			.description = "Lists the files game code has loaded with assets.load while it plays, one per line: the file, whether it is loading, ready, failed or no longer wanted, and what went wrong if it failed.",
			.keywords = "assets load memory held streaming handle asset",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = linking_held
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

bool workshop::linking_replace ( action_context& at, const action_values& given, action_result& out ) {

	content::asset_links own;
	content::asset_links* read = nullptr;
	content::replace_plan plan;
	content::replace_count count;
	stock::text old ( given.get ( "file" ) );
	stock::text now ( given.get ( "with" ) );
	stock::writer lines;
	stock::writer said;
	int32_t files = 0;

	if ( !linking_read ( at, own, read, out.message ) )
		return false;

	content::asset_links links = *read;
	int32_t open = at.doc ? content::links_find ( links, stock::path_normalize ( at.doc->name ) ) : -1;

	if ( !content::replacing_plan ( links, old, now, plan, out.message ) )
		return false;

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		const content::link_file& one = links.files [ i ];
		content::replace_count before = count;
		stock::text whole;
		stock::text changed;

		if ( i == plan.from || !content::links_names ( one ) )
			continue;

		if ( one.binary ) {

			count.left += one.uses.has ( plan.from ) ? 1 : 0;

			continue;

		}

		if ( i == open ) {

			if ( !linking_replace_scene ( at, links, one, plan, count, out.message ) )
				return false;

		} else if ( revising_load ( one.path, whole ) && content::replacing_text ( links, one, plan, whole, changed, count ) && !revising_store ( at, one.path, changed, "Use another file", out.message ) ) {

			return false;

		}

		if ( count.changed == before.changed )
			continue;

		lines.add ( querying_relative ( links.root, one.path ) ).letter ( '\n' );
		files++;

	}

	if ( count.changed == 0 && count.left == 0 )
		said.add ( "no file names " ).add ( old );
	else
		said.number ( files ).add ( files == 1 ? " file now uses " : " files now use " ).add ( stock::path_name ( plan.now ) );

	if ( count.left > 0 )
		said.add ( "; " ).number ( count.left ).add ( count.left == 1 ? " place still names " : " places still name " ).add ( stock::path_name ( old ) ).add ( ", in a binary file or one that only takes files beside it" );

	out.value = lines.take ( );
	out.message = said.take ( );

	return count.changed > 0;

}

bool workshop::linking_replace_scene ( action_context& at, const content::asset_links& links, const content::link_file& one, const content::replace_plan& plan, content::replace_count& count, stock::text& why ) {

	stock::lines_writer saved;
	stock::text changed;
	adopted_count taken;

	world::scenes_save ( *at.doc->in, at.doc->scene, saved );

	stock::text whole ( saved.out.get ( ), saved.out.size ( ) );

	return !content::replacing_text ( links, one, plan, whole, changed, count ) || adopting_merge ( *at.doc, whole, changed, taken, why );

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

bool workshop::linking_check ( action_context& at, const action_values& given, action_result& out ) {

	content::check_run own;
	content::check_run& run = at.checks ? *at.checks : own;
	stock::text root = browsing_root ( *at.game );
	stock::writer lines;

	run.worker.join ( );
	run.busy = false;
	content::checking_start ( run, root, at.game->checks, at.game->parts );
	run.worker.join ( );
	run.busy = at.checks != nullptr;

	if ( !run.fine ) {

		out.message = stock::writer ( ).add ( "cannot walk " ).add ( root ).take ( );

		return false;

	}

	for ( const content::check_finding& one : run.found ) {

		stock::text shown = querying_relative ( root, one.path );

		lines.add ( content::checking_facts [ static_cast < int32_t > ( one.rule ) ].name ).letter ( '\t' ).add ( shown ).letter ( '\t' ).add ( content::checking_line ( one, shown ) ).letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = content::checking_said ( run.found.count ( ) );

	return true;

}

bool workshop::linking_held ( action_context& at, const action_values& given, action_result& out ) {

	stock::list < content::held_line > held;
	stock::text root = browsing_root ( *at.game );
	stock::writer lines;

	content::holding_lines ( held );

	for ( const content::held_line& one : held ) {

		const char* state = one.wanted == 0 ? "no longer wanted" : one.state == content::held_state::READY ? "ready" : one.state == content::held_state::FAILED ? "failed" : "loading";

		lines.add ( querying_relative ( root, one.path ) ).letter ( '\t' ).add ( state );

		if ( !one.why.empty ( ) )
			lines.letter ( '\t' ).add ( one.why );

		lines.letter ( '\n' );

	}

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( held.count ( ) ).add ( held.count ( ) == 1 ? " file is loaded ahead" : " files are loaded ahead" ).take ( );

	return true;

}