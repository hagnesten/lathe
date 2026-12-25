#include "workshop/revisiting/revisiting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/committing/committing.h"
#include "workshop/contrasting/contrasting.h"
#include "workshop/journal/journal.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::revisiting_register ( action_registry& registry ) {

	const argument_row version = { .name = "version", .tip = "A commit, branch or tag; HEAD is the last commit", .fallback = REVISITING_NEWEST };
	const argument_row file = { .name = "file", .tip = "A scene, pattern, material graph or state machine in the game's folder; empty is the open scene" };
	const action_row rows [ ] = {
		{
			.name = "scene_compare",
			.title = "Compare with last commit",
			.shape = gui::glyph::BRANCH,
			.description = "Lists what differs between a scene, pattern, material graph or state machine in a Git commit and the same file now: entities, nodes or states added and removed, and each part changed with its lines then and now. For the open scene the list follows every change until stopped with state_compare.",
			.menu = "Git/Compare scene with last commit",
			.keywords = "git scene pattern compare diff difference changes version commit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = revisiting_compare,
			.arguments = { version, file }
		},
		{
			.name = "scene_versions",
			.title = "List versions of the scene",
			.shape = gui::glyph::LIST,
			.description = "Lists the Git commits that changed a scene or pattern, newest first, one per line as commit, day and message.",
			.keywords = "git scene pattern history log versions commits",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = revisiting_versions,
			.arguments = { file }
		},
		{
			.name = "scene_restore",
			.title = "Restore scene from a commit",
			.shape = gui::glyph::UNDO,
			.description = "Puts the open scene back as it was in a Git commit, as one step that undoes: the whole scene, or only the named components.",
			.keywords = "git scene restore revert go back version commit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = revisiting_restore,
			.arguments = { version, { .name = "components", .tip = "Component names split by spaces; only these are put back, on entities in both; empty puts back the whole scene" } }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::revisiting_version_fine ( const stock::text& version, stock::text& why ) {

	bool fine = !version.empty ( ) && version [ 0 ] != '-';

	for ( int32_t i = 0; fine && i < version.size ( ); i++ )
		fine = version [ i ] > ' ' && version [ i ] != ':';

	if ( !fine )
		why = stock::text ( "a version is a commit, branch or tag, with no spaces or colons" );

	return fine;

}

stock::text workshop::revisiting_file ( const action_context& at, const char* given ) {

	if ( !given || !given [ 0 ] )
		return at.doc ? stock::path_normalize ( at.doc->name ) : stock::text ( );

	return stock::path_normalize ( browsing_place ( *at.game, stock::text ( given ) ) );

}

bool workshop::revisiting_open ( action_context& at, const stock::text& file, changes_state& git, stock::text& inside, action_result& out ) {

	changes_state* shown = at.changes;

	at.changes = nullptr;

	bool found = committing_state ( at, git, out, VERSIONING_QUICK ) != nullptr;

	at.changes = shown;

	if ( !found )
		return false;

	if ( !git.repository ) {

		out.message = stock::text ( "the game's folder is not in a Git repository" );

		return false;

	}

	if ( stock::path_relative_to ( file, stock::path_normalize ( git.top ), inside ) && !inside.starts ( ".." ) )
		return true;

	out.message = stock::writer ( ).add ( file ).add ( " is outside the Git repository" ).take ( );

	return false;

}

bool workshop::revisiting_read ( action_context& at, const stock::text& file, const stock::text& version, stock::text& letters, action_result& out ) {

	changes_state git;
	stock::text inside;
	stock::text why;
	stock::list < stock::text > show;

	if ( !revisiting_version_fine ( version, out.message ) || !revisiting_open ( at, file, git, inside, out ) )
		return false;

	versioning_words ( show, "show", "--no-textconv" );
	show.push ( stock::writer ( ).add ( version ).letter ( ':' ).add ( inside ).take ( ) );

	git_end ended = versioning_ask ( git, show, letters, why, VERSIONING_QUICK );

	if ( ended == git_end::FINE )
		return true;

	out.message = ended == git_end::REFUSED ? stock::writer ( ).add ( "there is no " ).add ( inside ).add ( " in " ).add ( version ).take ( ) : why;

	return false;

}

void workshop::revisiting_parse ( const stock::text& said, stock::list < scene_version >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t at = 0; at <= said.size ( ); at++ ) {

		if ( at < said.size ( ) && said [ at ] != '\n' )
			continue;

		stock::text line = said.part ( from, at - from );
		int32_t first = line.find ( "\t" );
		stock::text rest = first > 0 ? line.part ( first + 1, line.size ( ) - first - 1 ) : stock::text ( );
		int32_t second = rest.find ( "\t" );

		from = at + 1;

		if ( second < 0 )
			continue;

		scene_version made;

		made.commit = line.part ( 0, first );
		made.day = rest.part ( 0, second );
		made.message = rest.part ( second + 1, rest.size ( ) - second - 1 );
		out.push ( stock::move ( made ) );

	}

}

bool workshop::revisiting_list ( action_context& at, const stock::text& file, stock::list < scene_version >& found, action_result& out ) {

	changes_state git;
	stock::text inside;
	stock::text said;
	stock::text why;
	stock::list < stock::text > log;

	found.clear ( );

	if ( !revisiting_open ( at, file, git, inside, out ) )
		return false;

	versioning_words ( log, "log", "--format=%h%x09%cs%x09%s" );
	log.push ( stock::writer ( ).add ( "--max-count=" ).number ( REVISITING_LISTED ).take ( ) );
	log.push ( stock::text ( "--" ) );
	log.push ( inside );

	git_end ended = versioning_ask ( git, log, said, why, VERSIONING_QUICK );

	if ( ended == git_end::LATE || ended == git_end::UNSTARTED ) {

		out.message = why;

		return false;

	}

	if ( ended == git_end::FINE )
		revisiting_parse ( said, found );

	return true;

}

bool workshop::revisiting_compare ( action_context& at, const action_values& given, action_result& out ) {

	stock::text version ( given.get ( "version" ) );
	stock::text file = revisiting_file ( at, given.get ( "file" ) );
	stock::text letters;

	stock::list < compared_entity > base;

	if ( !shelving_ready ( at, out ) )
		return false;

	if ( !contrasting_can ( file ) ) {

		out.message = stock::text ( "only scenes, patterns, material graphs and state machines can be compared" );

		return false;

	}

	if ( !revisiting_read ( at, file, version, letters, out ) || !contrasting_read ( file, letters.get ( ), letters.size ( ), base, out.message ) )
		return false;

	shelving_state& kept = *at.shelving;
	bool open = file == stock::path_normalize ( at.doc->name );

	kept.version_base = stock::move ( base );
	kept.compared = version;
	kept.version = true;
	kept.version_file = open ? stock::text ( ) : file;

	if ( !shelving_refresh ( at, out.message ) )
		return false;

	stock::writer lines;
	int32_t count = kept.differences.count ( );

	for ( const compared_difference& one : kept.differences ) {

		lines.add ( comparing_change_name ( one.change ) ).letter ( ' ' );

		if ( contrasting_numbered ( file ) )
			lines.letter ( '@' ).natural ( one.id ).letter ( ' ' );

		lines.add ( one.type.empty ( ) ? contrasting_entities ( file ) ? "entity" : "all" : one.type.get ( ) ).add ( one.name.empty ( ) ? "" : " " ).add ( one.name ).letter ( '\n' );

	}

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( count ).add ( count == 1 ? " difference between " : " differences between " ).add ( stock::path_name ( file ) ).add ( " in " ).add ( version ).add ( " and now" ).take ( );

	return true;

}

bool workshop::revisiting_versions ( action_context& at, const action_values& given, action_result& out ) {

	stock::text file = revisiting_file ( at, given.get ( "file" ) );
	stock::list < scene_version > found;
	stock::writer lines;

	if ( !revisiting_list ( at, file, found, out ) )
		return false;

	for ( const scene_version& one : found )
		lines.add ( one.commit ).letter ( ' ' ).add ( one.day ).letter ( ' ' ).add ( one.message ).letter ( '\n' );

	out.value = stock::text ( lines.get ( ), lines.size ( ) );
	out.message = stock::writer ( ).number ( found.count ( ) ).add ( found.count ( ) == 1 ? " version of " : " versions of " ).add ( stock::path_name ( file ) ).take ( );

	if ( at.shelving && file == revisiting_file ( at, nullptr ) ) {

		at.shelving->versions = stock::move ( found );
		at.shelving->versions_for = at.doc->name;

	}

	return true;

}

bool workshop::revisiting_restore ( action_context& at, const action_values& given, action_result& out ) {

	stock::text version ( given.get ( "version" ) );
	stock::list < compared_entity > saved;
	stock::text letters;

	if ( !shelving_ready ( at, out ) || !revisiting_read ( at, revisiting_file ( at, nullptr ), version, letters, out ) )
		return false;

	comparing_split ( letters.get ( ), letters.size ( ), saved );

	return shelving_put_back ( at, saved, stock::text ( given.get ( "components" ) ), version, out );

}