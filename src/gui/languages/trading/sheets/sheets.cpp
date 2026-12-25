#include "gui/languages/trading/sheets/sheets.h"
#include "gui/languages/trading/formulas/formulas.h"

void gui::sheets_write ( const stock::list < const language_table* >& tables, const stock::list < stock::text >& keys, stock::writer& out ) {

	stock::csv_write_field ( out, SHEETS_KEY, -1, ',', true );
	stock::csv_write_field ( out, SHEETS_FORM, -1, ',', false );

	for ( const language_table* one : tables )
		stock::csv_write_field ( out, one->code.get ( ), one->code.size ( ), ',', false );

	stock::csv_end_row ( out );

	for ( const stock::text& key : keys ) {

		bool spoken [ PLURALS_FORMS ] = { };
		bool counted = false;

		for ( const language_table* one : tables ) {

			int32_t found = strings_find ( *one, key.get ( ) );
			int32_t order [ PLURALS_FORMS ] = { };
			int32_t forms = formulas_forms ( one->rule, order );

			counted = counted || ( found != STRINGS_NONE && one->strings [ found ].counted );

			for ( int32_t i = 0; i < forms; i++ )
				spoken [ order [ i ] ] = true;

		}

		spoken [ PLURALS_OTHER ] = true;

		for ( int32_t form = 0; form < PLURALS_FORMS; form++ )
			if ( counted ? spoken [ form ] : form == PLURALS_OTHER )
				sheets_line ( tables, key, form, counted, out );

	}

}

void gui::sheets_line ( const stock::list < const language_table* >& tables, const stock::text& key, int32_t form, bool counted, stock::writer& out ) {

	stock::csv_write_field ( out, key.get ( ), key.size ( ), ',', true );
	stock::csv_write_field ( out, counted ? plurals_name ( form ) : "", -1, ',', false );

	for ( const language_table* one : tables ) {

		int32_t found = strings_find ( *one, key.get ( ) );
		stock::text words = found == STRINGS_NONE ? stock::text ( ) : one->strings [ found ].forms [ form ];

		stock::csv_write_field ( out, words.get ( ), words.size ( ), ',', false );

	}

	stock::csv_end_row ( out );

}

bool gui::sheets_read ( const char* letters, int32_t size, stock::list < trade_file >& out, stock::text& why ) {

	stock::csv_table table;
	stock::csv_options options;
	int32_t commas = 0;
	int32_t others = 0;

	if ( size >= 3 && letters [ 0 ] == '\xEF' && letters [ 1 ] == '\xBB' && letters [ 2 ] == '\xBF' ) {

		letters += 3;
		size -= 3;

	}

	for ( int32_t i = 0; i < size && letters [ i ] != '\n'; i++ ) {

		commas += letters [ i ] == ',' ? 1 : 0;
		others += letters [ i ] == ';' ? 1 : 0;

	}

	options.separator = others > commas ? ';' : ',';

	if ( !stock::csv_read ( letters, size, table, options ) ) {

		why = stock::writer ( ).add ( "line " ).number ( table.line ).add ( ": " ).add ( table.problem ).take ( );

		return false;

	}

	int32_t keys = stock::csv_rows ( table ) > 0 ? stock::csv_column ( table, SHEETS_KEY ) : -1;
	int32_t forms = keys < 0 ? -1 : stock::csv_column ( table, SHEETS_FORM );

	if ( keys < 0 ) {

		why = stock::text ( "line 1: the first line names the columns, key, form and each language by its code" );

		return false;

	}

	out.clear ( );

	for ( int32_t c = 0; c < stock::csv_fields ( table, 0 ); c++ ) {

		if ( c == keys || c == forms || stock::csv_field_size ( table, 0, c ) == 0 )
			continue;

		trade_file made;

		made.code = stock::text ( stock::csv_field ( table, 0, c ), stock::csv_field_size ( table, 0, c ) );

		for ( int32_t r = 1; r < stock::csv_rows ( table ); r++ ) {

			if ( c >= stock::csv_fields ( table, r ) || keys >= stock::csv_fields ( table, r ) || stock::csv_field_size ( table, r, c ) == 0 )
				continue;

			bool formed = forms >= 0 && forms < stock::csv_fields ( table, r ) && stock::csv_field_size ( table, r, forms ) > 0;
			int32_t form = formed ? plurals_named ( stock::text ( stock::csv_field ( table, r, forms ), stock::csv_field_size ( table, r, forms ) ).get ( ) ) : -1;

			if ( formed && form < 0 ) {

				why = stock::writer ( ).add ( "row " ).number ( r + 1 ).add ( ": the forms are zero, one, two, few, many and other" ).take ( );

				return false;

			}

			sheets_keep ( made, stock::text ( stock::csv_field ( table, r, keys ), stock::csv_field_size ( table, r, keys ) ), form, stock::text ( stock::csv_field ( table, r, c ), stock::csv_field_size ( table, r, c ) ) );

		}

		out.push ( stock::move ( made ) );

	}

	return true;

}

void gui::sheets_keep ( trade_file& to, const stock::text& key, int32_t form, const stock::text& words ) {

	bool same = form >= 0 && !to.units.empty ( ) && to.units.back ( ).said.key == key;

	if ( !same ) {

		to.units.emplace ( );
		to.units.back ( ).said.key = key;
		to.units.back ( ).said.counted = form >= 0;

	}

	to.units.back ( ).said.forms [ form < 0 ? PLURALS_OTHER : form ] = words;

}