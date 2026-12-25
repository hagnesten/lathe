#include "workshop/views/log/log.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/logbook/logbook.h"
#include "workshop/views/output/output.h"

void workshop::views_log ( shell& made ) {

	gui::context& ui = made.ui;
	log_view& view = made.logbook;
	int32_t box = gui::panel ( ui, "log", gui::tone::PANEL, made.look.space_small, made.look.space );
	const gui::node* room = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool narrow = room && room->width < LOG_NARROW;
	stock::list < stock::text > sides;
	stock::list < int32_t > shown;
	stock::text filter;
	stock::text opening;

	gui::grow ( ui, box, 1.0f );
	logbook_sides ( &made.network, sides );
	view.side = view.side < sides.count ( ) ? view.side : 0;

	const stock::list < play::telling_line >& lines = logbook_lines ( made.play, &made.network, view.side );

	views_log_bar ( made, lines, sides, narrow, filter );

	int32_t head = gui::row ( ui, "log head", made.look.space, made.look.space_small );

	gui::size ( ui, gui::row ( ui, "icon room" ), LOG_ICON, 0.0f );
	gui::end ( ui );
	gui::size ( ui, gui::label ( ui, "Tick", gui::tone::TEXT_DIM ), narrow ? LOG_TICK_NARROW : LOG_TICK_WIDTH, 0.0f );

	if ( !narrow )
		gui::size ( ui, gui::label ( ui, "System", gui::tone::TEXT_DIM ), LOG_SYSTEM_WIDTH, 0.0f );

	gui::grow ( ui, gui::label ( ui, "Message", gui::tone::TEXT_DIM ), 1.0f );
	gui::end ( ui );
	ui.nodes [ head ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < lines.count ( ); i++ )
		if ( !view.hidden [ static_cast < int32_t > ( lines [ i ].level ) % TELLING_LEVELS ] && logbook_holds ( lines [ i ], filter ) )
			shown.push ( i );

	int32_t list = gui::scroller ( ui, "log rows", 0.0f );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ list ].id );
	bool following = !before || before->scroll >= gui::scroller_hidden ( *before ) - 1.0f;
	float height = made.look.control_height;
	int32_t last = 0;

	if ( following && ui.nodes [ list ].scroll >= ( before ? before->scroll : 0.0f ) )
		ui.nodes [ list ].scroll = NODES_FAR;

	int32_t first = gui::scroller_rows_begin ( ui, list, shown.count ( ), height, last );

	for ( int32_t i = first; i < last; i++ )
		views_log_row ( made, lines [ shown [ i ] ], narrow, opening );

	gui::scroller_rows_end ( ui, shown.count ( ), height, last );

	if ( lines.empty ( ) )
		gui::label ( ui, "Nothing yet; a system that takes a lathe::report writes here", gui::tone::TEXT_DIM );
	else if ( shown.empty ( ) )
		gui::label ( ui, "No line matches the filters", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

void workshop::views_log_bar ( shell& made, const stock::list < play::telling_line >& lines, const stock::list < stock::text >& sides, bool narrow, stock::text& filter ) {

	gui::context& ui = made.ui;
	log_view& view = made.logbook;
	int32_t bar = gui::row ( ui, "log bar", made.look.space_small );
	int32_t counts [ TELLING_LEVELS ] = { 0, 0, 0, 0 };
	stock::text typed;
	int32_t picked = view.side;

	gui::align ( ui, bar, gui::node_align::CENTER );

	for ( const play::telling_line& one : lines )
		counts [ static_cast < int32_t > ( one.level ) % TELLING_LEVELS ]++;

	for ( int32_t level = TELLING_LEVELS - 1; level >= 0; level-- )
		views_log_toggle ( made, level, counts [ level ], narrow );

	int32_t search = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "log search", view.search.get ( ), typed ) ) )
		view.search = typed;

	gui::field_hint ( ui, search, "Search Log" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );
	filter = ui.nodes [ search ].focused ? ui.editing : view.search;

	if ( sides.count ( ) > 1 ) {

		int32_t chooser = ui.nodes.count ( );

		if ( gui::choice ( ui, "log side", sides [ view.side ].get ( ), sides, picked ) && picked >= 0 && picked < sides.count ( ) )
			view.side = picked;

		ui.nodes [ chooser ].want_width = narrow ? LOG_SIDE_NARROW : LOG_SIDE_WIDTH;
		gui::tip ( ui, chooser, "Whose log to show" );

	}

	int32_t pausing = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Pause on errors", view.pausing ) )
		shell_act ( made, view.pausing ? "play_log_pause on=off" : "play_log_pause on=on" );

	gui::with_icon ( ui, pausing, gui::glyph::PAUSE, view.pausing ? gui::tone::ACCENT : gui::tone::TEXT_DIM );
	gui::tip ( ui, pausing, shell_tip ( made, "play_log_pause" ).get ( ) );

	if ( narrow )
		gui::icon_only ( ui, pausing );

	int32_t clear = ui.nodes.count ( );

	if ( gui::button ( ui, "Clear the log" ) )
		shell_act ( made, "play_log_clear" );

	gui::with_icon ( ui, clear, gui::glyph::REMOVE, gui::tone::TEXT_DIM );
	gui::icon_only ( ui, clear );
	gui::flat ( ui, clear );
	gui::tip ( ui, clear, shell_tip ( made, "play_log_clear" ).get ( ) );
	gui::end ( ui );

}

void workshop::views_log_toggle ( shell& made, int32_t level, int32_t count, bool narrow ) {

	const char* ones [ TELLING_LEVELS ] = { "Detail", "Note", "Warning", "Error" };
	const char* many [ TELLING_LEVELS ] = { "Details", "Notes", "Warnings", "Errors" };
	gui::context& ui = made.ui;
	stock::writer words;
	stock::writer tip;
	bool hidden = made.logbook.hidden [ level ];
	int32_t at = ui.nodes.count ( );

	words.number ( count );
	tip.add ( many [ level ] ).add ( hidden ? " are hidden: click to show them" : " are shown: click to hide them" );

	if ( !narrow )
		words.letter ( ' ' ).add ( count == 1 ? ones [ level ] : many [ level ] );

	if ( gui::button ( ui, "log level", level ) )
		made.logbook.hidden [ level ] = !hidden;

	ui.nodes [ at ].words = words.take ( );
	gui::with_icon ( ui, at, views_log_glyph ( static_cast < lathe::report_level > ( level ) ), hidden ? gui::tone::TEXT_DIM : views_log_tone ( static_cast < lathe::report_level > ( level ) ) );
	gui::tip ( ui, at, tip.get ( ) );
	ui.nodes [ at ].flat = hidden;
	ui.nodes [ at ].ink = hidden ? gui::tone::TEXT_DIM : gui::tone::TEXT;

}

void workshop::views_log_row ( shell& made, const play::telling_line& one, bool narrow, stock::text& opening ) {

	gui::context& ui = made.ui;
	stock::writer key;
	stock::writer tick;
	stock::writer whole;

	key.add ( "line " ).number ( one.serial );
	tick.number ( one.tick );
	whole.add ( one.system ).add ( ": " ).add ( one.words );

	int32_t row = gui::row ( ui, key.get ( ), made.look.space, made.look.space_small );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = made.logbook.picked == one.serial ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::icon ( ui, "level", views_log_glyph ( one.level ), LOG_ICON, views_log_tone ( one.level ) );
	gui::size ( ui, gui::label ( ui, tick.get ( ), gui::tone::TEXT_DIM ), narrow ? LOG_TICK_NARROW : LOG_TICK_WIDTH, 0.0f );

	if ( !narrow ) {

		int32_t system = gui::label ( ui, one.system.get ( ), gui::tone::TEXT_DIM );

		gui::size ( ui, system, LOG_SYSTEM_WIDTH, 0.0f );
		ui.nodes [ system ].cut_end = true;
		ui.nodes [ system ].tip = one.system;

	}

	stock::text file;
	int32_t number = 0;
	bool placed = views_output_place ( one.words, file, number );
	int32_t folder = placed ? file.size ( ) - stock::path_name ( file ).size ( ) : 0;
	int32_t said = gui::label ( ui, one.words.part ( folder, one.words.size ( ) - folder ).get ( ), gui::tone::TEXT );

	gui::grow ( ui, said, 1.0f );
	ui.nodes [ said ].cut_end = true;
	ui.nodes [ said ].tip = narrow ? whole.take ( ) : one.words;
	gui::end ( ui );

	if ( !hovered || !ui.pointer.down || ui.was_down )
		return;

	made.logbook.picked = one.serial;

	if ( placed && ui.pointer.twice )
		opening = action_line ( "code_edit" ).text ( "file", file ).number ( "line", number ).take ( );

}

gui::glyph workshop::views_log_glyph ( lathe::report_level level ) {

	const gui::glyph marks [ TELLING_LEVELS ] = { gui::glyph::TEXT_FILE, gui::glyph::INFO, gui::glyph::WARNING, gui::glyph::ERROR };

	return marks [ static_cast < int32_t > ( level ) % TELLING_LEVELS ];

}

gui::tone workshop::views_log_tone ( lathe::report_level level ) {

	const gui::tone tones [ TELLING_LEVELS ] = { gui::tone::TEXT_DIM, gui::tone::ACCENT, gui::tone::WARNING, gui::tone::DANGER };

	return tones [ static_cast < int32_t > ( level ) % TELLING_LEVELS ];

}