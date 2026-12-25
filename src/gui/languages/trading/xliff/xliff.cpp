#include "gui/languages/trading/xliff/xliff.h"
#include "gui/languages/trading/formulas/formulas.h"

void gui::xliff_write ( const language_table& from, const language_table& to, stock::writer& out ) {

	stock::xml_writer made;
	int32_t order [ PLURALS_FORMS ] = { };
	int32_t forms = formulas_forms ( to.rule, order );

	made.pretty = true;
	stock::xml_declaration ( made );
	stock::xml_begin ( made, "xliff" );
	stock::xml_write_attribute ( made, "version", "1.2" );
	stock::xml_write_attribute ( made, "xmlns", "urn:oasis:names:tc:xliff:document:1.2" );
	stock::xml_begin ( made, "file" );
	stock::xml_write_attribute ( made, "original", "strings" );
	stock::xml_write_attribute ( made, "datatype", "plaintext" );
	stock::xml_write_attribute ( made, "source-language", from.code.get ( ) );
	stock::xml_write_attribute ( made, "target-language", to.code.get ( ) );
	stock::xml_begin ( made, "body" );

	for ( const language_string& one : from.strings ) {

		int32_t found = strings_find ( to, one.key.get ( ) );
		const language_string* said = found == STRINGS_NONE ? nullptr : &to.strings [ found ];

		if ( !one.counted ) {

			xliff_unit ( made, one.key, one.forms [ PLURALS_OTHER ], said ? said->forms [ PLURALS_OTHER ] : stock::text ( ) );

			continue;

		}

		stock::xml_begin ( made, "group" );
		stock::xml_write_attribute ( made, "id", one.key.get ( ) );
		stock::xml_write_attribute ( made, "restype", "x-gettext-plurals" );

		for ( int32_t i = 0; i < forms; i++ ) {

			const stock::text& source = one.forms [ one.forms [ order [ i ] ].empty ( ) ? PLURALS_OTHER : order [ i ] ];

			xliff_unit ( made, xliff_id ( one.key, order [ i ] ), source, said ? said->forms [ order [ i ] ] : stock::text ( ) );

		}

		stock::xml_end ( made );

	}

	stock::xml_end ( made );
	stock::xml_end ( made );
	stock::xml_end ( made );
	out.add ( made.out.take ( ) );

}

void gui::xliff_unit ( stock::xml_writer& to, const stock::text& id, const stock::text& source, const stock::text& said ) {

	stock::xml_begin ( to, "trans-unit" );
	stock::xml_write_attribute ( to, "id", id.get ( ) );
	stock::xml_write_attribute ( to, "resname", id.get ( ) );
	stock::xml_write_attribute ( to, "xml:space", "preserve" );
	stock::xml_begin ( to, "source" );
	stock::xml_write_text ( to, source.get ( ), source.size ( ) );
	stock::xml_end ( to );

	if ( !said.empty ( ) ) {

		stock::xml_begin ( to, "target" );
		stock::xml_write_text ( to, said.get ( ), said.size ( ) );
		stock::xml_end ( to );

	}

	stock::xml_end ( to );

}

bool gui::xliff_read ( const char* letters, int32_t size, trade_file& out, stock::text& why ) {

	stock::xml_document document;
	stock::xml_options options;
	trade_file made;

	options.keep_blank_text = true;

	if ( !stock::xml_read ( letters, size, document, options ) ) {

		why = stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).take ( );

		return false;

	}

	if ( document.nodes.empty ( ) || !stock::equal ( stock::xml_name_of ( document, 0 ), "xliff" ) ) {

		why = stock::text ( "it is no XLIFF file; one starts with an xliff element" );

		return false;

	}

	const char* newer = stock::xml_attribute_of ( document, 0, "trgLang" );
	int32_t file = stock::xml_child ( document, 0, "file" );
	const char* older = file == XML_NO_NODE ? nullptr : stock::xml_attribute_of ( document, file, "target-language" );

	made.code = stock::text ( newer ? newer : older ? older : "" );
	xliff_walk ( document, 0, made );
	out = stock::move ( made );

	return true;

}

void gui::xliff_walk ( const stock::xml_document& document, int32_t node, trade_file& out ) {

	for ( int32_t at = document.nodes [ node ].first; at != XML_NO_NODE; at = document.nodes [ at ].next ) {

		if ( document.nodes [ at ].kind != stock::xml_kind::ELEMENT )
			continue;

		const char* name = stock::xml_name_of ( document, at );

		if ( stock::equal ( name, "trans-unit" ) || stock::equal ( name, "unit" ) )
			xliff_keep ( document, at, out );
		else
			xliff_walk ( document, at, out );

	}

}

void gui::xliff_keep ( const stock::xml_document& document, int32_t node, trade_file& out ) {

	const char* named = stock::xml_attribute_of ( document, node, "resname" );
	const char* titled = stock::xml_attribute_of ( document, node, "name" );
	const char* id = stock::xml_attribute_of ( document, node, "id" );
	int32_t source = xliff_part ( document, node, "source" );
	int32_t target = xliff_part ( document, node, "target" );
	stock::writer from;
	stock::writer said;
	stock::text key;

	if ( target == XML_NO_NODE )
		return;

	stock::xml_inner_text ( document, target, said );

	if ( source != XML_NO_NODE )
		stock::xml_inner_text ( document, source, from );

	int32_t form = xliff_form ( stock::text ( named ? named : titled ? titled : id ? id : "" ), key );

	if ( said.size ( ) == 0 || key.empty ( ) )
		return;

	int32_t at = -1;

	for ( int32_t i = out.units.count ( ) - 1; i >= 0 && at < 0 && form >= 0; i-- )
		if ( out.units [ i ].said.key == key )
			at = i;

	if ( at < 0 ) {

		at = out.units.count ( );
		out.units.emplace ( );
		out.units [ at ].said.key = key;
		out.units [ at ].said.counted = form >= 0;
		out.units [ at ].source = from.take ( );

	}

	out.units [ at ].said.forms [ form < 0 ? PLURALS_OTHER : form ] = said.take ( );

}

int32_t gui::xliff_part ( const stock::xml_document& document, int32_t node, const char* name ) {

	int32_t found = stock::xml_child ( document, node, name );
	int32_t segment = found == XML_NO_NODE ? stock::xml_child ( document, node, "segment" ) : XML_NO_NODE;

	return segment == XML_NO_NODE ? found : stock::xml_child ( document, segment, name );

}

stock::text gui::xliff_id ( const stock::text& key, int32_t form ) {

	return stock::writer ( ).add ( key ).letter ( '[' ).add ( plurals_name ( form ) ).letter ( ']' ).take ( );

}

int32_t gui::xliff_form ( const stock::text& id, stock::text& key ) {

	int32_t from = id.ends ( "]" ) ? id.find_last ( '[' ) : -1;
	int32_t form = from < 0 ? -1 : plurals_named ( id.part ( from + 1, id.size ( ) - from - 2 ).get ( ) );

	key = form < 0 ? id : id.part ( 0, from );

	return form;

}