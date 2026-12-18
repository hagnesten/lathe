#include "tests/tables_text_tests/tables_text_tests.h"
#include "stock/formats/csv/csv.h"
#include "stock/formats/ini/ini.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::csv_reads_fields_quotes_and_line_ends ( check& report ) {

	const char* source = "\xEF\xBB\xBFname,score,note\r\nEmber,120,\"said \"\"hi\"\"\"\nDrifter,,\"two\nlines\"\r\n\"a,b\",7,";
	stock::csv_table table;

	if ( !report.expect ( stock::csv_read ( source, stock::length ( source ), table ), table.problem.get ( ) ) )
		return;

	report.same ( stock::csv_rows ( table ), 4, "four rows, the byte order mark skipped and no row after the last line end" );
	report.expect ( stock::equal ( stock::csv_field ( table, 0, 0 ), "name" ) && stock::csv_column ( table, "note" ) == 2 && stock::csv_column ( table, "missing" ) == -1, "the first row names the columns" );
	report.expect ( stock::equal ( stock::csv_field ( table, 1, 2 ), "said \"hi\"" ), "doubled quotes become one" );
	report.expect ( stock::equal ( stock::csv_field ( table, 2, 1 ), "" ) && stock::equal ( stock::csv_field ( table, 2, 2 ), "two\nlines" ), "empty fields, and line ends inside quotes" );
	report.expect ( stock::equal ( stock::csv_field ( table, 3, 0 ), "a,b" ) && stock::equal ( stock::csv_field ( table, 3, 2 ), "" ) && stock::csv_fields ( table, 3 ) == 3, "separators inside quotes, and a last empty field" );
	report.expect ( stock::csv_field ( table, 3, 3 ) == nullptr && stock::csv_field ( table, 9, 0 ) == nullptr, "fields past the end are null" );
	report.expect ( !table.ragged && table.columns_most == 3, "every row has three fields" );

	stock::csv_options tabs;

	tabs.separator = '\t';
	report.expect ( stock::csv_read ( "a\tb,c\n1\t2", 9, table, tabs ) && stock::equal ( stock::csv_field ( table, 0, 1 ), "b,c" ), "other separators" );
	report.expect ( stock::csv_read ( "a,b\n1\n", 6, table ) && table.ragged, "rows of different lengths are marked ragged" );
	report.expect ( stock::csv_read ( "", 0, table ) && stock::csv_rows ( table ) == 0, "nothing is no rows" );
	report.expect ( stock::csv_read ( "a\n\nb", 4, table ) && stock::csv_rows ( table ) == 3 && stock::csv_fields ( table, 1 ) == 1, "a blank line is a row with one empty field" );

}

void tests::csv_refuses_broken_quotes ( check& report ) {

	stock::csv_table table;
	stock::csv_options loose;

	loose.strict_quotes = false;
	report.expect ( !stock::csv_read ( "a,\"b", 4, table ) && table.problem == "a quoted field is never closed", "an open quote" );
	report.expect ( !stock::csv_read ( "a,\"b\"c", 6, table ) && table.line == 1, "text after a closing quote" );
	report.expect ( !stock::csv_read ( "a,b\"c\"", 6, table ), "a quote in the middle of a field" );
	report.expect ( stock::csv_read ( "a,b\"c\"", 6, table, loose ) && stock::equal ( stock::csv_field ( table, 0, 1 ), "b\"c\"" ), "unless asked to keep such quotes" );
	report.expect ( !stock::csv_read ( "x\ny\n\"z", 5, table ) && table.line == 3, "the failing line is reported" );

}

void tests::csv_writes_and_reads_back ( check& report ) {

	stock::writer out;
	const char* cells [ 2 ] [ 3 ] = { { "plain", "with,comma", "with \"quote\"" }, { "", "line\nend", "x" } };

	for ( int32_t row = 0; row < 2; row++ ) {

		for ( int32_t column = 0; column < 3; column++ )
			stock::csv_write_field ( out, cells [ row ] [ column ], -1, ',', column == 0 );

		stock::csv_end_row ( out );

	}

	report.same ( stock::text ( out.get ( ) ), "plain,\"with,comma\",\"with \"\"quote\"\"\"\r\n,\"line\nend\",x\r\n", "fields are quoted only when they need it" );

	stock::csv_table table;
	bool same = stock::csv_read ( out.get ( ), out.size ( ), table ) && stock::csv_rows ( table ) == 2;

	for ( int32_t row = 0; row < 2 && same; row++ )
		for ( int32_t column = 0; column < 3 && same; column++ )
			same = stock::equal ( stock::csv_field ( table, row, column ), cells [ row ] [ column ] );

	report.expect ( same, "and read back as written" );

}

void tests::ini_reads_sections_keys_and_comments ( check& report ) {

	const char* source = "; settings\nname = Lathe  \n\n[sound]\nvolume=0.8 ; loud enough\nmuted = no\n# a note\n[ window ]\ntitle = \"  Ember; the game \"  ; quoted\nsize=1280x720\n[sound]\nvolume = 0.5\npath = a#b\n";
	stock::ini_document document;

	if ( !report.expect ( stock::ini_read ( source, stock::length ( source ), document ), document.problem.get ( ) ) )
		return;

	double volume = 0.0;
	bool muted = true;

	report.expect ( stock::equal ( stock::ini_find ( document, "", "name" ), "Lathe" ), "keys before any section, trimmed" );
	report.expect ( stock::ini_number ( document, "sound", "volume", volume ) && volume == 0.5, "a repeated section and key gives the last value" );
	report.expect ( stock::ini_truth ( document, "sound", "muted", muted ) && !muted, "truths read as yes, no, on, off, true, false, 1 and 0" );
	report.expect ( stock::equal ( stock::ini_find ( document, "window", "title" ), "  Ember; the game " ), "quoted values keep their spaces and comment marks" );
	report.expect ( stock::equal ( stock::ini_find ( document, "sound", "path" ), "a#b" ), "a comment mark needs a space before it" );
	report.expect ( stock::ini_find ( document, "window", "volume" ) == nullptr && stock::ini_find ( document, "nowhere", "name" ) == nullptr, "keys belong to their section" );
	report.expect ( document.sections.count ( ) == 3 && document.entries.count ( ) == 7, "three sections, seven entries" );
	report.expect ( !stock::ini_number ( document, "window", "size", volume ), "a value that is not a number does not read as one" );

}

void tests::ini_refuses_broken_lines ( check& report ) {

	stock::ini_document document;
	const char* missing = "[a]\nkey value\n";
	const char* open = "[a\nk=v\n";
	const char* empty = "= value\n";
	const char* quote = "k = \"open\n";
	const char* after = "k = \"v\" x\n";
	const char* trailing = "[a] b\n";

	report.expect ( !stock::ini_read ( missing, stock::length ( missing ), document ) && document.line == 2, "a line without an equals sign" );
	report.expect ( !stock::ini_read ( open, stock::length ( open ), document ) && document.line == 1, "a section never closed" );
	report.expect ( !stock::ini_read ( empty, stock::length ( empty ), document ), "an empty key" );
	report.expect ( !stock::ini_read ( quote, stock::length ( quote ), document ) && !stock::ini_read ( after, stock::length ( after ), document ), "a quote never closed, or text after it" );
	report.expect ( !stock::ini_read ( trailing, stock::length ( trailing ), document ) && document.entries.empty ( ), "text after a section, and nothing half read is kept" );

}

void tests::ini_writes_and_reads_back ( check& report ) {

	stock::writer out;
	const char* values [ 4 ] = { "plain", " padded ", "semi;colon", "quote \" and \\ slash\nnew line" };
	const char* keys [ 4 ] = { "a", "b", "c", "d" };

	stock::ini_write_section ( out, "game" );

	for ( int32_t i = 0; i < 4; i++ )
		stock::ini_write_entry ( out, keys [ i ], values [ i ] );

	stock::ini_document document;
	bool same = stock::ini_read ( out.get ( ), out.size ( ), document );

	for ( int32_t i = 0; i < 4 && same; i++ )
		same = stock::equal ( stock::ini_find ( document, "game", keys [ i ] ), values [ i ] );

	report.expect ( same, "values with spaces, comment marks, quotes and line ends come back as written" );
	report.expect ( stock::text ( out.get ( ) ).starts ( "[game]\na = plain\n" ), "plain values are written plainly" );

}

void tests::tables_text_survive_damaged_input ( check& report ) {

	const char* csv_source = "a,b,\"c\"\"d\"\n1,\"2\n3\",4\r\n";
	const char* ini_source = "[s]\nk = \"v; w\"\nx=1 ; c\n";
	stock::random_state random = stock::random_seeded ( 3 );
	stock::list < char > copy;
	stock::csv_table table;
	stock::ini_document document;
	bool sane = true;

	for ( int32_t round = 0; round < 10000 && sane; round++ ) {

		const char* source = round % 2 == 0 ? csv_source : ini_source;
		int32_t size = stock::length ( source );

		copy.clear ( );
		copy.add ( source, size );
		copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size ) ) ) ] = static_cast < char > ( stock::random_next ( random ) );

		int32_t cut = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size + 1 ) ) );

		if ( round % 2 == 0 ) {

			if ( stock::csv_read ( copy.data ( ), cut, table ) ) {

				for ( int32_t row = 0; row < stock::csv_rows ( table ) && sane; row++ )
					for ( int32_t column = 0; column < stock::csv_fields ( table, row ) && sane; column++ )
						sane = stock::csv_field ( table, row, column ) != nullptr;

			} else {

				sane = !table.problem.empty ( );

			}

		} else if ( !stock::ini_read ( copy.data ( ), cut, document ) ) {

			sane = !document.problem.empty ( ) && document.line >= 1;

		}

	}

	report.expect ( sane, "damaged and cut CSV and INI text is read or refused with a reason" );

}

void tests::tables_text_tests ( suite& into ) {

	into.add ( "csv_reads_fields_quotes_and_line_ends", csv_reads_fields_quotes_and_line_ends );
	into.add ( "csv_refuses_broken_quotes", csv_refuses_broken_quotes );
	into.add ( "csv_writes_and_reads_back", csv_writes_and_reads_back );
	into.add ( "ini_reads_sections_keys_and_comments", ini_reads_sections_keys_and_comments );
	into.add ( "ini_refuses_broken_lines", ini_refuses_broken_lines );
	into.add ( "ini_writes_and_reads_back", ini_writes_and_reads_back );
	into.add ( "tables_text_survive_damaged_input", tables_text_survive_damaged_input );

}