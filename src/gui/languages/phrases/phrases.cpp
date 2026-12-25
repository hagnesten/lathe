#include "gui/languages/phrases/phrases.h"
#include "stock/strings/writer/writer.h"

bool gui::phrases_read ( const char* letters, int32_t size, language_table& out, stock::text& why ) {

	stock::lines_document document;
	language_table made;

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( document, "phrases" ) || stock::lines_version ( document ) != PHRASES_VERSION ) {

		why = stock::text ( "line 1: a phrase file starts with lathe phrases 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::text problem;

		if ( !phrases_line ( document, line, made, problem ) ) {

			why = stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).take ( );

			return false;

		}

	}

	if ( made.code.empty ( ) ) {

		why = stock::text ( "line 1: a phrase file names its language, as in language de \"Deutsch\"" );

		return false;

	}

	strings_sort ( made );

	for ( int32_t i = 1; i < made.strings.count ( ); i++ ) {

		if ( made.strings [ i ].key != made.strings [ i - 1 ].key )
			continue;

		why = stock::writer ( ).add ( "the phrase \"" ).add ( made.strings [ i ].key ).add ( "\" is given twice" ).take ( );

		return false;

	}

	out = stock::move ( made );

	return true;

}

bool gui::phrases_line ( const stock::lines_document& document, int32_t line, language_table& out, stock::text& problem ) {

	bool names = stock::lines_word_is ( document, line, 0, "language" );

	if ( !names && !stock::lines_word_is ( document, line, 0, "phrase" ) ) {

		problem = stock::text ( "the lines of a phrase file are language and phrase" );

		return false;

	}

	if ( names ) {

		const stock::lines_token* code = stock::lines_token_at ( document, line, 1 );

		if ( stock::lines_tokens ( document, line ) != 3 || !code || code->kind != stock::lines_kind::WORD || !out.code.empty ( ) || !stock::lines_words ( document, line, 2, out.name ) ) {

			problem = stock::text ( "language comes once and takes a code, as in fr or pt-BR, and the language's own name in quotes" );

			return false;

		}

		out.code = stock::text ( stock::lines_letters ( document, code ) );
		out.rule = plurals_rule ( out.code.get ( ) );

		return true;

	}

	language_string made;

	if ( stock::lines_tokens ( document, line ) != 3 || !stock::lines_words ( document, line, 1, made.key ) || !stock::lines_words ( document, line, 2, made.forms [ 0 ] ) || made.key.empty ( ) ) {

		problem = stock::text ( "phrase takes the English words and the translated ones, both in quotes" );

		return false;

	}

	out.strings.push ( stock::move ( made ) );

	return true;

}

bool gui::phrases_wordless ( const char* words ) {

	for ( ; words && *words; words++ )
		if ( ( *words >= 'a' && *words <= 'z' ) || ( *words >= 'A' && *words <= 'Z' ) )
			return false;

	return true;

}

const char* gui::phrases_say ( phrase_book* book, const char* words ) {

	if ( !book || !words || book->table.code.empty ( ) || phrases_wordless ( words ) )
		return words;

	int32_t found = strings_find ( book->table, words );

	if ( found != STRINGS_NONE && !book->table.strings [ found ].forms [ 0 ].empty ( ) )
		return book->table.strings [ found ].forms [ 0 ].get ( );

	stock::text whole ( words );

	if ( book->gathering && whole.find ( "\n" ) < 0 && book->lacking.count ( ) < PHRASES_LACKING_MOST && book->lacking.find ( whole ) < 0 )
		book->lacking.push ( whole );

	return words;

}

stock::text gui::phrases_text ( const phrase_book& book ) {

	stock::lines_writer out;

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "phrases" );
	stock::lines_integer ( out, PHRASES_VERSION );
	stock::lines_end ( out );
	stock::lines_word ( out, "language" );
	stock::lines_word ( out, book.table.code.get ( ) );
	stock::lines_text ( out, book.table.name.get ( ) );
	stock::lines_end ( out );

	for ( const language_string& one : book.table.strings ) {

		stock::lines_word ( out, "phrase" );
		stock::lines_text ( out, one.key.get ( ) );
		stock::lines_text ( out, one.forms [ 0 ].get ( ) );
		stock::lines_end ( out );

	}

	for ( const stock::text& one : book.lacking ) {

		if ( strings_find ( book.table, one.get ( ) ) != STRINGS_NONE )
			continue;

		stock::lines_word ( out, "phrase" );
		stock::lines_text ( out, one.get ( ) );
		stock::lines_text ( out, "" );
		stock::lines_end ( out );

	}

	return out.out.take ( );

}