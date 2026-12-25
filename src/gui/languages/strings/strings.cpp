#include "gui/languages/strings/strings.h"
#include "gui/languages/disguising/disguising.h"
#include "stock/containers/sorting/sorting.h"

bool gui::strings_read ( const char* letters, int32_t size, language_table& out, stock::text& why ) {

	stock::lines_document document;
	language_table made;

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).get ( ) );

		return false;

	}

	if ( !stock::lines_heads ( document, "strings" ) || stock::lines_version ( document ) != STRINGS_VERSION ) {

		why = stock::text ( "line 1: a string table starts with lathe strings 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::text problem;

		if ( !strings_line ( document, line, made, problem ) ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).get ( ) );

			return false;

		}

	}

	if ( made.code.empty ( ) ) {

		why = stock::text ( "line 1: a string table names its language, as in language fr \"Fran\xC3\xA7" "ais\"" );

		return false;

	}

	strings_sort ( made );
	out = stock::move ( made );

	return true;

}

bool gui::strings_line ( const stock::lines_document& document, int32_t line, language_table& out, stock::text& problem ) {

	int32_t count = stock::lines_tokens ( document, line );
	const stock::lines_token* first = stock::lines_token_at ( document, line, 0 );
	const stock::lines_token* second = stock::lines_token_at ( document, line, 1 );
	const stock::lines_token* third = stock::lines_token_at ( document, line, 2 );
	const char* word = first && first->kind == stock::lines_kind::WORD ? stock::lines_letters ( document, first ) : nullptr;
	const char* key = second && second->kind == stock::lines_kind::WORD ? stock::lines_letters ( document, second ) : nullptr;

	if ( word && stock::equal ( word, "language" ) ) {

		if ( count != 3 || !key || !third || third->kind != stock::lines_kind::TEXT ) {

			problem = stock::text ( "language takes a code, as in fr or pt-BR, and the language's own name in quotes" );

			return false;

		}

		if ( !out.code.empty ( ) ) {

			problem = stock::text ( "a string table names its language once" );

			return false;

		}

		out.code = stock::text ( key );
		out.name = stock::text ( stock::lines_letters ( document, third ), third->text_size );
		out.rule = plurals_rule ( key );

		return true;

	}

	if ( !word || ( !stock::equal ( word, "string" ) && !stock::equal ( word, "plural" ) ) ) {

		problem = stock::text ( stock::writer ( ).add ( word ? word : "that" ).add ( " is not a line of a string table; the lines are language, string and plural" ).get ( ) );

		return false;

	}

	if ( !key ) {

		problem = stock::text ( stock::writer ( ).add ( word ).add ( " takes a key, a word like menu.resume" ).get ( ) );

		return false;

	}

	for ( const language_string& one : out.strings ) {

		if ( one.key == key ) {

			problem = stock::text ( stock::writer ( ).add ( "the key " ).add ( key ).add ( " is given twice" ).get ( ) );

			return false;

		}

	}

	language_string made;

	made.key = stock::text ( key );

	if ( stock::equal ( word, "string" ) ) {

		if ( count != 3 || !third || third->kind != stock::lines_kind::TEXT ) {

			problem = stock::text ( "string takes a key and its text in quotes" );

			return false;

		}

		made.forms [ PLURALS_OTHER ] = stock::text ( stock::lines_letters ( document, third ), third->text_size );
		out.strings.push ( stock::move ( made ) );

		return true;

	}

	bool other = false;

	made.counted = true;

	if ( count < 4 || count % 2 != 0 ) {

		problem = stock::text ( "plural takes a key and pairs of a form and its text, as in one \"{0} life\" other \"{0} lives\"" );

		return false;

	}

	for ( int32_t at = 2; at + 1 < count; at += 2 ) {

		const stock::lines_token* named = stock::lines_token_at ( document, line, at );
		const stock::lines_token* said = stock::lines_token_at ( document, line, at + 1 );
		int32_t form = named && named->kind == stock::lines_kind::WORD ? plurals_named ( stock::lines_letters ( document, named ) ) : -1;

		if ( form < 0 || !said || said->kind != stock::lines_kind::TEXT ) {

			problem = stock::text ( "the forms of a plural are zero, one, two, few, many and other, each followed by its text in quotes" );

			return false;

		}

		made.forms [ form ] = stock::text ( stock::lines_letters ( document, said ), said->text_size );
		other = other || form == PLURALS_OTHER;

	}

	if ( !other ) {

		problem = stock::text ( "a plural needs its other form" );

		return false;

	}

	out.strings.push ( stock::move ( made ) );

	return true;

}

void gui::strings_sort ( language_table& table ) {

	stock::sort_stable ( table.strings, [ ] ( const language_string& a, const language_string& b ) {

		return a.key < b.key;

	} );

}

int32_t gui::strings_find ( const language_table& table, const char* key ) {

	if ( !key )
		return STRINGS_NONE;

	stock::text wanted ( key );
	int32_t low = 0;
	int32_t high = table.strings.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;
		const stock::text& at = table.strings [ middle ].key;

		if ( at == wanted )
			return middle;

		if ( at < wanted )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return STRINGS_NONE;

}

int32_t gui::strings_table ( const language_set& set, const char* code ) {

	for ( int32_t i = 0; code && i < set.tables.count ( ); i++ )
		if ( stock::equal_folded ( set.tables [ i ].code.get ( ), code ) )
			return i;

	return STRINGS_NONE;

}

bool gui::strings_pick ( language_set& set, const char* code ) {

	int32_t found = strings_table ( set, code );
	language_table made;

	if ( found == STRINGS_NONE && set.fallback >= 0 && set.fallback < set.tables.count ( ) && disguising_table ( set.tables [ set.fallback ], code, made ) ) {

		found = set.tables.count ( );
		set.tables.push ( stock::move ( made ) );

	}

	if ( found == STRINGS_NONE )
		return false;

	set.current = found;

	return true;

}

const gui::language_string* gui::strings_lookup ( language_set& set, const char* key, const language_table*& from ) {

	from = nullptr;

	if ( set.current >= 0 && set.current < set.tables.count ( ) ) {

		const language_table& table = set.tables [ set.current ];
		int32_t found = strings_find ( table, key );

		if ( found != STRINGS_NONE ) {

			from = &table;

			return &table.strings [ found ];

		}

	}

	strings_note_missing ( set, key );

	if ( set.fallback >= 0 && set.fallback < set.tables.count ( ) && set.fallback != set.current ) {

		const language_table& table = set.tables [ set.fallback ];
		int32_t found = strings_find ( table, key );

		if ( found != STRINGS_NONE ) {

			from = &table;

			return &table.strings [ found ];

		}

	}

	return nullptr;

}

void gui::strings_note_missing ( language_set& set, const char* key ) {

	if ( !key || set.missing.count ( ) >= STRINGS_MISSING_MOST )
		return;

	for ( const stock::text& one : set.missing )
		if ( one == key )
			return;

	set.missing.push ( stock::text ( key ) );

}

void gui::strings_say ( language_set& set, const char* key, const lathe::ui_argument* given, int32_t count, bool counted, int64_t amount, stock::writer& out ) {

	const language_table* from = nullptr;
	const language_string* found = strings_lookup ( set, key, from );

	if ( !found || !from ) {

		out.add ( key ? key : "" );

		return;

	}

	int32_t form = PLURALS_OTHER;

	if ( counted && found->counted ) {

		form = plurals_form ( from->rule, amount );

		if ( found->forms [ form ].empty ( ) )
			form = PLURALS_OTHER;

	}

	strings_fill ( found->forms [ form ], given, count, out );

}

void gui::strings_fill ( const stock::text& pattern, const lathe::ui_argument* given, int32_t count, stock::writer& out ) {

	const char* letters = pattern.get ( );
	int32_t size = pattern.size ( );

	for ( int32_t i = 0; i < size; i++ ) {

		char letter = letters [ i ];

		if ( letter == '{' && i + 1 < size && letters [ i + 1 ] == '{' ) {

			out.letter ( '{' );
			i++;

			continue;

		}

		if ( letter == '}' && i + 1 < size && letters [ i + 1 ] == '}' ) {

			out.letter ( '}' );
			i++;

			continue;

		}

		if ( letter == '{' && i + 2 < size && letters [ i + 1 ] >= '0' && letters [ i + 1 ] <= '9' && letters [ i + 2 ] == '}' ) {

			int32_t which = letters [ i + 1 ] - '0';

			if ( given && which < count ) {

				const lathe::ui_argument& one = given [ which ];

				if ( one.words )
					out.add ( one.words );
				else if ( one.whole )
					out.number ( static_cast < int64_t > ( one.number ) );
				else
					out.real ( one.number );

			}

			i += 2;

			continue;

		}

		out.letter ( letter );

	}

}