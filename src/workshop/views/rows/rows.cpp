#include "workshop/views/rows/rows.h"
#include "workshop/browsing/browsing.h"
#include "workshop/naming/naming.h"
#include "workshop/querying/querying.h"
#include "workshop/views/curve/curve.h"
#include "workshop/views/picker/picker.h"
#include "workshop/views/space/space.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "play/enrolling/enrolling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_rows ( shell& made, int32_t bar ) {

	gui::context& ui = made.ui;
	rows_sheet& sheet = made.table_file;
	const world::type_record* type = views_rows_type ( made );
	stock::text wanted;

	views_rows_bar ( made, bar, type, wanted );

	if ( !sheet.problem.empty ( ) ) {

		gui::keep_start ( ui, gui::label ( ui, sheet.problem.get ( ), gui::tone::DANGER ) );

	} else {

		gui::grow ( ui, gui::row ( ui, "rows sides", made.look.space ), 1.0f );

		int32_t across = gui::scroller_across ( ui, "rows across" );
		const gui::node* before = gui::nodes_before ( ui, ui.nodes [ across ].id );
		float gap = made.look.space;
		float columns = static_cast < float > ( stock::max ( 1, sheet.file.columns.count ( ) ) );
		float taken = ROWS_KEY_WIDTH + ROWS_ADD_WIDTH + gap * ( columns + 1.0f ) + made.look.space;
		float cell = stock::clamp ( stock::floor ( ( ( before ? before->width : 0.0f ) - taken ) / columns ), ROWS_CELL_LEAST, ROWS_CELL_MOST );

		gui::grow ( ui, across, 1.0f );

		int32_t body = gui::column ( ui, "rows body" );

		gui::size ( ui, body, taken + cell * columns, 0.0f );
		views_rows_header ( made, type, cell, wanted );
		views_rows_lines ( made, type, cell, wanted );
		gui::end ( ui );
		gui::end ( ui );
		views_rows_bend ( made, type, wanted );
		gui::end ( ui );

	}

	if ( !wanted.empty ( ) )
		shell_act ( made, wanted.get ( ) );

}

void workshop::views_rows_bar ( shell& made, int32_t bar, const world::type_record* type, stock::text& wanted ) {

	gui::context& ui = made.ui;
	rows_sheet& sheet = made.table_file;
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ bar ].id );
	bool narrow = before && before->width < ROWS_BAR_WIDE;
	stock::text typed;
	stock::writer said;

	if ( sheet.problem.empty ( ) ) {

		if ( views_space_tool_button ( made, "Add row", "table_row_add", gui::glyph::ADD, false ) )
			wanted = views_rows_target ( made, "table_row_add" ).text ( "key", views_rows_free ( made, stock::text ( ROWS_NEW ) ) ).take ( );

		int32_t find = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "rows find", sheet.find.get ( ), typed ) ) )
			sheet.find = typed;

		sheet.sought = ui.nodes [ find ].focused ? ui.editing : sheet.find;
		gui::field_hint ( ui, find, "Search" );
		gui::with_icon ( ui, find, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
		gui::size ( ui, find, narrow ? 0.0f : ROWS_FIND_WIDTH, made.look.control_height );
		ui.nodes [ find ].grow = narrow ? 1.0f : 0.0f;

		if ( narrow ) {

			gui::end ( ui );

			return;

		}

		said.number ( sheet.file.rows.count ( ) ).add ( sheet.file.rows.count ( ) == 1 ? " row" : " rows" );

		if ( type )
			said.add ( " of " ).add ( naming_label ( type->name.get ( ) ) );

	}

	int32_t words = gui::label ( ui, said.get ( ), gui::tone::TEXT_DIM );

	ui.nodes [ words ].cut_end = true;
	gui::grow ( ui, words, 1.0f );
	gui::end ( ui );

}

void workshop::views_rows_header ( shell& made, const world::type_record* type, float cell, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const content::grid& file = made.table_file.file;
	int32_t header = gui::row ( ui, "rows header", made.look.space );
	stock::text typed;

	gui::align ( ui, header, gui::node_align::CENTER );
	ui.nodes [ header ].fill = gui::tone::RAISED;
	ui.nodes [ header ].ruled = true;
	ui.nodes [ header ].want_height = made.look.control_height;

	for ( int32_t i = 0; i < file.columns.count ( ); i++ ) {

		play::enroll_column found;
		const world::world* shown = shell_world ( made );
		bool known = i == 0 || !type || !shown || play::enrolling_column ( shown->types, *type, file.columns [ i ], 0, 0, found );
		int32_t name = gui::label ( ui, file.columns [ i ].get ( ), known ? gui::tone::TEXT_DIM : gui::tone::WARNING, i );

		gui::size ( ui, name, i == 0 ? ROWS_KEY_WIDTH : cell, 0.0f );
		ui.nodes [ name ].cut_end = true;
		ui.nodes [ name ].inset = made.look.space;
		gui::with_icon ( ui, name, views_rows_glyph ( file, i, i > 0 && views_rows_curved ( made, type, file.columns [ i ] ) ), known ? gui::tone::TEXT_DIM : gui::tone::WARNING );

		if ( !known )
			gui::tip ( ui, name, stock::writer ( ).add ( type->name ).add ( " has no field named " ).add ( file.columns [ i ] ).add ( ", so the game does not read this column" ).take ( ).get ( ) );

	}

	int32_t field = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "rows column", "", typed ) ) && !typed.empty ( ) )
		wanted = views_rows_target ( made, "table_column_add" ).text ( "column", typed ).take ( );

	gui::field_hint ( ui, field, "Add a column" );
	gui::size ( ui, field, ROWS_ADD_WIDTH, made.look.control_height );
	gui::with_icon ( ui, field, gui::glyph::ADD, gui::tone::TEXT_DIM );
	gui::flat ( ui, field );
	ui.nodes [ field ].grow = 0.0f;
	gui::end ( ui );

}

gui::glyph workshop::views_rows_glyph ( const content::grid& file, int32_t column, bool curved ) {

	double number = 0.0;

	if ( column == 0 )
		return gui::glyph::PIN;

	if ( curved )
		return gui::glyph::CURVE;

	for ( const content::grid_row& row : file.rows ) {

		const stock::text& words = row.cells [ column ].words;

		if ( words.empty ( ) )
			continue;

		if ( words == "true" || words == "false" )
			return gui::glyph::CHECK;

		return gui::number_read ( words, number ) ? gui::glyph::RULER : gui::glyph::LETTERS;

	}

	return gui::glyph::LETTERS;

}

void workshop::views_rows_lines ( shell& made, const world::type_record* type, float cell, stock::text& wanted ) {

	gui::context& ui = made.ui;
	const rows_sheet& sheet = made.table_file;
	stock::list < int32_t > fits;
	stock::list < bool > curved;
	int32_t list = gui::scroller ( ui, "rows lines" );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ list ].id );
	float step = made.look.control_height + made.look.space_small;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t i = 0; i < sheet.file.columns.count ( ); i++ )
		curved.push ( i > 0 && views_rows_curved ( made, type, sheet.file.columns [ i ] ) );

	for ( int32_t r = 0; r < sheet.file.rows.count ( ); r++ ) {

		bool fit = sheet.sought.empty ( );

		for ( int32_t i = 0; !fit && i < sheet.file.columns.count ( ); i++ )
			fit = stock::contains_folded ( sheet.file.rows [ r ].cells [ i ].words.get ( ), sheet.sought.get ( ) );

		if ( fit )
			fits.push ( r );

	}

	int32_t first = before ? stock::clamp ( static_cast < int32_t > ( before->scroll / step ) - ROWS_AHEAD, 0, fits.count ( ) ) : 0;
	int32_t last = stock::min ( fits.count ( ), first + static_cast < int32_t > ( ( before ? before->height : 0.0f ) / step ) + ROWS_AHEAD * 2 + 1 );

	if ( first > 0 )
		views_rows_gap ( made, "rows above", static_cast < float > ( first ) * step );

	for ( int32_t i = first; i < last; i++ )
		views_rows_line ( made, fits [ i ], curved, cell, wanted );

	if ( last < fits.count ( ) )
		views_rows_gap ( made, "rows below", static_cast < float > ( fits.count ( ) - last ) * step );

	if ( fits.empty ( ) )
		gui::label ( ui, sheet.sought.empty ( ) ? "The table has no rows yet" : "Nothing matches", gui::tone::TEXT_DIM );

	gui::end ( ui );

}

void workshop::views_rows_line ( shell& made, int32_t row, const stock::list < bool >& curved, float cell, stock::text& wanted ) {

	gui::context& ui = made.ui;
	rows_sheet& sheet = made.table_file;
	const content::grid& file = sheet.file;
	const content::grid_row& shown = file.rows [ row ];
	const stock::text& key = shown.cells [ 0 ].words;
	int32_t line = gui::row ( ui, "rows line", made.look.space, 0.0f, row );

	gui::align ( ui, line, gui::node_align::CENTER );
	gui::size ( ui, line, 0.0f, made.look.control_height + made.look.space_small );
	ui.nodes [ line ].ruled = true;

	for ( int32_t i = 0; i < file.columns.count ( ); i++ ) {

		const content::grid_cell& one = shown.cells [ i ];
		int32_t at = ui.nodes.count ( );
		stock::text typed;
		bool changed = false;

		if ( one.kind == content::grid_kind::TRUTH || ( i > 0 && ( one.words == "true" || one.words == "false" ) ) ) {

			gui::align ( ui, gui::row ( ui, "rows truth", 0.0f, 0.0f, i ), gui::node_align::CENTER );
			gui::size ( ui, gui::space ( ui, "rows truth lead", 0.0f ), made.look.space_small, 0.0f );
			changed = gui::check ( ui, "rows check", one.words == "true", i );
			typed = stock::text ( one.words == "true" ? "false" : "true" );
			gui::end ( ui );

		} else if ( curved [ i ] ) {

			bool open = sheet.bent_key == key && sheet.bent_column == file.columns [ i ];

			if ( views_rows_curve ( made, one.words, open, i ) ) {

				sheet.bent_key = open ? stock::text ( ) : key;
				sheet.bent_column = open ? stock::text ( ) : file.columns [ i ];
				sheet.bending = false;
				made.bending.selected = -1;

			}

		} else {

			changed = gui::field_kept ( gui::text_field ( ui, "rows cell", one.words.get ( ), typed, i ) ) && !( typed == one.words );
			gui::flat ( ui, at );

		}

		gui::size ( ui, at, i == 0 ? ROWS_KEY_WIDTH : cell, made.look.control_height );
		ui.nodes [ at ].grow = 0.0f;

		if ( changed )
			wanted = views_rows_target ( made, "table_set" ).text ( "key", key ).text ( "column", file.columns [ i ] ).text ( "value", typed ).take ( );

	}

	if ( views_space_tool_button ( made, "Remove row", "table_row_remove", gui::glyph::REMOVE, false ) )
		wanted = views_rows_target ( made, "table_row_remove" ).text ( "key", key ).take ( );

	gui::end ( ui );

}

bool workshop::views_rows_curved ( const shell& made, const world::type_record* type, const stock::text& column ) {

	const world::world* shown = shell_world ( made );
	play::enroll_column found;

	return type && shown && play::enrolling_column ( shown->types, *type, column, 0, 0, found ) && found.curve;

}

bool workshop::views_rows_curve ( shell& made, const stock::text& words, bool open, int32_t index ) {

	gui::context& ui = made.ui;
	world::curve shown;
	stock::text why;
	bool fine = world::curve_scan ( words, shown, why );
	int32_t box = gui::row ( ui, "rows curve", 0.0f, 0.0f, index );

	gui::align ( ui, box, gui::node_align::CENTER );

	int32_t graph = views_curve_small ( made, shown, open );

	ui.nodes [ graph ].want_height = made.look.control_height;
	gui::tip ( ui, graph, fine ? ( words.empty ( ) ? "No curve yet; click to draw one" : words.get ( ) ) : why.get ( ) );

	bool pressed = gui::nodes_press ( ui, graph );

	gui::end ( ui );

	return pressed;

}

void workshop::views_rows_bend ( shell& made, const world::type_record* type, stock::text& wanted ) {

	gui::context& ui = made.ui;
	rows_sheet& sheet = made.table_file;
	int32_t row = content::grids_row ( sheet.file, sheet.bent_key );
	int32_t column = sheet.file.columns.find ( sheet.bent_column );

	if ( sheet.bent_key.empty ( ) || row < 0 || column < 1 || !views_rows_curved ( made, type, sheet.bent_column ) )
		return;

	const stock::text words = sheet.file.rows [ row ].cells [ column ].words;
	world::curve edited = sheet.bent;
	stock::text typed;
	stock::text why;

	if ( !sheet.bending && !world::curve_scan ( words, edited, why ) )
		edited = world::curve ( );

	stock::text key = stock::writer ( ).add ( sheet.bent_key ).letter ( ' ' ).add ( sheet.bent_column ).take ( );
	int32_t side = gui::column ( ui, "rows bend", made.look.space_small );

	gui::size ( ui, side, ROWS_BEND_WIDTH, 0.0f );

	int32_t head = gui::row ( ui, "rows bend head", made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );

	int32_t name = gui::label ( ui, stock::writer ( ).add ( sheet.bent_key ).add ( ", " ).add ( sheet.bent_column ).get ( ) );

	ui.nodes [ name ].cut_end = true;
	gui::grow ( ui, name, 1.0f );

	bool closing = views_space_tool_button ( made, "Close curve", "", gui::glyph::CLOSE, false );

	gui::end ( ui );

	int32_t field = ui.nodes.count ( );
	bool kept = gui::field_kept ( gui::text_field ( ui, "rows bend words", words.get ( ), typed ) ) && !( typed == words );

	gui::field_hint ( ui, field, "0:1 0.5:0.8 1:0" );
	gui::size ( ui, field, 0.0f, made.look.control_height );
	ui.nodes [ field ].grow = 0.0f;

	int32_t numbers = ui.nodes.count ( );
	int32_t set = views_curve_key ( made, key.get ( ), edited, false );

	if ( ui.nodes.count ( ) == numbers )
		ui.nodes [ gui::label ( ui, "Click the graph to add a key, or a key to change it", gui::tone::TEXT_DIM ) ].cut_end = true;

	gui::size ( ui, numbers, 0.0f, made.look.control_height );

	int32_t moved = views_curve_graph ( made, key.get ( ), edited );

	gui::end ( ui );

	int32_t done = moved != PICKER_NONE ? moved : set;

	if ( done == PICKER_DONE )
		made.bending.selected = world::curve_sort ( edited, made.bending.selected );

	sheet.bent = edited;
	sheet.bending = done == PICKER_DRAGGING;

	if ( kept )
		wanted = views_rows_target ( made, "table_set" ).text ( "key", sheet.bent_key ).text ( "column", sheet.bent_column ).text ( "value", typed ).take ( );
	else if ( done == PICKER_DONE )
		wanted = views_rows_target ( made, "table_set" ).text ( "key", sheet.bent_key ).text ( "column", sheet.bent_column ).text ( "value", world::curve_words ( edited ) ).take ( );

	if ( closing )
		sheet.bent_key = stock::text ( );

}

void workshop::views_rows_gap ( shell& made, const char* key, float height ) {

	int32_t at = gui::column ( made.ui, key );

	gui::size ( made.ui, at, 0.0f, height );
	gui::end ( made.ui );

}

const world::type_record* workshop::views_rows_type ( const shell& made ) {

	const world::world* shown = shell_world ( made );

	if ( !shown || !made.at || !made.at->game )
		return nullptr;

	stock::text relative = querying_relative ( browsing_root ( *made.at->game ), made.table_file.path );

	for ( const world::type_record& one : shown->types.types )
		if ( one.role == world::type_role::ROW && one.roster == relative )
			return &one;

	return nullptr;

}

void workshop::views_rows_types ( const shell& made, stock::list < stock::text >& paths ) {

	const world::world* shown = shell_world ( made );

	if ( !shown || !made.at || !made.at->game )
		return;

	stock::text root = browsing_root ( *made.at->game );

	for ( const world::type_record& one : shown->types.types )
		if ( one.role == world::type_role::ROW && paths.find ( one.roster ) < 0 )
			paths.push ( one.roster );

	if ( made.table_file.path.empty ( ) )
		return;

	stock::text open = querying_relative ( root, made.table_file.path );

	if ( paths.find ( open ) < 0 )
		paths.push ( open );

}

workshop::action_line workshop::views_rows_target ( const shell& made, const char* action ) {

	return action_line ( action ).text ( "path", made.table_file.path );

}

stock::text workshop::views_rows_free ( const shell& made, const stock::text& like ) {

	stock::text name = like;

	for ( int32_t i = 2; content::grids_row ( made.table_file.file, name ) >= 0; i++ )
		name = stock::writer ( ).add ( like ).letter ( ' ' ).number ( i ).take ( );

	return name;

}