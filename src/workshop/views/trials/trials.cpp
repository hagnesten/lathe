#include "workshop/views/trials/trials.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/toolbar/toolbar.h"

void workshop::views_trials ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "trials", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	stock::text filter = views_trials_bar ( made );
	stock::text opening;
	int32_t head = gui::row ( ui, "trials head", made.look.space );

	gui::size ( ui, gui::row ( ui, "icon room" ), TRIALS_ICON, 0.0f );
	gui::end ( ui );

	int32_t called = gui::label ( ui, "Test", gui::tone::TEXT_DIM );

	gui::grow ( ui, called, 1.0f );
	ui.nodes [ called ].cut_end = true;
	gui::size ( ui, gui::label ( ui, "Name in code", gui::tone::TEXT_DIM ), TRIALS_NAME_WIDTH, 0.0f );
	gui::size ( ui, gui::label ( ui, "Ticks", gui::tone::TEXT_DIM ), TRIALS_TIME_WIDTH, 0.0f );

	int32_t timed = gui::label ( ui, "Time", gui::tone::TEXT_DIM );

	gui::size ( ui, timed, TRIALS_TIME_WIDTH, 0.0f );
	gui::end ( ui );
	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = made.look.control_height;
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].ruled = true;

	int32_t list = gui::scroller ( ui, "trial rows", 0.0f );
	bool started = ui.pointer.down && !ui.was_down;
	int32_t shown = 0;
	int32_t faults = 0;

	gui::grow ( ui, list, 1.0f );
	gui::scroller_heading ( ui, list, timed );

	for ( int32_t i = 0; i < made.testing.tests.count ( ); i++ ) {

		const match::trial_result& one = made.testing.tests [ i ];

		if ( !views_trials_shows ( made, one, filter ) )
			continue;

		views_trials_row ( made, one, i, started, opening );
		shown++;

		for ( const match::trial_fault& fault : one.faults )
			views_trials_fault ( made, one, fault, faults++, started, opening );

	}

	if ( !made.at || !made.at->game )
		gui::label ( ui, "Open a project to see its tests", gui::tone::TEXT_DIM );
	else if ( !made.testing.problem.empty ( ) )
		gui::label_name ( ui, made.testing.problem.get ( ), gui::tone::DANGER );
	else if ( made.testing.tests.empty ( ) )
		gui::label ( ui, "Mark a function in the game's code with lathe::test and it shows here", gui::tone::TEXT_DIM );
	else if ( shown == 0 )
		gui::label ( ui, "No test matches the filters", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

stock::text workshop::views_trials_bar ( shell& made ) {

	gui::context& ui = made.ui;
	testing_sum sum = testing_count ( made.testing );
	bool ready = made.at && made.at->game && !made.at->playing && !made.testing.tests.empty ( );
	int32_t bar = gui::row ( ui, "trials bar", made.look.space_small );
	stock::text typed;

	gui::align ( ui, bar, gui::node_align::CENTER );

	if ( shell_icon_tool ( made, "Run tests", "test_run", gui::glyph::PLAY, gui::tone::NONE, ready && sum.waiting == 0 ) )
		shell_act ( made, "test_run" );

	if ( shell_icon_tool ( made, "Run failed tests", "test_run failed=true", gui::glyph::REPLAY, gui::tone::NONE, ready && sum.waiting == 0 && sum.failed > 0 ) )
		shell_act ( made, "test_run failed=true" );

	if ( shell_icon_tool ( made, "Stop tests", "test_stop", gui::glyph::STOP, gui::tone::NONE, sum.waiting > 0 ) )
		shell_act ( made, "test_stop" );

	int32_t search = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "trials search", made.testing.search.get ( ), typed ) ) )
		made.testing.search = typed;

	gui::field_hint ( ui, search, "Search tests" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );

	int32_t only = ui.nodes.count ( );
	stock::writer failed;

	failed.number ( sum.failed ).add ( " failed" );

	if ( gui::button ( ui, failed.get ( ) ) )
		made.testing.only_failed = !made.testing.only_failed;

	gui::with_icon ( ui, only, gui::glyph::ERROR, sum.failed > 0 ? gui::tone::DANGER : gui::tone::TEXT_DIM );
	gui::tip ( ui, only, made.testing.only_failed ? "Only failed tests: click to show all" : "Click to show only failed tests" );
	ui.nodes [ only ].flat = !made.testing.only_failed;
	gui::label ( ui, stock::writer ( ).number ( sum.passed ).add ( " passed" ).get ( ), gui::tone::TEXT_DIM );
	gui::end ( ui );

	return ui.nodes [ search ].focused ? ui.editing : made.testing.search;

}

bool workshop::views_trials_shows ( const shell& made, const match::trial_result& one, const stock::text& filter ) {

	return ( !made.testing.only_failed || one.state == match::trial_state::FAILED ) && match::trials_named ( one, filter );

}

void workshop::views_trials_row ( shell& made, const match::trial_result& one, int32_t index, bool started, stock::text& opening ) {

	gui::context& ui = made.ui;
	bool ran = one.state == match::trial_state::PASSED || one.state == match::trial_state::FAILED;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "trial " ).number ( index ).get ( ), made.look.space );
	bool hovered = ui.nodes [ row ].hovered;
	bool ready = made.at && !made.at->playing;
	stock::text run = action_line ( "test_run" ).text ( "only", one.of.name ).take ( );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].ruled = true;
	ui.nodes [ row ].fill = made.testing.picked == one.of.name ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::icon ( ui, "state", views_trials_glyph ( one.state ), TRIALS_ICON, views_trials_tone ( one.state ) );

	int32_t title = gui::label_name ( ui, one.of.title.get ( ) );

	gui::grow ( ui, title, 1.0f );
	ui.nodes [ title ].cut_end = true;

	bool pressed = hovered && shell_icon_tool ( made, "Run this test", run.get ( ), gui::glyph::PLAY, gui::tone::NONE, ready );
	int32_t name = gui::label_name ( ui, one.of.name.get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, name, TRIALS_NAME_WIDTH, 0.0f );
	ui.nodes [ name ].cut_middle = true;

	stock::writer ticks;
	stock::writer took;

	if ( ran ) {

		ticks.number ( one.ticks );
		took.number ( one.took / 1000000 ).add ( " ms" );

	}

	gui::size ( ui, gui::label_name ( ui, ticks.get ( ), gui::tone::TEXT_DIM ), TRIALS_TIME_WIDTH, 0.0f );
	gui::size ( ui, gui::label_name ( ui, took.get ( ), gui::tone::TEXT_DIM ), TRIALS_TIME_WIDTH, 0.0f );
	gui::end ( ui );

	if ( pressed )
		opening = run;

	if ( !started || !hovered )
		return;

	made.testing.picked = one.of.name;

	if ( ui.pointer.twice )
		opening = action_line ( "code_edit" ).text ( "file", one.of.file ).number ( "line", one.of.line ).take ( );

}

void workshop::views_trials_fault ( shell& made, const match::trial_result& of, const match::trial_fault& one, int32_t index, bool started, stock::text& opening ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "trial fault " ).number ( index ).get ( ), made.look.space );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].fill = hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::size ( ui, gui::row ( ui, "fault room" ), TRIALS_ICON, 0.0f );
	gui::end ( ui );

	int32_t said = gui::label_name ( ui, one.words.get ( ), gui::tone::DANGER );

	gui::grow ( ui, said, 1.0f );
	ui.nodes [ said ].cut_end = true;
	ui.nodes [ said ].tip = one.words;

	if ( one.picture >= 0 && one.picture < of.pictures.count ( ) ) {

		const match::trial_picture& shot = of.pictures [ one.picture ];
		stock::text shows = action_line ( "test_picture" ).text ( "only", of.of.name ).text ( "picture", shot.title ).take ( );
		stock::text marks = action_line ( "test_picture" ).text ( "only", of.of.name ).text ( "picture", shot.title ).truth ( "difference", true ).take ( );
		stock::text keeps = action_line ( "test_accept" ).text ( "only", of.of.name ).text ( "picture", shot.title ).take ( );

		if ( shell_icon_tool ( made, shot.fresh ? "Show the new picture" : "Show the kept picture beside the new one", shows.get ( ), gui::glyph::LAYERS, gui::tone::NONE, true ) )
			opening = shows;

		if ( shell_icon_tool ( made, "Show where the pictures differ", marks.get ( ), gui::glyph::SEARCH, gui::tone::NONE, !shot.fresh && shot.share > 0.0 ) )
			opening = marks;

		if ( shell_icon_tool ( made, "Keep the new picture", keeps.get ( ), gui::glyph::CHECK, gui::tone::NONE, true ) )
			opening = keeps;

	}

	int32_t place = gui::label_name ( ui, stock::writer ( ).add ( stock::path_name ( one.file ) ).letter ( '(' ).number ( one.line ).letter ( ')' ).get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, place, TRIALS_NAME_WIDTH, 0.0f );
	ui.nodes [ place ].cut_middle = true;
	ui.nodes [ place ].tip = one.file;
	gui::size ( ui, gui::label_name ( ui, stock::writer ( ).number ( one.tick ).get ( ), gui::tone::TEXT_DIM ), TRIALS_TIME_WIDTH, 0.0f );
	gui::size ( ui, gui::row ( ui, "time room" ), TRIALS_TIME_WIDTH, 0.0f );
	gui::end ( ui );
	gui::end ( ui );

	if ( started && hovered && ui.pointer.twice )
		opening = action_line ( "code_edit" ).text ( "file", one.file ).number ( "line", one.line ).take ( );

}

gui::glyph workshop::views_trials_glyph ( match::trial_state state ) {

	const gui::glyph shapes [ 4 ] = { gui::glyph::CIRCLE, gui::glyph::REPLAY, gui::glyph::CHECK, gui::glyph::ERROR };

	return shapes [ static_cast < int32_t > ( state ) % 4 ];

}

gui::tone workshop::views_trials_tone ( match::trial_state state ) {

	const gui::tone tones [ 4 ] = { gui::tone::TEXT_DIM, gui::tone::MARK, gui::tone::MARK, gui::tone::DANGER };

	return tones [ static_cast < int32_t > ( state ) % 4 ];

}