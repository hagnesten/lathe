#include "content/grids/grids.h"
#include "stock/essentials/basics/basics.h"
#include "stock/formats/csv/csv.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"

content::grid_format content::grids_format ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	if ( stock::equal_folded ( ending.get ( ), "csv" ) )
		return grid_format::COMMAS;

	if ( stock::equal_folded ( ending.get ( ), "tsv" ) )
		return grid_format::TABS;

	if ( stock::equal_folded ( ending.get ( ), "json" ) )
		return grid_format::JSON;

	return stock::equal_folded ( ending.get ( ), "xml" ) ? grid_format::XML : grid_format::NONE;

}

bool content::grids_read ( const stock::text& path, const uint8_t* bytes, int32_t size, grid& out, stock::text& why ) {

	const char* letters = reinterpret_cast < const char* > ( bytes );
	stock::list < char > held;
	grid_filler filler;
	bool fine = false;

	out = grid ( );
	out.format = grids_format ( path );
	filler.into = &out;
	grids_letters ( out.format, letters, size, held );

	switch ( out.format ) {

		case grid_format::COMMAS: fine = grids_read_lines ( letters, size, ',', filler ); break;
		case grid_format::TABS: fine = grids_read_lines ( letters, size, '\t', filler ); break;
		case grid_format::JSON: fine = grids_read_json ( letters, size, filler ); break;
		case grid_format::XML: fine = grids_read_xml ( letters, size, filler ); break;
		default: filler.problem = stock::text ( "a table is a .csv, .tsv, .json or .xml file" );

	}

	out.marked = out.marked || !held.empty ( );

	if ( fine ) {

		for ( grid_row& row : out.rows )
			while ( row.cells.count ( ) < out.columns.count ( ) )
				row.cells.emplace ( );

		fine = grids_check ( out, filler.problem );

	}

	if ( fine )
		return true;

	why = filler.problem;
	out = grid ( );

	return false;

}

void content::grids_letters ( grid_format format, const char*& letters, int32_t& size, stock::list < char >& held ) {

	bool taken = letters && stock::utf8_from_wide ( letters, size, held );

	if ( !taken && letters && ( format == grid_format::COMMAS || format == grid_format::TABS || format == grid_format::XML ) && !stock::utf8_valid ( letters, size ) ) {

		stock::utf8_from_western ( letters, size, held );
		taken = true;

	}

	if ( !taken )
		return;

	letters = held.data ( );
	size = held.count ( );

}

bool content::grids_read_lines ( const char* letters, int32_t size, char separator, grid_filler& filler ) {

	stock::csv_table read;
	stock::csv_options options;
	int32_t line = 1;

	grid& into = *filler.into;
	int32_t used = 0;

	into.marked = size >= 3 && static_cast < uint8_t > ( letters [ 0 ] ) == 0xEF;

	if ( into.marked ) {

		letters += 3;
		size -= 3;

	}

	if ( separator == ',' && stock::csv_told ( letters, size, separator, used ) ) {

		into.told = true;
		letters += used;
		size -= used;
		line = 2;

	} else if ( separator == ',' ) {

		separator = stock::csv_separator ( letters, size );

	}

	into.separator = separator;
	options.separator = separator;
	options.strict_quotes = false;

	if ( !stock::csv_read ( letters, size, read, options ) ) {

		filler.problem = stock::writer ( ).add ( "line " ).number ( read.line + line - 1 ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	for ( int32_t i = 1; i < size && !into.returns && letters [ i - 1 ] != '\n'; i++ )
		into.returns = letters [ i ] == '\n' && letters [ i - 1 ] == '\r';

	for ( int32_t r = 0; r < stock::csv_rows ( read ); r++ ) {

		int32_t fields = stock::csv_fields ( read, r );
		int32_t first = line;
		bool blank = true;

		line++;

		for ( int32_t f = 0; f < fields; f++ ) {

			const char* words = stock::csv_field ( read, r, f );
			int32_t amount = stock::csv_field_size ( read, r, f );

			blank = blank && amount == 0;

			for ( int32_t i = 0; i < amount; i++ )
				line += words [ i ] == '\n' ? 1 : 0;

		}

		if ( blank )
			continue;

		if ( into.columns.empty ( ) ) {

			if ( fields > GRIDS_COLUMNS_MOST ) {

				filler.problem = stock::writer ( ).add ( "a table has at most " ).number ( GRIDS_COLUMNS_MOST ).add ( " columns" ).take ( );

				return false;

			}

			for ( int32_t f = 0; f < fields; f++ )
				into.columns.push ( stock::text ( stock::csv_field ( read, r, f ), stock::csv_field_size ( read, r, f ) ) );

			while ( into.columns.count ( ) > 1 && into.columns.back ( ).empty ( ) )
				into.columns.pop ( );

			continue;

		}

		grid_row row;

		row.line = first;

		for ( int32_t f = 0; f < fields; f++ ) {

			stock::text words ( stock::csv_field ( read, r, f ), stock::csv_field_size ( read, r, f ) );

			if ( f >= into.columns.count ( ) ) {

				if ( words.empty ( ) )
					continue;

				filler.problem = stock::writer ( ).add ( "line " ).number ( first ).add ( " has more values than the " ).number ( into.columns.count ( ) ).add ( " columns the first line names" ).take ( );

				return false;

			}

			grid_cell cell;

			cell.kind = words.empty ( ) ? grid_kind::NOTHING : grid_kind::TEXT;
			cell.words = stock::move ( words );
			row.cells.push ( stock::move ( cell ) );

		}

		if ( !grids_push ( filler, row ) )
			return false;

	}

	if ( into.columns.empty ( ) )
		filler.problem = stock::text ( "the file is empty; its first line names the columns" );

	return !into.columns.empty ( );

}

bool content::grids_read_json ( const char* letters, int32_t size, grid_filler& filler ) {

	stock::json_document read;
	stock::json_options options;

	options.comments = true;
	options.trailing_commas = true;

	if ( !stock::json_read ( letters, size, read, options ) ) {

		filler.problem = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	stock::json_kind kind = stock::json_kind_of ( read, 0 );

	if ( kind != stock::json_kind::LIST && kind != stock::json_kind::OBJECT ) {

		filler.problem = stock::text ( "a table in JSON is a list of objects, or an object that holds one object for each key" );

		return false;

	}

	filler.into->keyed = kind == stock::json_kind::OBJECT;

	int32_t number = 0;

	for ( int32_t node = stock::json_at ( read, 0 )->first; node != JSON_NO_NODE; node = stock::json_at ( read, node )->next ) {

		grid_row row;

		number++;
		row.line = number;

		if ( stock::json_kind_of ( read, node ) != stock::json_kind::OBJECT ) {

			filler.problem = stock::writer ( ).add ( "row " ).number ( number ).add ( " is not an object" ).take ( );

			return false;

		}

		if ( filler.into->keyed && !grids_put ( filler, row, stock::text ( GRIDS_KEY ), stock::text ( stock::json_key_of ( read, node ) ), grid_kind::TEXT ) )
			return false;

		for ( int32_t member = stock::json_at ( read, node )->first; member != JSON_NO_NODE; member = stock::json_at ( read, member )->next )
			if ( !grids_read_member ( read, member, stock::text ( stock::json_key_of ( read, member ) ), 1, row, filler ) )
				return false;

		if ( !grids_push ( filler, row ) )
			return false;

	}

	return true;

}

bool content::grids_read_object ( const stock::text& key, const uint8_t* bytes, int32_t size, grid_filler& filler ) {

	stock::json_document read;
	stock::json_options options;
	grid_row row;

	options.comments = true;
	options.trailing_commas = true;
	row.line = 1;

	if ( !stock::json_read ( reinterpret_cast < const char* > ( bytes ), size, read, options ) ) {

		filler.problem = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	if ( stock::json_kind_of ( read, 0 ) != stock::json_kind::OBJECT ) {

		filler.problem = stock::text ( "a file in a folder of objects holds one object, with its values between { and }" );

		return false;

	}

	if ( !grids_put ( filler, row, stock::text ( GRIDS_FILE ), key, grid_kind::TEXT ) )
		return false;

	for ( int32_t member = stock::json_at ( read, 0 )->first; member != JSON_NO_NODE; member = stock::json_at ( read, member )->next )
		if ( !grids_read_member ( read, member, stock::text ( stock::json_key_of ( read, member ) ), 1, row, filler ) )
			return false;

	return grids_push ( filler, row );

}

bool content::grids_read_member ( const stock::json_document& document, int32_t node, const stock::text& name, int32_t depth, grid_row& row, grid_filler& filler ) {

	const stock::json_node& one = *stock::json_at ( document, node );
	stock::text words;
	int32_t number = 0;

	if ( one.key_size > 0 && stock::text ( document.letters.data ( ) + one.key_from, one.key_size ).find ( "." ) >= 0 ) {

		filler.problem = stock::writer ( ).add ( "row " ).number ( row.line ).add ( " has a value named " ).add ( document.letters.data ( ) + one.key_from, one.key_size ).add ( "; a dot in a name stands for a value inside another" ).take ( );

		return false;

	}

	if ( depth > 1 && one.key_size > 0 && grids_counted ( stock::text ( document.letters.data ( ) + one.key_from, one.key_size ) ) ) {

		filler.problem = stock::writer ( ).add ( "row " ).number ( row.line ).add ( " has an object with a value named " ).add ( document.letters.data ( ) + one.key_from, one.key_size ).add ( "; numbers stand for places in a list" ).take ( );

		return false;

	}

	switch ( one.kind ) {

		case stock::json_kind::NOTHING: return grids_put ( filler, row, name, words, grid_kind::NOTHING );
		case stock::json_kind::TRUTH: return grids_put ( filler, row, name, stock::text ( one.truth ? "true" : "false" ), grid_kind::TRUTH );
		case stock::json_kind::TEXT: return grids_put ( filler, row, name, stock::text ( document.letters.data ( ) + one.text_from, one.text_size ), grid_kind::TEXT );
		case stock::json_kind::NUMBER: words = one.whole ? stock::writer ( ).number ( one.integer ).take ( ) : stock::writer ( ).real ( one.number ).take ( ); return grids_put ( filler, row, name, words, grid_kind::NUMBER );
		default: break;

	}

	if ( one.first == JSON_NO_NODE )
		return grids_put ( filler, row, name, words, one.kind == stock::json_kind::LIST ? grid_kind::LIST : grid_kind::OBJECT );

	if ( depth >= GRIDS_DEPTH_MOST ) {

		filler.problem = stock::writer ( ).add ( "row " ).number ( row.line ).add ( " holds objects more than " ).number ( GRIDS_DEPTH_MOST ).add ( " deep" ).take ( );

		return false;

	}

	for ( int32_t inside = one.first; inside != JSON_NO_NODE; inside = stock::json_at ( document, inside )->next ) {

		stock::writer longer;

		longer.add ( name ).letter ( '.' );

		if ( one.kind == stock::json_kind::LIST )
			longer.number ( number++ );
		else
			longer.add ( stock::json_key_of ( document, inside ) );

		if ( !grids_read_member ( document, inside, longer.take ( ), depth + 1, row, filler ) )
			return false;

	}

	return true;

}

bool content::grids_read_xml ( const char* letters, int32_t size, grid_filler& filler ) {

	stock::xml_document read;

	if ( !stock::xml_read ( letters, size, read ) ) {

		filler.problem = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	filler.into->root = stock::text ( stock::xml_name_of ( read, 0 ) );

	for ( int32_t node = read.nodes [ 0 ].first; node != XML_NO_NODE; node = read.nodes [ node ].next ) {

		grid_row row;

		if ( read.nodes [ node ].kind != stock::xml_kind::ELEMENT )
			continue;

		if ( filler.into->element.empty ( ) )
			filler.into->element = stock::text ( stock::xml_name_of ( read, node ) );

		row.line = read.nodes [ node ].line;

		if ( !grids_read_element ( read, node, stock::text ( ), 0, row, filler ) || !grids_push ( filler, row ) )
			return false;

	}

	return true;

}

bool content::grids_read_element ( const stock::xml_document& document, int32_t node, const stock::text& name, int32_t depth, grid_row& row, grid_filler& filler ) {

	const stock::xml_node& one = document.nodes [ node ];
	bool plain = true;

	if ( depth > GRIDS_DEPTH_MOST ) {

		filler.problem = stock::writer ( ).add ( "line " ).number ( one.line ).add ( " is more than " ).number ( GRIDS_DEPTH_MOST ).add ( " elements deep" ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < one.attributes_count; i++ ) {

		const stock::xml_attribute& given = document.attributes [ one.attributes_first + i ];
		stock::writer longer;

		if ( !name.empty ( ) )
			longer.add ( name ).letter ( '.' );

		longer.add ( document.letters.data ( ) + given.name_from, given.name_size );
		plain = false;

		if ( !grids_put ( filler, row, longer.take ( ), stock::text ( document.letters.data ( ) + given.value_from, given.value_size ), grid_kind::TEXT ) )
			return false;

	}

	for ( int32_t inside = one.first; inside != XML_NO_NODE; inside = document.nodes [ inside ].next ) {

		stock::writer longer;

		if ( document.nodes [ inside ].kind != stock::xml_kind::ELEMENT )
			continue;

		if ( !name.empty ( ) )
			longer.add ( name ).letter ( '.' );

		longer.add ( stock::xml_name_of ( document, inside ) );
		plain = false;

		if ( !grids_read_element ( document, inside, longer.take ( ), depth + 1, row, filler ) )
			return false;

	}

	if ( !plain || name.empty ( ) )
		return true;

	stock::writer words;

	stock::xml_inner_text ( document, node, words );

	return grids_put ( filler, row, name, words.take ( ), grid_kind::TEXT );

}

bool content::grids_put ( grid_filler& filler, grid_row& row, const stock::text& column, const stock::text& words, grid_kind kind ) {

	const int32_t* known = filler.places.find ( column );
	int32_t place = known ? *known : filler.into->columns.count ( );

	if ( !known && place >= GRIDS_COLUMNS_MOST ) {

		filler.problem = stock::writer ( ).add ( "a table has at most " ).number ( GRIDS_COLUMNS_MOST ).add ( " columns" ).take ( );

		return false;

	}

	if ( !known ) {

		filler.places.set ( column, place );
		filler.into->columns.push ( column );

	}

	while ( row.cells.count ( ) <= place )
		row.cells.emplace ( );

	if ( row.cells [ place ].kind != grid_kind::NOTHING ) {

		filler.problem = stock::writer ( ).add ( filler.into->format == grid_format::JSON ? "row " : "line " ).number ( row.line ).add ( " gives " ).add ( column ).add ( " twice" ).take ( );

		return false;

	}

	row.cells [ place ].words = words;
	row.cells [ place ].kind = kind;

	return true;

}

bool content::grids_push ( grid_filler& filler, grid_row& row ) {

	filler.cells += filler.into->columns.count ( );

	if ( filler.into->rows.count ( ) >= GRIDS_ROWS_MOST || filler.cells > GRIDS_CELLS_MOST ) {

		filler.problem = stock::writer ( ).add ( "a table has at most " ).number ( GRIDS_ROWS_MOST ).add ( " rows and " ).number ( GRIDS_CELLS_MOST ).add ( " values" ).take ( );

		return false;

	}

	filler.into->rows.push ( stock::move ( row ) );

	return true;

}

bool content::grids_check ( const grid& of, stock::text& why ) {

	const char* place = of.format == grid_format::JSON ? "row " : "line ";
	stock::group < stock::text > names;
	stock::table < stock::text, int32_t > keys;

	for ( const stock::text& name : of.columns ) {

		if ( !name.empty ( ) && names.add ( name ) )
			continue;

		why = name.empty ( ) ? stock::text ( "a column has no name" ) : stock::writer ( ).add ( "two columns are named " ).add ( name ).take ( );

		return false;

	}

	if ( static_cast < int64_t > ( of.columns.count ( ) ) * of.rows.count ( ) > GRIDS_CELLS_MOST ) {

		why = stock::writer ( ).add ( "a table has at most " ).number ( GRIDS_CELLS_MOST ).add ( " values" ).take ( );

		return false;

	}

	for ( const grid_row& row : of.rows ) {

		const stock::text& key = row.cells [ 0 ].words;
		const int32_t* before = keys.find ( key );

		if ( key.empty ( ) ) {

			why = stock::writer ( ).add ( place ).number ( row.line ).add ( " has no " ).add ( of.columns [ 0 ] ).add ( ", the first column, which names the row" ).take ( );

			return false;

		}

		if ( before ) {

			why = stock::writer ( ).add ( place ).number ( row.line ).add ( " has the same " ).add ( of.columns [ 0 ] ).add ( " as " ).add ( place ).number ( *before ).add ( ": " ).add ( key ).take ( );

			return false;

		}

		keys.set ( key, row.line );

	}

	return true;

}

int32_t content::grids_column ( const grid& of, const stock::text& name ) {

	for ( int32_t i = 0; i < of.columns.count ( ); i++ )
		if ( of.columns [ i ] == name )
			return i;

	return -1;

}

int32_t content::grids_row ( const grid& of, const stock::text& key ) {

	for ( int32_t i = 0; i < of.rows.count ( ); i++ )
		if ( !of.rows [ i ].cells.empty ( ) && of.rows [ i ].cells [ 0 ].words == key )
			return i;

	return -1;

}

stock::text content::grids_segment ( const stock::text& column, int32_t depth ) {

	int32_t from = 0;

	for ( int32_t i = 0; i < depth; i++ ) {

		int32_t dot = column.find ( ".", from );

		if ( dot < 0 )
			return stock::text ( );

		from = dot + 1;

	}

	int32_t end = column.find ( ".", from );

	return column.part ( from, ( end < 0 ? column.size ( ) : end ) - from );

}

int32_t content::grids_segments ( const stock::text& column ) {

	int32_t count = 1;

	for ( int32_t i = 0; i < column.size ( ); i++ )
		count += column [ i ] == '.' ? 1 : 0;

	return count;

}

bool content::grids_counted ( const stock::text& segment ) {

	for ( int32_t i = 0; i < segment.size ( ); i++ )
		if ( segment [ i ] < '0' || segment [ i ] > '9' )
			return false;

	return !segment.empty ( );

}

bool content::grids_rewrites ( grid_format format, const char* letters, int32_t size, stock::text& why ) {

	bool noted = false;

	if ( format == grid_format::JSON ) {

		stock::json_document read;
		stock::json_options options;

		options.trailing_commas = true;
		noted = !stock::json_read ( letters, size, read, options );

	}

	for ( int32_t i = 0; format == grid_format::XML && !noted && i + 3 < size; i++ )
		noted = letters [ i ] == '<' && letters [ i + 1 ] == '!' && letters [ i + 2 ] == '-' && letters [ i + 3 ] == '-';

	if ( noted )
		why = stock::text ( "the file has comments, which would be lost; edit it as text" );

	return !noted;

}

void content::grids_order ( const grid& of, stock::list < int32_t >& columns ) {

	stock::list < int32_t > given = stock::move ( columns );

	columns.clear ( );

	for ( int32_t one : given ) {

		int32_t place = columns.count ( );
		int32_t most = 0;

		for ( int32_t i = 0; grids_segments ( of.columns [ one ] ) > 1 && i < columns.count ( ); i++ ) {

			int32_t shared = grids_shared ( of.columns [ columns [ i ] ], of.columns [ one ] );

			if ( shared == 0 || shared < most )
				continue;

			most = shared;
			place = i + 1;

		}

		columns.push ( one );

		for ( int32_t i = columns.count ( ) - 1; i > place; i-- )
			stock::swap ( columns [ i ], columns [ i - 1 ] );

	}

}

int32_t content::grids_shared ( const stock::text& left, const stock::text& right ) {

	int32_t shared = 0;
	int32_t i = 0;

	while ( i < left.size ( ) && i < right.size ( ) && left [ i ] == right [ i ] )
		shared += left [ i++ ] == '.' ? 1 : 0;

	return shared;

}

void content::grids_write ( const grid& of, stock::writer& out ) {

	switch ( of.format ) {

		case grid_format::COMMAS: grids_write_lines ( of, of.separator, out ); break;
		case grid_format::TABS: grids_write_lines ( of, '\t', out ); break;
		case grid_format::JSON: grids_write_json ( of, out ); break;
		case grid_format::XML: grids_write_xml ( of, out ); break;
		default: break;

	}

}

void content::grids_write_lines ( const grid& of, char separator, stock::writer& out ) {

	const char* end = of.returns ? "\r\n" : "\n";
	stock::writer first;

	for ( int32_t i = 0; i < of.columns.count ( ); i++ )
		stock::csv_write_field ( first, of.columns [ i ].get ( ), of.columns [ i ].size ( ), separator, i == 0 );

	first.add ( end );

	if ( of.marked )
		out.add ( "\xEF\xBB\xBF" );

	if ( of.told || ( of.format == grid_format::COMMAS && of.columns.count ( ) > 1 && stock::csv_separator ( first.get ( ), first.size ( ) ) != separator ) )
		out.add ( "sep=" ).letter ( separator ).add ( end );

	out.add ( first.get ( ), first.size ( ) );

	for ( const grid_row& row : of.rows ) {

		for ( int32_t i = 0; i < row.cells.count ( ); i++ )
			stock::csv_write_field ( out, row.cells [ i ].words.get ( ), row.cells [ i ].words.size ( ), separator, i == 0 );

		out.add ( end );

	}

}

bool content::grids_group ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, int32_t& at, stock::text& segment, stock::list < int32_t >& inside ) {

	inside.clear ( );

	while ( at < columns.count ( ) && row.cells [ columns [ at ] ].kind == grid_kind::NOTHING )
		at++;

	if ( at >= columns.count ( ) )
		return false;

	segment = grids_segment ( of.columns [ columns [ at ] ], depth );

	bool nested = grids_segments ( of.columns [ columns [ at ] ] ) > depth + 1;

	inside.push ( columns [ at++ ] );

	while ( nested && at < columns.count ( ) && grids_segments ( of.columns [ columns [ at ] ] ) > depth + 1 && grids_segment ( of.columns [ columns [ at ] ], depth ) == segment )
		inside.push ( columns [ at++ ] );

	return true;

}

void content::grids_write_json ( const grid& of, stock::writer& out ) {

	stock::json_writer to;
	stock::list < int32_t > columns;

	to.pretty = true;

	for ( int32_t i = of.keyed ? 1 : 0; i < of.columns.count ( ); i++ )
		columns.push ( i );

	grids_order ( of, columns );

	if ( of.keyed )
		stock::json_begin_object ( to );
	else
		stock::json_begin_list ( to );

	for ( const grid_row& row : of.rows ) {

		if ( of.keyed )
			stock::json_key ( to, row.cells [ 0 ].words.get ( ), row.cells [ 0 ].words.size ( ) );

		stock::json_begin_object ( to );
		grids_write_members ( of, row, columns, 0, to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) ).letter ( '\n' );

}

void content::grids_write_members ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, stock::json_writer& to ) {

	stock::text segment;
	stock::list < int32_t > inside;
	int32_t at = 0;
	int32_t next = 0;
	bool counted = depth > 0 && !columns.empty ( ) && grids_counted ( grids_segment ( of.columns [ columns [ 0 ] ], depth ) );

	while ( grids_group ( of, row, columns, depth, at, segment, inside ) ) {

		int32_t place = next;

		if ( counted )
			stock::scan_number ( segment.get ( ), segment.size ( ), place );
		else
			stock::json_key ( to, segment.get ( ), segment.size ( ) );

		for ( ; next < place; next++ )
			stock::json_write_nothing ( to );

		next = place + 1;

		if ( grids_segments ( of.columns [ inside [ 0 ] ] ) > depth + 1 ) {

			if ( grids_counted ( grids_segment ( of.columns [ inside [ 0 ] ], depth + 1 ) ) )
				stock::json_begin_list ( to );
			else
				stock::json_begin_object ( to );

			grids_write_members ( of, row, inside, depth + 1, to );
			stock::json_end ( to );

			continue;

		}

		const grid_cell& cell = row.cells [ inside [ 0 ] ];

		if ( cell.kind == grid_kind::LIST || cell.kind == grid_kind::OBJECT ) {

			if ( cell.kind == grid_kind::LIST )
				stock::json_begin_list ( to );
			else
				stock::json_begin_object ( to );

			stock::json_end ( to );

			continue;

		}

		double number = 0.0;
		bool numbered = cell.kind == grid_kind::NUMBER && stock::scan_real ( cell.words.get ( ), cell.words.size ( ), number ).used == cell.words.size ( ) && !cell.words.empty ( );
		int64_t whole = 0;

		if ( numbered && stock::scan_number ( cell.words.get ( ), cell.words.size ( ), whole ).used == cell.words.size ( ) )
			stock::json_write_integer ( to, whole );
		else if ( numbered )
			stock::json_write_number ( to, number );
		else if ( cell.kind == grid_kind::TRUTH && ( cell.words == "true" || cell.words == "false" ) )
			stock::json_write_truth ( to, cell.words == "true" );
		else
			stock::json_write_text ( to, cell.words.get ( ), cell.words.size ( ) );

	}

}

void content::grids_write_xml ( const grid& of, stock::writer& out ) {

	stock::xml_writer to;
	stock::list < int32_t > columns;

	to.pretty = true;
	stock::xml_declaration ( to );
	stock::xml_begin ( to, of.root.empty ( ) ? "rows" : of.root.get ( ) );

	for ( int32_t i = 0; i < of.columns.count ( ); i++ )
		columns.push ( i );

	grids_order ( of, columns );

	for ( const grid_row& row : of.rows ) {

		stock::xml_begin ( to, of.element.empty ( ) ? "row" : of.element.get ( ) );
		grids_write_elements ( of, row, columns, 0, to );
		stock::xml_end ( to );

	}

	stock::xml_end ( to );
	out.add ( to.out.get ( ), to.out.size ( ) );

	if ( out.size ( ) > 0 && out.get ( ) [ out.size ( ) - 1 ] != '\n' )
		out.letter ( '\n' );

}

void content::grids_write_elements ( const grid& of, const grid_row& row, const stock::list < int32_t >& columns, int32_t depth, stock::xml_writer& to ) {

	stock::text segment;
	stock::list < int32_t > inside;
	int32_t at = 0;
	int32_t leading = 0;

	while ( leading < columns.count ( ) && grids_segments ( of.columns [ columns [ leading ] ] ) == depth + 1 )
		leading++;

	while ( grids_group ( of, row, columns, depth, at, segment, inside ) ) {

		if ( at <= leading ) {

			stock::xml_write_attribute ( to, segment.get ( ), row.cells [ inside [ 0 ] ].words.get ( ) );

			continue;

		}

		stock::xml_begin ( to, segment.get ( ) );

		if ( grids_segments ( of.columns [ inside [ 0 ] ] ) > depth + 1 )
			grids_write_elements ( of, row, inside, depth + 1, to );
		else
			stock::xml_write_text ( to, row.cells [ inside [ 0 ] ].words.get ( ), row.cells [ inside [ 0 ] ].words.size ( ) );

		stock::xml_end ( to );

	}

}