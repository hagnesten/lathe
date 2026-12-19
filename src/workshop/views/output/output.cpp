#include "workshop/views/output/output.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/calendar/dates/dates.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::views_output ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "output", gui::tone::PANEL, made.look.space_small, made.look.space );
	int32_t bar = gui::row ( ui, "output bar", made.look.space );
	stock::list < stock::text > sources;
	int32_t picked = made.output_source;
	stock::text opening;

	gui::grow ( ui, box, 1.0f );
	gui::align ( ui, bar, gui::node_align::CENTER );
	sources.push ( stock::text ( "Build" ) );
	sources.push ( stock::text ( "Lathe" ) );
	gui::label ( ui, "Show output from:", gui::tone::TEXT_DIM );

	int32_t chooser = ui.nodes.count ( );

	if ( gui::choice ( ui, "output source", sources [ made.output_source ].get ( ), sources, picked ) && picked >= 0 && picked < sources.count ( ) ) {

		made.output_source = picked;
		made.output_seen = -1;

	}

	ui.nodes [ chooser ].want_width = OUTPUT_CHOICE_WIDTH;
	gui::space ( ui, "gap", 1.0f );

	int32_t clear = ui.nodes.count ( );

	if ( gui::button ( ui, "Clear all" ) ) {

		if ( made.output_source == OUTPUT_SOURCE_BUILD )
			made.output_build.clear ( );
		else
			made.log.clear ( );

		made.log_seen = 0;
		made.output_seen = -1;

	}

	gui::with_icon ( ui, clear, gui::glyph::REMOVE, gui::tone::TEXT_DIM );
	gui::icon_only ( ui, clear );
	gui::flat ( ui, clear );
	gui::tip ( ui, clear, "Clear all" );
	gui::end ( ui );

	const stock::list < stock::text >& lines = made.output_source == OUTPUT_SOURCE_BUILD ? made.output_build : made.log;
	int32_t list = gui::scroller ( ui, "output lines", 0.0f, made.look.space_small );
	bool started = ui.pointer.down && !ui.was_down;

	gui::grow ( ui, list, 1.0f );
	ui.nodes [ list ].fill = gui::tone::BACKGROUND;
	ui.nodes [ list ].radius = made.look.radius;

	if ( lines.count ( ) != made.output_seen ) {

		ui.nodes [ list ].scroll = NODES_FAR;
		made.output_seen = lines.count ( );

	}

	if ( lines.empty ( ) )
		gui::label ( ui, made.output_source == OUTPUT_SOURCE_BUILD ? "No builds yet" : "Nothing has happened yet", gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < lines.count ( ); i++ ) {

		int32_t at = gui::label ( ui, lines [ i ].get ( ), gui::tone::TEXT, i );
		stock::text file;
		int32_t number = 0;

		ui.nodes [ at ].cut_end = true;
		ui.nodes [ at ].inset = made.look.space_small;

		if ( started && ui.pointer.twice && ui.nodes [ at ].hovered && views_output_place ( lines [ i ], file, number ) )
			opening = stock::text ( stock::writer ( ).add ( "code_edit file=" ).add ( actions_quoted ( file ) ).add ( " line=" ).number ( number ).get ( ) );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

}

void workshop::views_output_add ( shell& made, const stock::text& line ) {

	if ( made.output_build.count ( ) >= SHELL_OUTPUT_MOST )
		made.output_build.remove ( 0 );

	made.output_build.push ( line );

}

void workshop::views_output_build ( shell& made, const stock::text& name, bool fine, const code::problems& report, int64_t took ) {

	stock::writer start;
	stock::writer end;
	stock::date_parts now = stock::dates_split ( os::calendar_now ( ) + made.hub_offset );

	start.add ( "Build started at " );
	stock::dates_write_time ( now, start );
	start.add ( ": " ).add ( name );
	views_output_add ( made, stock::text ( start.get ( ), start.size ( ) ) );

	for ( const code::problem& one : report.items ) {

		stock::writer line;

		line.add ( one.file );

		if ( one.line > 0 )
			line.letter ( '(' ).number ( one.line ).letter ( ',' ).number ( one.column ).letter ( ')' );

		line.add ( ": " ).add ( code::problem_level_name ( one.level ) ).add ( ": " ).add ( one.message );
		views_output_add ( made, stock::text ( line.get ( ), line.size ( ) ) );

	}

	end.add ( "========== Build " ).add ( fine ? "succeeded" : "failed" ).add ( " in " ).fixed ( static_cast < double > ( took ) / 1.0e9, 2 ).add ( " s: " );
	end.number ( report.errors ).add ( report.errors == 1 ? " error, " : " errors, " ).number ( report.warnings ).add ( report.warnings == 1 ? " warning" : " warnings" ).add ( " ==========" );
	views_output_add ( made, stock::text ( end.get ( ), end.size ( ) ) );

}

bool workshop::views_output_place ( const stock::text& line, stock::text& file, int32_t& number ) {

	int32_t close = line.find ( "): " );

	if ( close <= 0 )
		return false;

	int32_t open = close - 1;

	while ( open > 0 && line [ open ] != '(' )
		open--;

	if ( open <= 0 || line [ open ] != '(' )
		return false;

	int32_t digits = open + 1;

	while ( digits < close && line [ digits ] >= '0' && line [ digits ] <= '9' )
		digits++;

	int64_t found = 0;

	if ( digits == open + 1 || !stock::scan_number ( line.get ( ) + open + 1, digits - open - 1, found ).fine )
		return false;

	file = line.part ( 0, open );
	number = static_cast < int32_t > ( found );

	return true;

}