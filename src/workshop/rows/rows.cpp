#include "workshop/rows/rows.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::rows_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "A .csv, .tsv, .json or .xml file, named from the game's folder", .required = true };
	const argument_row key = { .name = "key", .tip = "The row, by what its first column holds", .required = true };
	const argument_row column = { .name = "column", .tip = "The column's name; a dot reaches a value inside another, such as offset.x", .required = true };

	const action_row rows [ ] = {

		{
			.name = "table_create",
			.title = "New table",
			.description = "Makes a table file for rows of data that code reads through lathe::rows.",
			.keywords = "data table csv tsv json xml sheet new",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_create,
			.arguments = {
				path,
				{ .name = "columns", .tip = "The columns' names with commas between them; the first one names the rows", .fallback = "name,value" }
			}
		},

		{
			.name = "table_open",
			.title = "Open table",
			.description = "Shows a table file in the Table view, to change it there.",
			.keywords = "data table csv tsv json xml sheet edit",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = rows_open,
			.arguments = { path }
		},

		{
			.name = "table_read",
			.title = "Read table",
			.description = "Gives the rows of a table file, one per line with tabs between the values; the first line names the columns.",
			.keywords = "data table csv tsv json xml sheet rows list",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_list,
			.arguments = { path }
		},

		{
			.name = "table_set",
			.title = "Set a value in a table",
			.description = "Changes one value of a table file. A running game reads the change at once.",
			.keywords = "data table csv tsv json xml sheet cell value edit",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_set,
			.arguments = {
				path,
				key,
				column,
				{ .name = "value", .tip = "What to put there; empty leaves the field at what the code gives it", .fallback = "" }
			}
		},

		{
			.name = "table_row_add",
			.title = "Add a row to a table",
			.description = "Adds a row to a table file, at the end or after another row, empty or as a copy of a row.",
			.keywords = "data table csv tsv json xml sheet row add copy duplicate",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_add,
			.arguments = {
				path,
				key,
				{ .name = "after", .tip = "The row to put it after; empty puts it at the end", .fallback = "" },
				{ .name = "like", .tip = "The row to copy the values of", .fallback = "" }
			}
		},

		{
			.name = "table_row_remove",
			.title = "Remove a row from a table",
			.description = "Takes a row out of a table file.",
			.keywords = "data table csv tsv json xml sheet row delete",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_remove,
			.arguments = { path, key }
		},

		{
			.name = "table_column_add",
			.title = "Add a column to a table",
			.description = "Adds an empty column to the end of a table file.",
			.keywords = "data table csv tsv json xml sheet column field add",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_column_add,
			.arguments = { path, column }
		},

		{
			.name = "table_column_remove",
			.title = "Remove a column from a table",
			.description = "Takes a column and its values out of a table file. The first column stays, since it names the rows.",
			.keywords = "data table csv tsv json xml sheet column field delete",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = rows_column_remove,
			.arguments = { path, column }
		}

	};

	actions_rows ( registry, rows );

}

void workshop::rows_look ( rows_sheet& sheet ) {

	os::file_facts facts;
	bool found = !sheet.path.empty ( ) && os::file_look ( sheet.path, facts ) == os::file_error::NONE;
	int64_t stamp = found ? facts.modified : -1;
	int64_t size = found ? facts.size : -1;

	if ( sheet.path == sheet.seen && stamp == sheet.stamp && size == sheet.size )
		return;

	if ( !( sheet.path == sheet.seen ) )
		sheet.find = stock::text ( );

	sheet.seen = sheet.path;
	sheet.stamp = stamp;
	sheet.size = size;
	sheet.problem = stock::text ( );
	sheet.file = content::grid ( );

	if ( !sheet.path.empty ( ) )
		rows_read ( sheet.path, sheet.file, sheet.problem );

}

bool workshop::rows_place ( const action_context& at, const action_values& given, stock::text& out, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::text named ( given.get ( "path" ) );

	out = stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( root, named ) );

	if ( !stock::path_holds ( root, out ) )
		why = stock::writer ( ).add ( named ).add ( " is outside the game's folder" ).take ( );
	else if ( content::grids_format ( out ) == content::grid_format::NONE )
		why = stock::writer ( ).add ( stock::path_name ( named ) ).add ( " is no table; a table is a .csv, .tsv, .json or .xml file" ).take ( );

	return why.empty ( );

}

bool workshop::rows_read ( const stock::text& path, content::grid& out, stock::text& why ) {

	stock::text words;

	if ( !revising_load ( path, words ) )
		why = stock::text ( "it cannot be read" );
	else if ( content::grids_read ( path, reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ), out, why ) )
		return true;

	why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ", " ).add ( why ).take ( );

	return false;

}

bool workshop::rows_open_to_change ( const action_context& at, const action_values& given, stock::text& path, content::grid& out, stock::text& why ) {

	stock::text words;

	if ( !rows_place ( at, given, path, why ) || !rows_read ( path, out, why ) || !revising_load ( path, words ) )
		return false;

	if ( content::grids_rewrites ( out.format, words.get ( ), words.size ( ), why ) )
		return true;

	why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ", " ).add ( why ).take ( );

	return false;

}

bool workshop::rows_store ( action_context& at, const stock::text& path, const content::grid& made, const char* title, stock::text& why ) {

	stock::writer out;

	if ( !content::grids_check ( made, why ) )
		return false;

	content::grids_write ( made, out );

	return revising_store ( at, path, out.take ( ), title, why );

}

content::grid_kind workshop::rows_kind ( const content::grid& of, int32_t column, const stock::text& words ) {

	double number = 0.0;
	bool numbered = stock::scan_real ( words.get ( ), words.size ( ), number ).used == words.size ( );
	content::grid_kind kind = content::grid_kind::TEXT;

	if ( words.empty ( ) )
		return content::grid_kind::NOTHING;

	if ( of.format != content::grid_format::JSON || column == 0 )
		return kind;

	for ( const content::grid_row& row : of.rows )
		if ( row.cells [ column ].kind == content::grid_kind::TEXT && !row.cells [ column ].words.empty ( ) )
			return kind;

	if ( words == "true" || words == "false" )
		kind = content::grid_kind::TRUTH;
	else if ( numbered )
		kind = content::grid_kind::NUMBER;

	return kind;

}

bool workshop::rows_named ( const content::grid& of, const stock::text& column, stock::text& why ) {

	bool fine = !column.empty ( ) && column.size ( ) <= ROWS_NAME_MOST && of.columns.count ( ) < GRIDS_COLUMNS_MOST;

	for ( int32_t i = 0; fine && i < content::grids_segments ( column ); i++ ) {

		stock::text segment = content::grids_segment ( column, i );
		bool counted = content::grids_counted ( segment );
		int32_t place = 0;

		fine = !segment.empty ( ) && ( !counted || of.format != content::grid_format::JSON || ( i > 0 && stock::scan_number ( segment.get ( ), segment.size ( ), place ).fine && place < GRIDS_COLUMNS_MOST ) );

		for ( int32_t l = 0; fine && l < segment.size ( ); l++ ) {

			char letter = segment [ l ];
			bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || letter == '_' || static_cast < uint8_t > ( letter ) >= 0x80;
			bool inner = l > 0 && ( ( letter >= '0' && letter <= '9' ) || letter == '-' );

			fine = static_cast < uint8_t > ( letter ) >= 0x20 && ( of.format != content::grid_format::XML || plain || inner );

		}

	}

	if ( !fine )
		why = stock::writer ( ).add ( "a column cannot be named \"" ).add ( column ).add ( "\"" ).take ( );

	return fine;

}

bool workshop::rows_create ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text columns ( given.get ( "columns" ) );
	content::grid made;

	if ( !rows_place ( at, given, path, out.message ) )
		return false;

	if ( os::file_exists ( path ) ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " is there already" ).take ( );

		return false;

	}

	made.format = content::grids_format ( path );

	for ( int32_t from = 0; from <= columns.size ( ); ) {

		int32_t end = columns.find ( ",", from );
		int32_t next = end < 0 ? columns.size ( ) : end;
		stock::text name = columns.part ( from, next - from );

		if ( !rows_named ( made, name, out.message ) )
			return false;

		made.columns.push ( name );
		from = next + 1;

	}

	content::grid_row first;

	for ( int32_t i = 0; i < made.columns.count ( ); i++ ) {

		first.cells.emplace ( );
		first.cells [ i ].kind = content::grid_kind::TEXT;

	}

	first.line = 1;
	first.cells [ 0 ].words = stock::text ( "first" );
	made.rows.push ( stock::move ( first ) );

	if ( !os::folder_ready ( stock::path_parent ( path ) ) ) {

		out.message = stock::writer ( ).add ( "cannot make the folder " ).add ( stock::path_parent ( path ) ).take ( );

		return false;

	}

	if ( !rows_store ( at, path, made, "New table", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "made " ).add ( querying_relative ( browsing_root ( *at.game ), path ) ).take ( );

	if ( !at.rows || !at.layout )
		return true;

	at.rows->path = path;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TABLE ) );

	return true;

}

bool workshop::rows_open ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;

	if ( !rows_place ( at, given, path, out.message ) )
		return false;

	if ( !os::file_exists ( path ) ) {

		out.message = stock::writer ( ).add ( "there is no file " ).add ( given.get ( "path" ) ).take ( );

		return false;

	}

	if ( !at.rows || !at.layout )
		return false;

	at.rows->path = path;
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TABLE ) );
	out.message = stock::writer ( ).add ( "opened " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::rows_list ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	content::grid read;
	stock::writer lines;

	if ( !rows_place ( at, given, path, out.message ) || !rows_read ( path, read, out.message ) )
		return false;

	content::grids_write_lines ( read, '\t', lines );
	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( read.rows.count ( ) ).add ( read.rows.count ( ) == 1 ? " row, " : " rows, " ).number ( read.columns.count ( ) ).add ( read.columns.count ( ) == 1 ? " column" : " columns" ).take ( );

	return true;

}

bool workshop::rows_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text key ( given.get ( "key" ) );
	stock::text column ( given.get ( "column" ) );
	stock::text value ( given.get ( "value" ) );
	content::grid read;

	if ( !rows_open_to_change ( at, given, path, read, out.message ) )
		return false;

	int32_t r = content::grids_row ( read, key );
	int32_t c = content::grids_column ( read, column );

	if ( r < 0 || c < 0 ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( r < 0 ? " has no row " : " has no column " ).add ( r < 0 ? key : column ).take ( );

		return false;

	}

	content::grid_cell& cell = read.rows [ r ].cells [ c ];

	cell.words = stock::text ( );
	cell.kind = content::grid_kind::NOTHING;
	cell.kind = rows_kind ( read, c, value );
	cell.words = value;

	if ( !rows_store ( at, path, read, "Change a table", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "set " ).add ( column ).add ( " of " ).add ( key ).add ( value.empty ( ) ? " to nothing" : " to " ).add ( value ).take ( );

	return true;

}

bool workshop::rows_add ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text key ( given.get ( "key" ) );
	stock::text after ( given.get ( "after" ) );
	stock::text like ( given.get ( "like" ) );
	content::grid read;

	if ( !rows_open_to_change ( at, given, path, read, out.message ) )
		return false;

	int32_t place = after.empty ( ) ? read.rows.count ( ) - 1 : content::grids_row ( read, after );
	int32_t copied = like.empty ( ) ? -1 : content::grids_row ( read, like );

	if ( ( !after.empty ( ) && place < 0 ) || ( !like.empty ( ) && copied < 0 ) || read.columns.empty ( ) ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( read.columns.empty ( ) ? " has no columns yet" : " has no row " ).add ( read.columns.empty ( ) ? stock::text ( ) : place < 0 ? after : like ).take ( );

		return false;

	}

	content::grid_row made;

	if ( copied >= 0 )
		made = read.rows [ copied ];

	while ( made.cells.count ( ) < read.columns.count ( ) )
		made.cells.emplace ( );

	made.line = read.rows.empty ( ) ? 1 : read.rows.back ( ).line + 1;
	made.cells [ 0 ].words = key;
	made.cells [ 0 ].kind = content::grid_kind::TEXT;
	read.rows.push ( stock::move ( made ) );

	for ( int32_t i = read.rows.count ( ) - 1; i > place + 1; i-- )
		stock::swap ( read.rows [ i ], read.rows [ i - 1 ] );

	if ( !rows_store ( at, path, read, "Add a row", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "added " ).add ( key ).add ( " to " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::rows_remove ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text key ( given.get ( "key" ) );
	content::grid read;

	if ( !rows_open_to_change ( at, given, path, read, out.message ) )
		return false;

	int32_t place = content::grids_row ( read, key );

	if ( place < 0 ) {

		out.message = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " has no row " ).add ( key ).take ( );

		return false;

	}

	read.rows.remove ( place );

	if ( !rows_store ( at, path, read, "Remove a row", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "removed " ).add ( key ).add ( " from " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::rows_column_add ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text column ( given.get ( "column" ) );
	content::grid read;

	if ( !rows_open_to_change ( at, given, path, read, out.message ) || !rows_named ( read, column, out.message ) )
		return false;

	bool sparse = read.format == content::grid_format::JSON || read.format == content::grid_format::XML;

	if ( sparse && read.rows.empty ( ) ) {

		out.message = stock::text ( "a .json or .xml table keeps its columns in its rows; add a row first" );

		return false;

	}

	read.columns.push ( column );

	for ( content::grid_row& row : read.rows )
		row.cells.emplace ( );

	if ( sparse )
		read.rows [ 0 ].cells.back ( ).kind = content::grid_kind::TEXT;

	if ( !rows_store ( at, path, read, "Add a column", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "added the column " ).add ( column ).add ( " to " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}

bool workshop::rows_column_remove ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text column ( given.get ( "column" ) );
	content::grid read;

	if ( !rows_open_to_change ( at, given, path, read, out.message ) )
		return false;

	int32_t place = content::grids_column ( read, column );

	if ( place <= 0 ) {

		out.message = place == 0 ? stock::text ( "the first column names the rows, so it stays" ) : stock::writer ( ).add ( stock::path_name ( path ) ).add ( " has no column " ).add ( column ).take ( );

		return false;

	}

	read.columns.remove ( place );

	for ( content::grid_row& row : read.rows )
		row.cells.remove ( place );

	if ( !rows_store ( at, path, read, "Remove a column", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "removed the column " ).add ( column ).add ( " from " ).add ( stock::path_name ( path ) ).take ( );

	return true;

}