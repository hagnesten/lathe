#include "tests/xml_tests/xml_tests.h"
#include "stock/formats/xml/xml.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

bool tests::xml_reads ( const char* letters ) {

	stock::xml_document document;

	return stock::xml_read ( letters, stock::length ( letters ), document );

}

void tests::xml_reads_elements_attributes_and_text ( check& report ) {

	const char* source = "\xEF\xBB\xBF<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n<!-- a map -->\n<!DOCTYPE map SYSTEM \"map.dtd\">\n<map width='16' name=\"a &amp; b\" note=\"two\nlines\">\n  <layer id=\"1\">fish &lt;&gt; &#65;&#x42; \xC3\xA9<![CDATA[<raw> & ]]>end</layer>\n  <?tool keep this?>\n  <layer id=\"2\"/>\n  <object/><layer id=\"3\">x<!-- skip -->y</layer>\n</map>\n<!-- after -->\n";
	stock::xml_document document;

	if ( !report.expect ( stock::xml_read ( source, stock::length ( source ), document ), document.problem.get ( ) ) )
		return;

	report.expect ( stock::equal ( stock::xml_name_of ( document, 0 ), "map" ) && document.nodes [ 0 ].count == 4, "the root holds four elements and no blank text" );
	report.expect ( stock::equal ( stock::xml_attribute_of ( document, 0, "width" ), "16" ) && stock::equal ( stock::xml_attribute_of ( document, 0, "name" ), "a & b" ) && stock::xml_attribute_of ( document, 0, "height" ) == nullptr, "attributes in either quote, with entities" );
	report.expect ( stock::equal ( stock::xml_attribute_of ( document, 0, "note" ), "two lines" ), "line ends in attributes become spaces" );

	int32_t layer = stock::xml_child ( document, 0, "layer" );
	int32_t second = stock::xml_next_named ( document, layer );
	int32_t third = stock::xml_next_named ( document, second );
	stock::writer inner;

	stock::xml_inner_text ( document, layer, inner );
	report.expect ( stock::equal ( inner.get ( ), "fish <> AB \xC3\xA9<raw> & end" ), "text with entities, character references and CDATA joined into one" );
	report.expect ( stock::equal ( stock::xml_attribute_of ( document, second, "id" ), "2" ) && document.nodes [ second ].count == 0 && stock::xml_next_named ( document, third ) == XML_NO_NODE, "empty elements, and walking siblings by name" );

	stock::writer joined;

	stock::xml_inner_text ( document, third, joined );
	report.expect ( stock::equal ( joined.get ( ), "xy" ) && document.nodes [ third ].count == 1, "a comment inside text leaves one text" );
	report.expect ( stock::equal ( stock::xml_name_of ( document, stock::xml_child ( document, 0, nullptr ) ), "layer" ) && stock::xml_child ( document, 0, "missing" ) == XML_NO_NODE, "children by name or the first of any" );
	report.expect ( document.nodes [ 0 ].line == 4 && document.nodes [ layer ].line == 6, "elements know their lines" );

	stock::xml_options keep;
	const char* spaced = "<a> <b/> </a>";

	keep.keep_blank_text = true;
	report.expect ( stock::xml_read ( spaced, stock::length ( spaced ), document, keep ) && document.nodes [ 0 ].count == 3, "blank text is kept when asked for" );

	const char* lines = "<a>1\r\n2\r3</a>";
	stock::writer text;

	report.expect ( stock::xml_read ( lines, stock::length ( lines ), document ), "line ends in text read" );
	stock::xml_inner_text ( document, 0, text );
	report.expect ( stock::equal ( text.get ( ), "1\n2\n3" ), "and become line feeds" );

}

void tests::xml_refuses_what_is_not_well_formed ( check& report ) {

	const char* wrong [ 32 ] = {

		"", "  ", "text", "<a>", "<a></b>", "<a></a><b></b>", "<a/>tail", "x<a/>", "<a b=1/>", "<a b='1' b='2'/>", "<a b=\"<\"/>", "<a b/>", "<a>&nbsp;</a>", "<a>&#0;</a>", "<a>&#xD800;</a>", "<a>&#x110000;</a>", "<a>&amp</a>", "<!-- a -- b --><a/>", "<a>]]></a>", "<1a/>", "<a></a >x", "<!DOCTYPE a [ <!ENTITY e \"x\"> ]><a>&e;</a>", "<a>\x01</a>", "<a>\xFF</a>", "<a b='1'c='2'/>", "<a><![CDATA[x</a>", "<a><!-- x</a>", " <?xml version=\"1.0\"?><a/>", "<a><?xml x?></a>", "<a></a", "<a x='\xC3'/>", "<!DOCTYPE a><!DOCTYPE a><a/>"

	};

	bool none = true;
	stock::writer passed;

	for ( const char* one : wrong ) {

		if ( xml_reads ( one ) ) {

			none = false;
			passed.add ( one ).add ( "  " );

		}

	}

	report.expect ( none, none ? "every form that is not well formed is refused" : passed.get ( ) );

	stock::writer deep;

	for ( int32_t i = 0; i < XML_DEPTH_MOST + 1; i++ )
		deep.add ( "<a>" );

	for ( int32_t i = 0; i < XML_DEPTH_MOST + 1; i++ )
		deep.add ( "</a>" );

	report.expect ( !xml_reads ( deep.get ( ) ), "elements past the depth limit" );

}

void tests::xml_writes_and_reads_back ( check& report ) {

	stock::xml_writer pretty;

	pretty.pretty = true;
	stock::xml_declaration ( pretty );
	stock::xml_begin ( pretty, "scene" );
	stock::xml_write_attribute ( pretty, "name", "a \"quoted\" <name>" );
	stock::xml_begin ( pretty, "entity" );
	stock::xml_write_attribute ( pretty, "id", "1" );
	stock::xml_end ( pretty );
	stock::xml_begin ( pretty, "note" );
	stock::xml_write_text ( pretty, "fish & chips < 3" );
	stock::xml_end ( pretty );
	stock::xml_begin ( pretty, "group" );
	stock::xml_begin ( pretty, "entity" );
	stock::xml_end ( pretty );
	stock::xml_end ( pretty );
	stock::xml_end ( pretty );

	const char* wanted = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<scene name=\"a &quot;quoted&quot; &lt;name&gt;\">\n  <entity id=\"1\"/>\n  <note>fish &amp; chips &lt; 3</note>\n  <group>\n    <entity/>\n  </group>\n</scene>";

	report.same ( stock::text ( pretty.out.get ( ) ), wanted, "pretty output indents elements and keeps text inline" );

	stock::xml_document document;

	report.expect ( stock::xml_read ( pretty.out.get ( ), pretty.out.size ( ), document ), "and reads back" );
	report.expect ( stock::equal ( stock::xml_attribute_of ( document, 0, "name" ), "a \"quoted\" <name>" ), "with escaped attributes" );

	stock::writer text;

	stock::xml_inner_text ( document, stock::xml_child ( document, 0, "note" ), text );
	report.expect ( stock::equal ( text.get ( ), "fish & chips < 3" ), "and escaped text" );

	stock::xml_writer compact;

	stock::xml_begin ( compact, "a" );
	stock::xml_write_attribute ( compact, "t", "tab\there\nline" );
	stock::xml_write_text ( compact, "x" );
	stock::xml_begin ( compact, "b" );
	stock::xml_end ( compact );
	stock::xml_end ( compact );
	report.same ( stock::text ( compact.out.get ( ) ), "<a t=\"tab&#9;here&#10;line\">x<b/></a>", "compact output keeps tabs and line ends in attributes as references" );
	report.expect ( stock::xml_read ( compact.out.get ( ), compact.out.size ( ), document ) && stock::equal ( stock::xml_attribute_of ( document, 0, "t" ), "tab\there\nline" ), "so they survive the trip" );

}

void tests::xml_reports_where_it_failed ( check& report ) {

	stock::xml_document document;
	const char* broken = "<map>\n  <layer>\n  </lair>\n</map>";

	report.expect ( !stock::xml_read ( broken, stock::length ( broken ), document ), "a mismatched end tag is refused" );
	report.expect ( document.line == 3 && document.column == 3 && document.problem == "an end tag does not match its start tag", "with its line, column and reason" );
	report.expect ( document.nodes.empty ( ) && document.letters.empty ( ), "and nothing half read is kept" );

}

void tests::xml_survives_damaged_input ( check& report ) {

	const char* source = "<?xml version=\"1.0\"?><a x='1' y=\"&lt;2\"><b>t&amp;u<![CDATA[v]]></b><!--c--><d/>&#x41;</a>";
	int32_t size = stock::length ( source );
	stock::random_state random = stock::random_seeded ( 23 );
	stock::list < char > copy;
	stock::xml_document document;
	int32_t read = 0;
	bool sane = true;

	for ( int32_t round = 0; round < 20000 && sane; round++ ) {

		copy.clear ( );
		copy.add ( source, size );

		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( random, 2 ) );

		for ( int32_t i = 0; i < changes; i++ )
			copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size ) ) ) ] = static_cast < char > ( stock::random_next ( random ) );

		int32_t cut = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size + 1 ) ) );

		if ( stock::xml_read ( copy.data ( ), cut, document ) )
			read++;
		else
			sane = !document.problem.empty ( ) && document.line >= 1;

	}

	report.expect ( sane, "damaged and cut documents are refused with a reason" );
	report.expect ( read > 0, "and some damage still leaves a well-formed document" );

}

void tests::xml_tests ( suite& into ) {

	into.add ( "xml_reads_elements_attributes_and_text", xml_reads_elements_attributes_and_text );
	into.add ( "xml_refuses_what_is_not_well_formed", xml_refuses_what_is_not_well_formed );
	into.add ( "xml_writes_and_reads_back", xml_writes_and_reads_back );
	into.add ( "xml_reports_where_it_failed", xml_reports_where_it_failed );
	into.add ( "xml_survives_damaged_input", xml_survives_damaged_input );

}