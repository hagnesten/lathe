#include "workshop/views/errors/errors.h"
#include "workshop/toolbar/toolbar.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_errors ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "errors", gui::tone::PANEL, made.look.space_small, made.look.space );
	int32_t bar = gui::row ( ui, "errors bar", made.look.space_small );
	stock::text typed;
	stock::text opening;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ box ].id );

	gui::grow ( ui, box, 1.0f );
	gui::align ( ui, bar, gui::node_align::CENTER );
	views_errors_toggle ( made, 0, made.errors.problems.errors, "Error", "Errors" );
	views_errors_toggle ( made, 1, made.errors.problems.warnings, "Warning", "Warnings" );
	views_errors_toggle ( made, 2, made.errors.problems.notes, "Message", "Messages" );

	int32_t search = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "errors search", made.errors.search.get ( ), typed ) ) )
		made.errors.search = typed;

	gui::field_hint ( ui, search, "Search Error List" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );

	if ( views_errors_analyze ( made, last && last->width < ERRORS_NARROW ) )
		opening = stock::text ( "code_analyze" );

	gui::end ( ui );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : made.errors.search;
	int32_t head = gui::row ( ui, "errors head", made.look.space, made.look.space_small );

	gui::size ( ui, gui::row ( ui, "icon room" ), ERRORS_ICON, 0.0f );
	gui::end ( ui );
	int32_t described = gui::label ( ui, "Description", gui::tone::TEXT_DIM );

	gui::grow ( ui, described, 1.0f );
	ui.nodes [ described ].cut_end = true;
	gui::size ( ui, gui::label ( ui, "File", gui::tone::TEXT_DIM ), ERRORS_FILE_WIDTH, 0.0f );

	int32_t numbered = gui::label ( ui, "Line", gui::tone::TEXT_DIM );

	gui::size ( ui, numbered, ERRORS_LINE_WIDTH, 0.0f );
	gui::end ( ui );
	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = made.look.control_height;
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].ruled = true;

	int32_t list = gui::scroller ( ui, "error rows", 0.0f );
	bool started = ui.pointer.down && !ui.was_down;
	int32_t shown = 0;

	gui::grow ( ui, list, 1.0f );
	gui::scroller_heading ( ui, list, numbered );

	for ( int32_t i = 0; i < made.errors.problems.items.count ( ); i++ ) {

		const code::problem& one = made.errors.problems.items [ i ];

		if ( !views_errors_shows ( made, one, filter ) )
			continue;

		stock::writer key;
		stock::writer where;

		key.add ( "error " ).number ( i );

		int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
		bool hovered = ui.nodes [ row ].hovered;
		bool picked = made.errors.picked == i;

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].ruled = true;
		ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;
		gui::icon ( ui, "level", views_errors_glyph ( one.level ), ERRORS_ICON, views_errors_tone ( one.level ) );

		int32_t said = gui::label ( ui, one.message.get ( ), gui::tone::TEXT );

		gui::grow ( ui, said, 1.0f );
		ui.nodes [ said ].cut_end = true;
		ui.nodes [ said ].tip = one.message;

		int32_t file = gui::label ( ui, stock::path_name ( one.file ).get ( ), gui::tone::TEXT_DIM );

		gui::size ( ui, file, ERRORS_FILE_WIDTH, 0.0f );
		ui.nodes [ file ].cut_middle = true;
		ui.nodes [ file ].tip = one.file;
		where.number ( one.line );
		gui::size ( ui, gui::label ( ui, where.get ( ), gui::tone::TEXT_DIM ), ERRORS_LINE_WIDTH, 0.0f );
		gui::end ( ui );

		if ( started && hovered ) {

			made.errors.picked = i;

			if ( ui.pointer.twice )
				opening = views_errors_open_line ( one );

		}

		shown++;

	}

	if ( made.errors.problems.items.empty ( ) )
		gui::label ( ui, made.at && made.at->game ? "No problems from the last build" : "Open a project to see its build problems", gui::tone::TEXT_DIM );
	else if ( shown == 0 )
		gui::label ( ui, "No problem matches the filters", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

bool workshop::views_errors_analyze ( shell& made, bool narrow ) {

	gui::context& ui = made.ui;
	bool ready = made.at && made.at->game && !made.at->game->module.empty ( ) && !made.analysis.busy;
	const char* words = made.analysis.busy ? "Analyzing" : "Analyze code";

	if ( narrow )
		return shell_icon_tool ( made, words, "code_analyze", gui::glyph::CHECK, gui::tone::NONE, ready );

	int32_t at = ui.nodes.count ( );
	bool clicked = gui::button ( ui, words );

	gui::tip ( ui, at, "Follow the paths through the game's code and list what can go wrong" );
	ui.nodes [ at ].ink = ready ? gui::tone::TEXT : gui::tone::TEXT_DIM;

	return clicked && ready;

}

void workshop::views_errors_toggle ( shell& made, int32_t level, int32_t count, const char* one, const char* many ) {

	gui::context& ui = made.ui;
	stock::writer words;
	int32_t at = ui.nodes.count ( );
	bool hidden = made.errors_hidden [ level ];

	words.number ( count ).letter ( ' ' ).add ( count == 1 ? one : many );

	if ( gui::button ( ui, words.get ( ), level ) )
		made.errors_hidden [ level ] = !hidden;

	gui::with_icon ( ui, at, views_errors_glyph ( static_cast < code::problem_level > ( level ) ), hidden ? gui::tone::TEXT_DIM : views_errors_tone ( static_cast < code::problem_level > ( level ) ) );
	gui::tip ( ui, at, hidden ? "Hidden: click to show them" : "Shown: click to hide them" );
	ui.nodes [ at ].flat = hidden;
	ui.nodes [ at ].ink = hidden ? gui::tone::TEXT_DIM : gui::tone::TEXT;

}

bool workshop::views_errors_shows ( const shell& made, const code::problem& one, const stock::text& filter ) {

	int32_t level = static_cast < int32_t > ( one.level );

	if ( level >= 0 && level < SHELL_PROBLEM_LEVELS && made.errors_hidden [ level ] )
		return false;

	return filter.empty ( ) || stock::contains_folded ( one.message.get ( ), filter.get ( ) ) || stock::contains_folded ( one.file.get ( ), filter.get ( ) );

}

gui::glyph workshop::views_errors_glyph ( code::problem_level level ) {

	return level == code::problem_level::ERROR ? gui::glyph::ERROR : level == code::problem_level::WARNING ? gui::glyph::WARNING : gui::glyph::INFO;

}

gui::tone workshop::views_errors_tone ( code::problem_level level ) {

	return level == code::problem_level::ERROR ? gui::tone::DANGER : level == code::problem_level::WARNING ? gui::tone::WARNING : gui::tone::MARK;

}

stock::text workshop::views_errors_open_line ( const code::problem& one ) {

	return action_line ( "code_edit" ).text ( "file", one.file ).number ( "line", one.line ).take ( );

}