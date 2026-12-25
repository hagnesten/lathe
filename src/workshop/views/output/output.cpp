#include "workshop/views/output/output.h"
#include "workshop/browsing/browsing.h"
#include "workshop/listing/listing.h"
#include "workshop/querying/querying.h"
#include "workshop/views/content/content.h"
#include "content/cooking/noting/noting.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/calendar/dates/dates.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_output ( shell& made ) {

	gui::context& ui = made.ui;
	int32_t box = gui::panel ( ui, "output", gui::tone::PANEL, made.look.space_small, made.look.space );
	int32_t bar = gui::row ( ui, "output bar", made.look.space );
	stock::list < stock::text > sources;
	int32_t picked = made.output_source;
	stock::text opening;
	stock::text shown;

	if ( made.output_source == OUTPUT_SOURCE_IMPORTS )
		views_output_imports ( made );

	gui::grow ( ui, box, 1.0f );
	gui::align ( ui, bar, gui::node_align::CENTER );
	sources.push ( stock::text ( "Build" ) );
	sources.push ( stock::text ( "Lathe" ) );
	sources.push ( stock::text ( "Imports" ) );
	sources.push ( stock::text ( "Checks" ) );
	gui::label ( ui, "Output from", gui::tone::TEXT_DIM );

	int32_t chooser = ui.nodes.count ( );

	if ( gui::choice ( ui, "output source", sources [ made.output_source ].get ( ), sources, picked ) && picked >= 0 && picked < sources.count ( ) ) {

		made.output_source = picked;
		made.output_seen = -1;

	}

	ui.nodes [ chooser ].want_width = OUTPUT_CHOICE_WIDTH;

	int32_t counts = gui::label ( ui, views_output_counts ( made ).get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ counts ].cut_end = true;
	gui::tip ( ui, counts, views_output_counts ( made ).get ( ) );
	ui.nodes [ counts ].want_width = 1.0f;
	gui::grow ( ui, counts, 1.0f );

	if ( made.output_source == OUTPUT_SOURCE_CHECKS && made.at && made.at->game ) {

		int32_t again = ui.nodes.count ( );

		if ( gui::button ( ui, "Check now" ) )
			content::checking_start ( made.checks, browsing_root ( *made.at->game ), made.at->game->checks, made.at->game->parts );

		gui::with_icon ( ui, again, gui::glyph::CHECK, gui::tone::TEXT_DIM );
		gui::icon_only ( ui, again );
		gui::flat ( ui, again );
		gui::tip ( ui, again, "Check now: look through every file of the game" );

	}

	int32_t clear = ui.nodes.count ( );

	if ( gui::button ( ui, "Clear all" ) )
		views_output_clear ( made );

	gui::with_icon ( ui, clear, gui::glyph::REMOVE, gui::tone::TEXT_DIM );
	gui::icon_only ( ui, clear );
	gui::flat ( ui, clear );
	gui::tip ( ui, clear, "Clear all" );
	gui::end ( ui );

	const stock::list < stock::text >& lines = views_output_lines ( made );
	int32_t list = gui::scroller ( ui, "output lines", 0.0f, made.look.space_small );
	bool started = ui.pointer.down && !ui.was_down;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ list ].id );
	bool wide = last && last->width >= OUTPUT_WIDE;

	gui::grow ( ui, list, 1.0f );
	ui.nodes [ list ].fill = gui::tone::BACKGROUND;
	ui.nodes [ list ].radius = made.look.radius;

	if ( lines.count ( ) != made.output_seen ) {

		ui.nodes [ list ].scroll = NODES_FAR;
		made.output_seen = lines.count ( );

	}

	if ( lines.empty ( ) )
		gui::label ( ui, views_output_empty ( made ), gui::tone::TEXT_DIM );

	for ( int32_t i = 0; i < lines.count ( ); i++ ) {

		int32_t at = ui.nodes.count ( );

		if ( made.output_source == OUTPUT_SOURCE_IMPORTS && i < made.output_notes.count ( ) ) {

			views_output_import ( made, i, wide );

			if ( started && ui.pointer.twice && ui.nodes [ at ].hovered )
				shown = made.output_files [ i ];

			continue;

		}

		if ( made.output_source == OUTPUT_SOURCE_CHECKS && i < made.output_flawed.count ( ) && i < made.output_found.count ( ) ) {

			views_output_check ( made, i, wide );

			if ( started && ui.pointer.twice && ui.nodes [ at ].hovered )
				shown = made.output_flawed [ i ];

			continue;

		}

		gui::label ( ui, lines [ i ].get ( ), gui::tone::TEXT, i );

		stock::text file;
		int32_t number = 0;

		ui.nodes [ at ].cut_end = true;
		gui::tip ( ui, at, lines [ i ].get ( ) );
		ui.nodes [ at ].inset = made.look.space_small;

		if ( started && ui.pointer.twice && ui.nodes [ at ].hovered && views_output_place ( lines [ i ], file, number ) )
			opening = action_line ( "code_edit" ).text ( "file", file ).number ( "line", number ).take ( );

	}

	gui::end ( ui );
	gui::end ( ui );

	if ( !opening.empty ( ) )
		shell_act ( made, opening.get ( ) );

	if ( shown.empty ( ) || !made.at || !made.at->game )
		return;

	stock::text path = stock::path_join ( browsing_root ( *made.at->game ), shown );

	made.content.folder = stock::path_parent ( path );
	views_content_pick ( made, path, listing_kind_of ( path, false ) );
	shell_show ( made, dock_view::CONTENT );

}

const stock::list < stock::text >& workshop::views_output_lines ( const shell& made ) {

	switch ( made.output_source ) {

		case OUTPUT_SOURCE_BUILD:
			return made.output_build;

		case OUTPUT_SOURCE_IMPORTS:
			return made.output_imports;

		case OUTPUT_SOURCE_CHECKS:
			return made.output_checks;

		default:
			return made.log;

	}

}

stock::text workshop::views_output_counts ( const shell& made ) {

	stock::writer out;

	if ( made.output_source == OUTPUT_SOURCE_IMPORTS )
		out.number ( made.output_counts [ 3 ] ).add ( " failed, " ).number ( made.output_counts [ 0 ] ).add ( " made, " ).number ( made.output_counts [ 1 ] ).add ( " from the cache, " ).number ( made.output_counts [ 2 ] ).add ( " shared" );
	else if ( made.output_source == OUTPUT_SOURCE_CHECKS && made.checks.busy )
		out.add ( "Checking..." );
	else if ( made.output_source == OUTPUT_SOURCE_CHECKS && !made.output_checks.empty ( ) )
		out.number ( made.output_checks.count ( ) ).add ( " found" );

	return out.take ( );

}

const char* workshop::views_output_empty ( const shell& made ) {

	switch ( made.output_source ) {

		case OUTPUT_SOURCE_BUILD:
			return "No builds yet";

		case OUTPUT_SOURCE_IMPORTS:
			return "Nothing with import settings has been loaded yet";

		case OUTPUT_SOURCE_CHECKS:
			return made.checks.busy ? "Looking through the files" : made.checks.done ? "Nothing is wrong" : "The files have not been checked yet";

		default:
			return "Nothing has happened yet";

	}

}

void workshop::views_output_imports ( shell& made ) {

	stock::list < content::noted_file > fresh;
	int64_t count = content::noting_since ( made.output_noted, fresh );

	if ( count < made.output_noted ) {

		made.output_imports.clear ( );
		made.output_files.clear ( );
		made.output_notes.clear ( );
		content::noting_since ( 0, fresh );

		for ( int32_t& one : made.output_counts )
			one = 0;

	}

	made.output_noted = count;

	for ( const content::noted_file& one : fresh ) {

		stock::text shown = made.at && made.at->game ? querying_relative ( browsing_root ( *made.at->game ), one.path ) : one.path;

		made.output_counts [ static_cast < int32_t > ( one.how ) ]++;

		if ( made.output_imports.count ( ) >= SHELL_OUTPUT_MOST ) {

			made.output_imports.remove ( 0 );
			made.output_files.remove ( 0 );
			made.output_notes.remove ( 0 );

		}

		made.output_imports.push ( content::noting_line ( one, shown ) );
		made.output_files.push ( shown );
		made.output_notes.push ( one );

	}

}

void workshop::views_output_import ( shell& made, int32_t index, bool wide ) {

	gui::context& ui = made.ui;
	const content::noted_file& one = made.output_notes [ index ];
	bool failed = one.how == content::noted_how::FAILED;
	bool fresh = one.how == content::noted_how::MADE;
	gui::tone tone = failed ? gui::tone::DANGER : fresh ? gui::tone::ACCENT : gui::tone::TEXT_DIM;
	gui::glyph shape = failed ? gui::glyph::WARNING : fresh ? gui::glyph::CHECK : one.how == content::noted_how::SHARED ? gui::glyph::LINK : gui::glyph::SAVE;
	stock::writer took;
	stock::writer sizes;
	stock::writer state;
	int32_t row = gui::row ( ui, "import", made.look.space, made.look.space_small, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::tip ( ui, row, made.output_imports [ index ].get ( ) );
	gui::icon ( ui, "kind", views_content_glyph ( listing_kind_of ( made.output_files [ index ], false ) ), ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t called = gui::label ( ui, made.output_files [ index ].get ( ), gui::tone::TEXT );

	gui::grow ( ui, called, 1.0f );
	ui.nodes [ called ].want_width = 1.0f;
	ui.nodes [ called ].cut_end = true;

	if ( !one.words.empty ( ) ) {

		int32_t words = gui::label ( ui, one.words.get ( ), failed ? gui::tone::DANGER : gui::tone::TEXT_DIM );

		gui::grow ( ui, words, 1.0f );
		ui.nodes [ words ].want_width = 1.0f;
		ui.nodes [ words ].cut_end = true;

	}

	state.add ( content::noting_name ( one.how ) );
	took.fixed ( static_cast < double > ( one.took ) / 1.0e6, 1 ).add ( " ms" );
	sizes.bytes ( one.from );

	if ( !failed && one.to > 0 )
		sizes.add ( " to " ).bytes ( one.to );

	gui::icon ( ui, "state", shape, ICON_SIZE, tone );
	gui::size ( ui, gui::label ( ui, state.get ( ), tone ), OUTPUT_STATE_WIDTH, 0.0f );
	gui::size ( ui, gui::label ( ui, took.get ( ), gui::tone::TEXT_DIM ), OUTPUT_TIME_WIDTH, 0.0f );

	if ( wide )
		gui::size ( ui, gui::label ( ui, sizes.get ( ), gui::tone::TEXT_DIM ), OUTPUT_SIZE_WIDTH, 0.0f );

	gui::end ( ui );

}

void workshop::views_output_check ( shell& made, int32_t index, bool wide ) {

	gui::context& ui = made.ui;
	const content::check_finding& one = made.output_found [ index ];
	int32_t row = gui::row ( ui, "check", made.look.space, made.look.space_small, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::tip ( ui, row, made.output_checks [ index ].get ( ) );
	gui::icon ( ui, "state", gui::glyph::WARNING, ICON_SIZE, gui::tone::WARNING );
	gui::icon ( ui, "kind", views_content_glyph ( listing_kind_of ( made.output_flawed [ index ], false ) ), ICON_SIZE, gui::tone::TEXT_DIM );

	int32_t called = gui::label ( ui, made.output_flawed [ index ].get ( ), gui::tone::TEXT );

	gui::size ( ui, called, wide ? OUTPUT_FILE_WIDTH : 1.0f, 0.0f );
	gui::grow ( ui, called, wide ? 0.0f : 1.0f );
	ui.nodes [ called ].cut_end = true;

	int32_t words = gui::label ( ui, content::checking_words ( one ).get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, wide ? 1.0f : 2.0f );
	ui.nodes [ words ].want_width = 1.0f;
	ui.nodes [ words ].cut_end = true;

	if ( wide )
		gui::size ( ui, gui::label ( ui, content::checking_facts [ static_cast < int32_t > ( one.rule ) ].title, gui::tone::TEXT_DIM ), OUTPUT_CHECK_WIDTH, 0.0f );

	gui::end ( ui );

}

void workshop::views_output_clear ( shell& made ) {

	if ( made.output_source == OUTPUT_SOURCE_BUILD )
		made.output_build.clear ( );
	else if ( made.output_source == OUTPUT_SOURCE_LATHE )
		made.log.clear ( );

	if ( made.output_source == OUTPUT_SOURCE_CHECKS ) {

		made.output_checks.clear ( );
		made.output_flawed.clear ( );
		made.output_found.clear ( );
		made.checks.done = false;

	}

	if ( made.output_source == OUTPUT_SOURCE_IMPORTS ) {

		made.output_imports.clear ( );
		made.output_files.clear ( );
		made.output_notes.clear ( );

		for ( int32_t& one : made.output_counts )
			one = 0;

	}

	made.log_seen = 0;
	made.output_seen = -1;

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