#include "workshop/vaults/vaults.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/imports/imports.h"
#include "workshop/querying/querying.h"

void workshop::vaults_register ( action_registry& registry ) {

	const char* tip = "Files or folders, named from the game's folder and split by |";
	const action_row rows [ ] = {
		{
			.name = "vault_put",
			.title = "Put files in the vault",
			.description = "Keeps large files in the project's vault instead of in version control: the file's .asset file remembers which version, and .gitignore leaves the file itself out. With no files named, puts back every kept file that changed.",
			.menu = "Game/Content/Put files in the vault",
			.keywords = "large files lfs store share team version control",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = vaults_put,
			.arguments = { { .name = "files", .tip = tip } }
		},
		{
			.name = "vault_get",
			.title = "Get files from the vault",
			.description = "Brings the kept files that are missing or that someone else changed. The editor does this by itself; naming files also takes back changes of your own, whose files stay in .lathe/replaced.",
			.menu = "Game/Content/Get files from the vault",
			.keywords = "large files lfs fetch pull team version control",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = vaults_get,
			.arguments = { { .name = "files", .tip = tip } }
		},
		{
			.name = "vault_status",
			.title = "List vault files",
			.description = "Lists the files kept in the vault, one per line as state, file and size split by tabs. The state is here, missing, outdated for a newer one in the vault, changed for one changed on this PC, or clash for both.",
			.keywords = "large files lfs status missing changed",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = vaults_status,
			.arguments = { { .name = "files", .tip = tip } }
		},
		{
			.name = "vault_stop",
			.title = "Stop the vault",
			.description = "Stops putting files in the vault or getting them from it. Files that are done stay done.",
			.keywords = "large files cancel",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = vaults_stop
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::vaults_put ( action_context& at, const action_values& given, action_result& out ) {

	return vaults_begin ( at, content::vault_verb::PUT, given, out );

}

bool workshop::vaults_get ( action_context& at, const action_values& given, action_result& out ) {

	return vaults_begin ( at, content::vault_verb::GET, given, out );

}

bool workshop::vaults_files ( const action_context& at, const action_values& given, stock::list < stock::text >& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::list < stock::text > named;
	const char* files = given.get ( "files" );

	if ( files )
		imports_split ( files, named );

	for ( const stock::text& one : named ) {

		stock::text place = stock::path_normalize ( stock::path_is_absolute ( one ) ? one : stock::path_join ( root, one ) );

		if ( !stock::path_holds ( root, place ) ) {

			why = stock::writer ( ).add ( one ).add ( " is not in the game's folder" ).take ( );

			return false;

		}

		out.push ( place );

	}

	return true;

}

bool workshop::vaults_begin ( action_context& at, content::vault_verb verb, const action_values& given, action_result& out ) {

	content::vault_run own;
	content::vault_run& run = at.vault ? *at.vault : own;
	stock::list < stock::text > files;
	stock::writer lines;

	if ( at.game->vault.empty ( ) ) {

		out.message = stock::text ( "the project names no vault; set a folder for it on the Project page of the settings" );

		return false;

	}

	if ( !vaults_files ( at, given, files, out.message ) )
		return false;

	if ( run.busy && !run.quiet ) {

		out.message = stock::text ( "the vault is still busy; vault_stop stops it" );

		return false;

	}

	if ( run.busy ) {

		content::vaulting_stop ( run );
		run.worker.join ( );
		run.busy = false;

	}

	run.quiet = false;
	content::vaulting_start ( run, verb, browsing_root ( *at.game ), project_vault ( *at.game ), files );

	if ( at.vault ) {

		out.message = vaults_progress ( run );

		return true;

	}

	run.worker.join ( );
	content::vaulting_take ( run );
	vaults_lines ( run, lines );
	out.value = lines.take ( );

	return vaults_said ( run, out.message );

}

bool workshop::vaults_status ( action_context& at, const action_values& given, action_result& out ) {

	content::vault_run run;
	stock::list < stock::text > files;
	stock::writer lines;
	stock::writer said;

	if ( !vaults_files ( at, given, files, out.message ) )
		return false;

	content::vaulting_start ( run, content::vault_verb::LOOK, browsing_root ( *at.game ), project_vault ( *at.game ), files );
	run.worker.join ( );
	content::vaulting_take ( run );
	vaults_lines ( run, lines );
	out.value = lines.take ( );
	out.message = run.fine ? said.number ( run.found.count ( ) ).add ( run.found.count ( ) == 1 ? " file is kept in the vault" : " files are kept in the vault" ).take ( ) : run.why;

	return run.fine;

}

bool workshop::vaults_stop ( action_context& at, const action_values&, action_result& out ) {

	bool busy = at.vault && at.vault->busy;

	if ( busy )
		content::vaulting_stop ( *at.vault );

	out.message = stock::text ( busy ? "stopping the vault" : "the vault does nothing right now" );

	return true;

}

void workshop::vaults_lines ( const content::vault_run& run, stock::writer& out ) {

	for ( const content::vault_file& one : run.found ) {

		out.add ( content::vaulting_states [ static_cast < int32_t > ( one.state ) ] ).letter ( '\t' ).add ( querying_relative ( run.root, one.path ) ).letter ( '\t' ).number ( one.size );

		if ( !one.why.empty ( ) )
			out.letter ( '\t' ).add ( one.why );

		out.letter ( '\n' );

	}

}

bool workshop::vaults_said ( const content::vault_run& run, stock::text& out ) {

	stock::writer said;
	int32_t moved = 0;
	int32_t failed = 0;
	const content::vault_file* first = nullptr;

	if ( !run.fine ) {

		out = run.why;

		return false;

	}

	for ( const content::vault_file& one : run.found ) {

		moved += one.moved ? 1 : 0;
		failed += one.why.empty ( ) ? 0 : 1;
		first = first || one.why.empty ( ) ? first : &one;

	}

	if ( moved > 0 || failed == 0 )
		said.number ( moved ).add ( moved == 1 ? " file " : " files " ).add ( run.verb == content::vault_verb::PUT ? "put in the vault" : "brought from the vault" );

	if ( first )
		said.add ( said.empty ( ) ? "" : "; " ).add ( querying_relative ( run.root, first->path ) ).add ( ": " ).add ( first->why );

	if ( failed > 1 )
		said.add ( "; and " ).number ( failed - 1 ).add ( " more" );

	if ( !run.why.empty ( ) )
		said.add ( "; " ).add ( run.why );

	out = said.take ( );

	return failed == 0 && run.why.empty ( );

}

stock::text workshop::vaults_progress ( const content::vault_run& run ) {

	stock::writer said;
	int32_t total = run.total.load ( );

	said.add ( run.verb == content::vault_verb::PUT ? "Putting files in the vault" : "Getting files from the vault" );

	if ( total > 0 )
		said.add ( ", " ).number ( stock::min ( run.done.load ( ) + 1, total ) ).add ( " of " ).number ( total );

	return said.take ( );

}