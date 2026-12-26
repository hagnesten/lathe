#include "workshop/arriving/arriving.h"
#include "workshop/viewing/viewing.h"
#include "graphics/baked/keeping/keeping.h"
#include "content/kinds/kinds.h"
#include "animation/skeletal/shelf/shelf.h"
#include "content/settings/ruling/ruling.h"
#include "image/atlas/atlas.h"
#include "world/assets/assets.h"
#include "workshop/views/output/output.h"
#include "workshop/browsing/browsing.h"
#include "workshop/querying/querying.h"
#include "workshop/imports/imports.h"
#include "workshop/making/making.h"
#include "workshop/filming/filming.h"
#include "workshop/vaults/vaults.h"
#include "gui/widgets/boxes/boxes.h"
#include "stock/strings/writer/writer.h"
#include "stock/strings/paths/paths.h"

void workshop::shell_dropped ( shell& made, const stock::list < stock::text >& files ) {

	if ( files.empty ( ) || !made.registry || !made.at )
		return;

	if ( !made.at->game ) {

		shell_say ( made, "open a project to import files into it" );
		made.status_wrong = true;

		return;

	}

	stock::text folder;
	stock::text why;

	if ( !imports_folder ( *made.at, "", folder, why ) ) {

		shell_say ( made, why.get ( ) );
		made.status_wrong = true;

		return;

	}

	content::intake_ask ( made.intake, browsing_root ( *made.at->game ), files, folder );
	shell_show ( made, dock_view::CONTENT );

}

void workshop::shell_files_changed ( shell& made, const stock::text& root, const stock::list < os::watch_event >& changes, stock::list < stock::text >& reload ) {

	bool rescan = false;
	stock::group < stock::text > changed;
	stock::list < stock::text > resting;

	reload.clear ( );

	for ( const os::watch_event& one : changes ) {

		if ( one.change == os::watch_change::OVERFLOW ) {

			rescan = true;

			continue;

		}

		stock::text path = stock::path_normalize ( stock::path_join ( root, one.path ) );
		bool side = content::sidecars_is ( path );
		content::asset_kind kind = content::kinds_of ( path );

		content::link_file named;

		named.path = path;
		named.kind = kind;
		named.role = content::links_role ( path );

		if ( content::links_names ( named ) || side || ( one.change != os::watch_change::CHANGED && ( kind != content::asset_kind::NONE || one.change == os::watch_change::RENAMED ) ) )
			rescan = true;

		stock::text source = side ? content::sidecars_source ( path ) : path;
		bool cuts = image::atlas_ending ( path );

		if ( ( cuts || content::kinds_of ( source ) != content::asset_kind::NONE ) && ( side ? os::file_exists ( source ) : one.change != os::watch_change::REMOVED ) && changed.add ( source ) )
			reload.push ( source );

		if ( one.change != os::watch_change::REMOVED ) {

			content::links_resting ( made.intake.links, source, resting );

			for ( const stock::text& model : resting )
				if ( changed.add ( model ) )
					reload.push ( model );

		}

		if ( content::ruling_is ( path ) )
			made.defaults_changed.push ( stock::path_parent ( path ) );

		if ( ( path.ends ( FLESH_ENDING ) || path.ends ( KEEPING_ENDING ) ) && changed.add ( path ) )
			reload.push ( path );

		if ( animation::shelf_refresh ( source.get ( ) ) )
			shell_say ( made, stock::text ( stock::writer ( ).add ( "reloaded " ).add ( stock::path_name ( path ) ).get ( ) ).get ( ) );

	}

	if ( rescan )
		shell_assets ( made );

	if ( !changes.empty ( ) ) {

		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;

	}

}

bool workshop::shell_taught_waits ( const shell& made ) {

	return made.taught_at != content::teaching_now.changes.load ( ) || !made.taught_changed.empty ( );

}

void workshop::shell_taught_changed ( shell& made, stock::list < stock::text >& reload ) {

	int32_t now = content::teaching_now.changes.load ( );

	if ( made.taught_at != now ) {

		stock::list < content::taught_reader > fresh;

		content::teaching_list ( fresh );

		for ( const content::taught_reader& one : fresh ) {

			bool same = false;

			for ( const content::taught_reader& before : made.taught )
				same = same || ( before.ending == one.ending && before.stamp == one.stamp && before.kind == one.kind );

			if ( !same )
				made.taught_changed.push ( one.ending );

		}

		for ( const content::taught_reader& before : made.taught ) {

			bool there = false;

			for ( const content::taught_reader& one : fresh )
				there = there || before.ending == one.ending;

			if ( !there )
				made.taught_changed.push ( before.ending );

		}

		made.taught = stock::move ( fresh );
		made.taught_at = now;
		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;
		shell_assets ( made );

		return;

	}

	if ( made.intake.busy || !made.intake.waiting.empty ( ) )
		return;

	for ( const content::asset_record& record : made.intake.base.records ) {

		stock::text ending = stock::path_extension ( record.path );

		for ( const stock::text& one : made.taught_changed ) {

			if ( !stock::equal_folded ( one.get ( ), ending.get ( ) ) )
				continue;

			reload.push ( record.path );
			animation::shelf_refresh ( record.path.get ( ) );

			break;

		}

	}

	made.taught_changed.clear ( );

}

void workshop::shell_defaults_changed ( shell& made, stock::list < stock::text >& reload ) {

	if ( made.intake.busy )
		return;

	stock::group < stock::text > folders;
	stock::group < stock::text > listed;

	for ( const stock::text& one : reload )
		listed.add ( one );

	for ( const stock::text& folder : made.defaults_changed ) {

		stock::list < content::folder_default > given;
		stock::list < content::import_rule > rules;
		stock::text why;

		if ( !folders.add ( folder ) )
			continue;

		if ( !content::defaults_load ( folder, given, why ) || !content::ruling_load ( folder, rules, why ) )
			shell_say ( made, why.get ( ) );

		for ( const content::asset_record& record : made.intake.base.records )
			if ( content::known_has ( record.kind ) && stock::path_holds ( folder, record.path ) && listed.add ( record.path ) ) {

				reload.push ( record.path );
				animation::shelf_refresh ( record.path.get ( ) );

			}

	}

	made.defaults_changed.clear ( );

}

void workshop::shell_assets ( shell& made ) {

	if ( made.at && made.at->game )
		content::intake_ask ( made.intake, browsing_root ( *made.at->game ), stock::list < stock::text > ( ), stock::text ( ) );

}

void workshop::shell_intake ( shell& made ) {

	if ( content::intake_take ( made.intake ) ) {

		made.content.unused.clear ( );
		made.content.notes.clear ( );

		for ( const content::link_file& one : made.intake.links.files )
			if ( content::links_unused ( one ) )
				made.content.unused.add ( one.path );

		for ( const content::asset_record& one : made.intake.base.records )
			if ( !one.notes.empty ( ) )
				made.content.notes.set ( one.path, one.notes );

		shell_brought ( made );
		shell_vault_start ( made );

	}

	if ( !made.intake.busy && !made.intake.waiting.empty ( ) && !made.intake.waiting [ 0 ].files.empty ( ) && made.doc && made.doc->in ) {

		made.shapes.types = made.doc->in->types;
		made.intake.plain = rejoining_plain;
		made.intake.plain_given = &made.shapes;

	}

	content::intake_next ( made.intake );

	if ( !made.intake.busy || made.intake.order.files.empty ( ) )
		return;

	stock::writer said;
	int32_t total = made.intake.progress.total.load ( );

	if ( total > 0 )
		said.add ( "Importing " ).number ( made.intake.progress.done.load ( ) ).add ( " of " ).number ( total );
	else
		said.add ( "Looking through the files to import" );

	made.status = stock::text ( said.get ( ) );
	made.status_wrong = false;

}

void workshop::shell_checked ( shell& made ) {

	if ( !content::checking_take ( made.checks ) || !made.at || !made.at->game )
		return;

	stock::text root = browsing_root ( *made.at->game );

	made.output_checks.clear ( );
	made.output_flawed.clear ( );
	made.output_found.clear ( );

	for ( const content::check_finding& one : made.checks.found ) {

		stock::text shown = querying_relative ( root, one.path );

		made.output_checks.push ( content::checking_line ( one, shown ) );
		made.output_flawed.push ( shown );
		made.output_found.push ( one );

	}

	made.output_source = OUTPUT_SOURCE_CHECKS;
	made.output_seen = -1;
	shell_say ( made, stock::writer ( ).add ( "Checked the project: " ).add ( content::checking_said ( made.checks.found.count ( ) ) ).get ( ) );

}

void workshop::shell_analyzed ( shell& made ) {

	if ( !code::analyzing_take ( made.analysis ) || !made.at || !made.at->game )
		return;

	code::analyzing_join ( made.analysis.found, made.errors.built );
	code::analyzing_join ( made.analysis.found, made.errors.problems );
	shell_say ( made, code::analyzing_said ( made.analysis ).get ( ) );

}

bool workshop::shell_tested ( shell& made ) {

	if ( !made.at || !made.at->game || !made.doc || !made.doc->in || made.play.playing )
		return false;

	testing_follow ( made.testing, made.modules );

	if ( !testing_next ( *made.at, made.testing ) )
		return false;

	testing_sum sum = testing_count ( made.testing );

	if ( sum.waiting == 0 )
		shell_say ( made, stock::writer ( ).add ( "Tests: " ).add ( testing_said ( sum ) ).get ( ) );

	return true;

}

void workshop::shell_vault_start ( shell& made ) {

	if ( !made.at || !made.at->game || made.at->game->vault.empty ( ) || made.vault.busy )
		return;

	made.vault.quiet = true;
	content::vaulting_start ( made.vault, content::vault_verb::GET, browsing_root ( *made.at->game ), project_vault ( *made.at->game ), stock::list < stock::text > ( ) );

}

void workshop::shell_vault ( shell& made ) {

	if ( made.vault.busy && ( !made.vault.quiet || made.vault.total.load ( ) > 0 ) ) {

		made.status = vaults_progress ( made.vault );
		made.status_wrong = false;

	}

	if ( !content::vaulting_take ( made.vault ) )
		return;

	stock::text said;
	bool fine = vaults_said ( made.vault, said );
	bool moved = false;

	if ( made.vault.files.empty ( ) )
		made.vault_states.clear ( );

	for ( const content::vault_file& one : made.vault.found ) {

		moved = moved || one.moved;
		made.vault_states.set ( one.path, one.state );

	}

	if ( !made.vault.quiet || moved || ( !fine && !( said == made.vault_told ) ) ) {

		shell_say ( made, said.get ( ) );
		made.status_wrong = !fine;

	}

	made.vault_told = fine ? stock::text ( ) : said;

	if ( moved )
		shell_assets ( made );

}

void workshop::shell_films ( shell& made ) {

	if ( made.films.busy ) {

		made.status = filming_progress ( made.films );
		made.status_wrong = false;

	}

	if ( !films::making_take ( made.films ) )
		return;

	shell_say ( made, filming_said ( made.films ).get ( ) );
	made.status_wrong = !made.films.fine;

	if ( made.films.fine )
		shell_assets ( made );

}

void workshop::shell_charts ( shell& made ) {

	if ( made.charts.job.busy ) {

		made.status = charts_progress ( made.charts );
		made.status_wrong = false;

	}

	if ( !made.doc || made.doc->open || ( made.at && made.at->playing ) || !graphics::working_take ( made.charts.job ) )
		return;

	action_result done;

	journal_begin ( *made.doc, "Bake light", "" );
	done.fine = charts_keep ( *made.doc, made.charts, done );

	if ( done.fine )
		journal_end ( *made.doc );
	else
		journal_cancel ( *made.doc );

	shell_say ( made, done.message.get ( ) );
	made.status_wrong = !done.fine;

	if ( done.fine )
		shell_assets ( made );

}

void workshop::shell_brought ( shell& made ) {

	const content::intake& run = made.intake;

	if ( !run.order.files.empty ( ) ) {

		action_result done;
		stock::writer said;

		done.fine = imports_report ( run.brought, run.order.folder, made.at && made.at->game ? browsing_root ( *made.at->game ) : stock::text ( ), done );
		said.add ( "content_import" ).add ( done.fine ? ": " : ": refused, " ).add ( done.message );
		shell_say ( made, done.message.get ( ) );
		made.status_wrong = !done.fine;
		made.log.back ( ) = stock::text ( said.get ( ), said.size ( ) );

		int32_t end = done.value.find ( "\t" );

		if ( done.fine && end > 0 )
			made.content.picked = done.value.part ( 0, end );

		stock::text why;

		if ( made.at && made.at->game && !labeling_brought ( made.at->game->folder, run.order.root, run.brought, why ) ) {

			shell_say ( made, why.get ( ) );
			made.status_wrong = true;

		}

		parcels_clash_of ( run.brought, made.parcel );
		made.parcel.folder = run.order.folder;
		made.content.labels_at = SHELL_NEVER;
		made.content.read_at = SHELL_NEVER;
		made.content.tree_at = SHELL_NEVER;

	}

	if ( !run.fine ) {

		made.log.push ( run.why );

		return;

	}

	for ( const stock::text& one : run.scan.problems )
		made.log.push ( one );

	int32_t followed = made.doc ? imports_follow ( run.base, *made.doc->in ) : 0;

	if ( followed > 0 )
		made.log.push ( stock::text ( stock::writer ( ).add ( "content: " ).number ( followed ).add ( followed == 1 ? " field of the scene follows its moved file" : " fields of the scene follow their moved files" ).get ( ) ) );

	int32_t labeled = made.at && made.at->game ? labeling_follow ( made.at->game->folder, run.base ) : 0;

	if ( labeled > 0 ) {

		made.log.push ( stock::writer ( ).add ( "content: the labels of " ).number ( labeled ).add ( labeled == 1 ? " moved file go with it" : " moved files go with them" ).take ( ) );
		made.content.labels_at = SHELL_NEVER;

	}

	if ( run.scan.made + run.scan.adopted + run.scan.renewed + run.scan.dropped == 0 )
		return;

	made.log.push ( stock::text ( stock::writer ( ).add ( "content: " ).number ( run.scan.found ).add ( " assets, " ).number ( run.scan.made ).add ( " new, " ).number ( run.scan.adopted ).add ( " moved, " ).number ( run.scan.renewed ).add ( " given new ids, " ).number ( run.scan.dropped ).add ( " left behind removed" ).get ( ) ) );

}