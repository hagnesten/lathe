#include "gui/languages/trading/po/po.h"
#include "gui/languages/trading/formulas/formulas.h"

void gui::po_write ( const language_table& from, const language_table& to, stock::writer& out ) {

	int32_t order [ PLURALS_FORMS ] = { };
	int32_t forms = formulas_forms ( to.rule, order );

	out.add ( "msgid \"\"\nmsgstr \"\"\n" );
	out.add ( "\"MIME-Version: 1.0\\n\"\n\"Content-Type: text/plain; charset=UTF-8\\n\"\n\"Content-Transfer-Encoding: 8bit\\n\"\n" );
	out.add ( "\"Language: " ).add ( to.code ).add ( "\\n\"\n" );
	out.add ( "\"Plural-Forms: nplurals=" ).number ( forms ).add ( "; plural=(" ).add ( formulas_rules [ to.rule ] ).add ( ");\\n\"\n" );

	for ( const language_string& one : from.strings ) {

		int32_t found = strings_find ( to, one.key.get ( ) );
		const language_string* said = found == STRINGS_NONE ? nullptr : &to.strings [ found ];

		out.letter ( '\n' );
		po_words ( out, "msgctxt", one.key );

		if ( !one.counted ) {

			po_words ( out, "msgid", one.forms [ PLURALS_OTHER ] );
			po_words ( out, "msgstr", said ? said->forms [ PLURALS_OTHER ] : stock::text ( ) );

			continue;

		}

		po_words ( out, "msgid", one.forms [ one.forms [ PLURALS_ONE ].empty ( ) ? PLURALS_OTHER : PLURALS_ONE ] );
		po_words ( out, "msgid_plural", one.forms [ PLURALS_OTHER ] );

		for ( int32_t i = 0; i < forms; i++ ) {

			const stock::text field = stock::writer ( ).add ( "msgstr[" ).number ( i ).letter ( ']' ).take ( );

			po_words ( out, field.get ( ), said ? said->forms [ order [ i ] ] : stock::text ( ) );

		}

	}

}

void gui::po_words ( stock::writer& out, const char* field, const stock::text& words ) {

	out.add ( field ).add ( " \"" );

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		char letter = words [ i ];

		if ( letter == '\n' )
			out.add ( "\\n" );
		else if ( letter == '\r' )
			out.add ( "\\r" );
		else if ( letter == '\t' )
			out.add ( "\\t" );
		else if ( letter == '"' || letter == '\\' )
			out.letter ( '\\' ).letter ( letter );
		else
			out.letter ( letter );

	}

	out.add ( "\"\n" );

}

bool gui::po_read ( const char* letters, int32_t size, trade_file& out, stock::text& why ) {

	po_reader reader;
	trade_file made;
	bool marked = size >= 3 && letters [ 0 ] == '\xEF' && letters [ 1 ] == '\xBB' && letters [ 2 ] == '\xBF';

	reader.letters = letters;
	reader.size = size;
	reader.at = marked ? 3 : 0;
	reader.into = &made;

	while ( reader.at < size ) {

		int32_t from = reader.at;
		stock::text problem;

		while ( reader.at < size && letters [ reader.at ] != '\n' )
			reader.at++;

		int32_t end = reader.at;

		while ( end > from && ( letters [ end - 1 ] == '\r' || letters [ end - 1 ] == ' ' || letters [ end - 1 ] == '\t' ) )
			end--;

		while ( from < end && ( letters [ from ] == ' ' || letters [ from ] == '\t' ) )
			from++;

		reader.at++;
		reader.line++;

		if ( po_line ( reader, stock::text ( letters + from, end - from ), problem ) )
			continue;

		why = stock::writer ( ).add ( "line " ).number ( reader.line ).add ( ": " ).add ( problem ).take ( );

		return false;

	}

	po_keep ( reader );
	out = stock::move ( made );

	return true;

}

bool gui::po_line ( po_reader& reader, const stock::text& line, stock::text& problem ) {

	po_entry& entry = reader.entry;

	if ( line.empty ( ) )
		return true;

	if ( line [ 0 ] == '#' ) {

		if ( entry.field == po_field::SAID )
			po_keep ( reader );

		if ( line.starts ( "#," ) && line.find ( "fuzzy" ) >= 0 )
			entry.unsure = true;

		return true;

	}

	int32_t quote = line.find ( "\"" );

	if ( quote < 0 ) {

		problem = stock::text ( "a line of a PO file is a comment, or holds words in quotes" );

		return false;

	}

	bool context = line.starts ( "msgctxt" );
	bool sources = line.starts ( "msgid_plural" );
	bool source = !sources && line.starts ( "msgid" );
	bool said = line.starts ( "msgstr" );

	if ( quote > 0 && !context && !sources && !source && !said ) {

		problem = stock::text ( "the fields of a PO file are msgctxt, msgid, msgid_plural and msgstr" );

		return false;

	}

	if ( ( context || source ) && entry.field == po_field::SAID )
		po_keep ( reader );

	if ( context )
		entry.field = po_field::CONTEXT;
	else if ( sources )
		entry.field = po_field::SOURCES;
	else if ( source )
		entry.field = po_field::SOURCE;
	else if ( said )
		entry.field = po_field::SAID;

	entry.sourced = entry.sourced || source;
	entry.counted = entry.counted || sources;

	if ( said ) {

		bool numbered = line.size ( ) > 8 && line [ 6 ] == '[' && line [ 8 ] == ']';

		entry.form = numbered ? line [ 7 ] - '0' : 0;

		if ( !entry.sourced || entry.form < 0 || entry.form >= PO_FORMS_MOST ) {

			problem = stock::text ( entry.sourced ? "msgstr has a form from 0 to 7" : "msgstr comes after its msgid" );

			return false;

		}

	}

	stock::writer unused;

	switch ( entry.field ) {

		case po_field::CONTEXT: return po_quoted ( line, quote, entry.context, problem );
		case po_field::SOURCE: return po_quoted ( line, quote, entry.source, problem );
		case po_field::SOURCES: return po_quoted ( line, quote, unused, problem );
		case po_field::SAID: return po_quoted ( line, quote, entry.said [ entry.form ], problem );
		default: break;

	}

	problem = stock::text ( "words in quotes come after msgctxt, msgid or msgstr" );

	return false;

}

bool gui::po_quoted ( const stock::text& line, int32_t from, stock::writer& out, stock::text& problem ) {

	for ( int32_t i = from + 1; i < line.size ( ); i++ ) {

		char letter = line [ i ];

		if ( letter == '"' ) {

			if ( i + 1 == line.size ( ) )
				return true;

			break;

		}

		if ( letter != '\\' || i + 1 >= line.size ( ) ) {

			out.letter ( letter );

			continue;

		}

		letter = line [ ++i ];
		out.letter ( letter == 'n' ? '\n' : letter == 't' ? '\t' : letter == 'r' ? '\r' : letter );

	}

	problem = stock::text ( "the words end with a quote, and nothing follows it" );

	return false;

}

void gui::po_keep ( po_reader& reader ) {

	po_entry entry = stock::move ( reader.entry );

	reader.entry = po_entry ( );

	if ( !entry.sourced )
		return;

	if ( entry.source.size ( ) == 0 && entry.context.size ( ) == 0 ) {

		po_header ( reader, entry.said [ 0 ].take ( ) );

		return;

	}

	trade_unit made;
	bool found = false;

	made.said.key = entry.context.take ( );
	made.said.counted = entry.counted;
	made.source = entry.source.take ( );

	for ( int32_t i = 0; i < ( entry.counted ? PO_FORMS_MOST : 1 ); i++ ) {

		stock::text words = entry.said [ i ].take ( );
		int32_t form = entry.counted ? formulas_form ( reader.formula.get ( ), reader.formula.size ( ), reader.rule, i ) : PLURALS_OTHER;

		if ( words.empty ( ) || form < 0 )
			continue;

		made.said.forms [ form ] = words;
		found = true;

	}

	if ( !entry.unsure && found )
		reader.into->units.push ( stock::move ( made ) );

}

void gui::po_header ( po_reader& reader, const stock::text& words ) {

	stock::text forms = po_header_value ( words, "Plural-Forms:" );
	int32_t from = forms.find ( "plural=" , forms.find ( ";" ) + 1 );
	int32_t end = from < 0 ? -1 : forms.find ( ";", from );

	reader.into->code = po_header_value ( words, "Language:" );

	for ( int32_t i = 0; i < reader.into->code.size ( ); i++ )
		if ( reader.into->code [ i ] == '_' )
			reader.into->code = stock::writer ( ).add ( reader.into->code.part ( 0, i ) ).letter ( '-' ).add ( reader.into->code.part ( i + 1, reader.into->code.size ( ) - i - 1 ) ).take ( );

	reader.rule = plurals_rule ( reader.into->code.get ( ) );
	reader.formula = from < 0 ? stock::text ( formulas_rules [ reader.rule ] ) : forms.part ( from + 7, ( end < 0 ? forms.size ( ) : end ) - from - 7 );

}

stock::text gui::po_header_value ( const stock::text& words, const char* name ) {

	int32_t from = words.find ( name );

	if ( from < 0 )
		return stock::text ( );

	from += stock::length ( name );

	while ( from < words.size ( ) && words [ from ] == ' ' )
		from++;

	int32_t end = words.find ( "\n", from );

	return words.part ( from, ( end < 0 ? words.size ( ) : end ) - from );

}