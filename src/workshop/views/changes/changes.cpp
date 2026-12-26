#include "workshop/views/changes/changes.h"
#include "workshop/toolbar/toolbar.h"
#include "workshop/browsing/browsing.h"
#include "workshop/contrasting/contrasting.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_changes ( shell& made ) {

	gui::context& ui = made.ui;
	changes_state& state = made.changes;
	int32_t box = gui::panel ( ui, "changes", gui::tone::PANEL, made.look.space, made.look.space );
	stock::text wanted;

	gui::grow ( ui, box, 1.0f );

	if ( !made.at || !made.at->game ) {

		gui::label ( ui, "Open a project to see its Git changes", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	versioning_open ( state, browsing_root ( *made.at->game ) );

	if ( state.repository && state.job_kind == VERSIONING_JOB_NONE && state.queue.empty ( ) && os::clock_now ( ) - state.checked > VERSIONING_REFRESH )
		versioning_refresh ( state );

	versioning_poll ( state );

	if ( !state.found ) {

		gui::keep_start ( ui, gui::label ( ui, state.problem.get ( ), gui::tone::TEXT_DIM ) );
		gui::end ( ui );

		return;

	}

	if ( !state.repository ) {

		views_changes_start ( made, wanted );
		gui::end ( ui );

		if ( !wanted.empty ( ) )
			shell_act ( made, wanted.get ( ) );

		return;

	}

	views_changes_bar ( made );
	views_changes_commit ( made, wanted );
	views_changes_said ( made );

	int32_t lists = gui::scroller ( ui, "change lists", 0.0f );

	gui::grow ( ui, lists, 1.0f );

	if ( versioning_count ( state, true ) > 0 )
		views_changes_list ( made, true, wanted );

	views_changes_list ( made, false, wanted );
	gui::end ( ui );

	if ( !state.picked.empty ( ) )
		views_changes_diff ( made, wanted );

	gui::end ( ui );

	if ( wanted.empty ( ) )
		return;

	shell_act ( made, wanted.get ( ) );

	if ( wanted.starts ( "scene_compare" ) && made.shelving.version )
		shell_act ( made, "view_show view=states" );

}

void workshop::views_changes_start ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const changes_state& state = made.changes;
	bool looking = state.job_kind == VERSIONING_JOB_TOP || !state.queue.empty ( );

	gui::keep_start ( ui, gui::label ( ui, looking ? "Looking for the repository" : "The game's folder is not in a Git repository", gui::tone::TEXT_DIM ) );

	if ( !looking ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::button ( ui, "Create Git Repository" ) )
			wanted = stock::text ( "git_init" );

		gui::with_icon ( ui, at, gui::glyph::BRANCH );

	}

}

void workshop::views_changes_commit ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	changes_state& state = made.changes;
	stock::text typed;
	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "commit message", state.message.get ( ), typed ) ) )
		state.message = typed;

	gui::field_hint ( ui, field, "Enter a message <Required>" );

	int32_t commit_row = gui::row ( ui, "commit row", made.look.space );
	int32_t staged = versioning_count ( state, true );
	int32_t worked = versioning_count ( state, false );
	stock::text message = ui.nodes [ field ].focused ? ui.editing : state.message;

	gui::align ( ui, commit_row, gui::node_align::CENTER );

	int32_t commit = ui.nodes.count ( );

	if ( gui::button ( ui, staged > 0 ? "Commit Staged" : "Commit All" ) && !message.empty ( ) && ( staged > 0 || worked > 0 ) ) {

		state.message = message;
		wanted = action_line ( "git_commit" ).text ( "message", message ).truth ( "all", staged == 0 ).take ( );

	}

	gui::with_icon ( ui, commit, gui::glyph::CHECK );
	ui.nodes [ commit ].ink = message.empty ( ) || ( staged == 0 && worked == 0 ) ? gui::tone::TEXT_DIM : gui::tone::TEXT;
	gui::tip ( ui, commit, message.empty ( ) ? "Write a message first" : staged > 0 ? "Commit the staged changes" : "Stage every change and commit it" );
	gui::space ( ui, "gap", 1.0f );

	if ( !state.doing.empty ( ) )
		gui::label ( ui, state.doing.get ( ), gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_changes_said ( shell& made ) {

	gui::context& ui = made.ui;
	const changes_state& state = made.changes;

	if ( !state.problem.empty ( ) ) {

		int32_t said = gui::label ( ui, state.problem.get ( ), gui::tone::DANGER );

		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = state.problem;

	} else if ( !state.said.empty ( ) ) {

		int32_t said = gui::label ( ui, state.said.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ said ].cut_end = true;

	}

}

void workshop::views_changes_bar ( shell& made ) {

	gui::context& ui = made.ui;
	changes_state& state = made.changes;
	int32_t bar = gui::row ( ui, "changes bar", made.look.space_small );
	stock::writer branch;
	stock::writer counts;
	stock::text wanted;

	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::icon ( ui, "branch", gui::glyph::BRANCH, ICON_SIZE, gui::tone::TEXT_DIM );
	branch.add ( state.branch.empty ( ) ? "no branch" : state.branch.get ( ) );
	gui::label ( ui, branch.get ( ), gui::tone::TEXT );

	if ( !state.upstream.empty ( ) ) {

		counts.number ( state.ahead ).add ( " out, " ).number ( state.behind ).add ( " in" );

		int32_t said = gui::label ( ui, counts.get ( ), gui::tone::TEXT_DIM );

		ui.nodes [ said ].tip = stock::writer ( ).number ( state.ahead ).add ( " commits to push to " ).add ( state.upstream ).add ( ", " ).number ( state.behind ).add ( " to pull" ).take ( );

	}

	gui::space ( ui, "gap", 1.0f );

	const char* names [ 3 ] = { "Fetch", "Pull", "Push" };
	const char* lines [ 3 ] = { "git_fetch", "git_pull", "git_push" };
	const char* tips [ 3 ] = { "Fetch: see what is new on the remote", "Pull: bring the remote's commits in", "Push: send this branch's commits to the remote" };

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::button ( ui, names [ i ] ) )
			wanted = stock::text ( lines [ i ] );

		gui::flat ( ui, at );
		gui::tip ( ui, at, tips [ i ] );

	}

	int32_t again = ui.nodes.count ( );

	if ( gui::button ( ui, "Refresh" ) )
		versioning_refresh ( state );

	gui::with_icon ( ui, again, gui::glyph::REPLAY, gui::tone::TEXT_DIM );
	gui::icon_only ( ui, again );
	gui::flat ( ui, again );
	gui::tip ( ui, again, "Refresh" );
	gui::end ( ui );

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_changes_list ( shell& made, bool staged, stock::text& wanted ) {

	gui::context& ui = made.ui;
	changes_state& state = made.changes;
	stock::writer title;
	int32_t count = versioning_count ( state, staged );
	int32_t head = gui::row ( ui, staged ? "staged head" : "changes head", made.look.space_small );
	bool head_hovered = ui.nodes [ head ].hovered;
	bool started = ui.pointer.down && !ui.was_down;

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = made.look.control_height;
	title.add ( staged ? "Staged Changes (" : "Changes (" ).number ( count ).letter ( ')' );
	gui::label ( ui, title.get ( ), gui::tone::TEXT );
	gui::space ( ui, "gap", 1.0f );

	if ( count > 0 && head_hovered ) {

		int32_t at = ui.nodes.count ( );

		if ( gui::button ( ui, staged ? "Unstage All" : "Stage All" ) )
			wanted = action_line ( staged ? "git_unstage" : "git_stage" ).text ( "path", "." ).take ( );

		gui::with_icon ( ui, at, staged ? gui::glyph::REMOVE : gui::glyph::ADD, gui::tone::TEXT_DIM );
		gui::icon_only ( ui, at );
		gui::flat ( ui, at );
		gui::tip ( ui, at, staged ? "Unstage All" : "Stage All" );

	}

	gui::end ( ui );

	if ( count == 0 && !staged )
		gui::label ( ui, state.job_kind == VERSIONING_JOB_STATUS && state.files.empty ( ) ? "Reading the changes" : "No changes", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < state.files.count ( ); i++ ) {

		const change_file& one = state.files [ i ];

		if ( staged ? !versioning_staged ( one ) : !versioning_worked ( one ) )
			continue;

		stock::writer key;
		char mark = versioning_mark ( one, staged );
		char letters [ 2 ] = { mark, 0 };

		key.add ( staged ? "staged " : "worked " ).add ( one.path );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;
		bool picked = state.picked == one.path && state.picked_staged == staged;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].radius = made.look.radius;
		ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		int32_t letter = gui::label ( ui, letters, views_changes_tone ( mark ) );

		gui::size ( ui, letter, CHANGES_MARK_WIDTH, 0.0f );
		gui::label ( ui, stock::path_name ( one.path ).get ( ), mark == 'D' ? gui::tone::TEXT_DIM : gui::tone::TEXT );

		stock::text folder = stock::path_parent ( one.path );
		int32_t where = gui::label ( ui, folder.get ( ), gui::tone::TEXT_DIM );

		gui::grow ( ui, where, 1.0f );
		ui.nodes [ where ].cut_middle = true;
		ui.nodes [ where ].tip = one.path;

		if ( hovered ) {

			int32_t at = ui.nodes.count ( );

			if ( gui::button ( ui, staged ? "Unstage" : "Stage" ) )
				wanted = action_line ( staged ? "git_unstage" : "git_stage" ).text ( "path", one.path ).take ( );

			gui::with_icon ( ui, at, staged ? gui::glyph::REMOVE : gui::glyph::ADD, gui::tone::TEXT_DIM );
			gui::icon_only ( ui, at );
			gui::flat ( ui, at );
			gui::tip ( ui, at, staged ? "Unstage" : "Stage" );

		}

		gui::end ( ui );

		if ( started && hovered && wanted.empty ( ) ) {

			versioning_show_diff ( state, one.path, staged );

			if ( ui.pointer.twice && mark != 'D' )
				wanted = action_line ( "code_edit" ).text ( "file", stock::path_join ( state.top, one.path ) ).take ( );

		}

	}

}

void workshop::views_changes_diff ( shell& made, stock::text& wanted ) {

	gui::context& ui = made.ui;
	changes_state& state = made.changes;
	stock::writer heading;
	int32_t list = 0;

	heading.add ( state.picked ).add ( state.picked_staged ? "  (staged)" : "" );

	int32_t head = gui::row ( ui, "diff head", made.look.space );

	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t name = gui::label ( ui, heading.get ( ), gui::tone::TEXT_DIM );

	gui::keep_start ( ui, name );
	gui::grow ( ui, name, 1.0f );

	if ( contrasting_can ( state.picked ) && shell_button ( made, "Compare parts", "scene_compare" ) )
		wanted = action_line ( "scene_compare" ).text ( "file", stock::path_join ( state.top, state.picked ) ).take ( );

	gui::end ( ui );
	list = gui::scroller ( ui, "diff lines", 0.0f, made.look.space_small );
	gui::grow ( ui, list, 1.0f );
	ui.nodes [ list ].fill = gui::tone::BACKGROUND;
	ui.nodes [ list ].radius = made.look.radius;

	if ( state.diff.empty ( ) )
		gui::label ( ui, state.job_kind == VERSIONING_JOB_DIFF ? "Reading the change" : "No lines changed", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < state.diff.count ( ); i++ ) {

		const stock::text& line = state.diff [ i ];
		gui::tone ink = line.starts ( "@@" ) ? gui::tone::ACCENT : line.starts ( "+" ) ? gui::tone::TEXT : line.starts ( "-" ) ? gui::tone::DANGER : gui::tone::TEXT_DIM;
		int32_t at = gui::label ( ui, line.empty ( ) ? " " : line.get ( ), ink, i );

		ui.nodes [ at ].cut_end = true;
		ui.nodes [ at ].inset = made.look.space_small;

		if ( line.starts ( "+" ) )
			ui.nodes [ at ].fill = gui::tone::ACCENT_SOFT;

	}

	gui::end ( ui );

}

gui::tone workshop::views_changes_tone ( char mark ) {

	if ( mark == 'D' )
		return gui::tone::DANGER;

	if ( mark == 'A' || mark == '?' )
		return gui::tone::ACCENT;

	if ( mark == 'U' )
		return gui::tone::WARNING;

	return gui::tone::TEXT_DIM;

}