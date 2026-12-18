#include "tests/json_tests/json_tests.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::json_reads ( const char* letters, const stock::json_options& options ) {

	stock::json_document document;

	return stock::json_read ( letters, stock::length ( letters ), document, options );

}

void tests::json_reads_every_kind_of_value ( check& report ) {

	const char* source = "{ \"name\": \"Ember\", \"ticks\": 60, \"scale\": -1.5e2, \"on\": true, \"off\": false, \"none\": null,\n  \"list\": [ 1, [ 2, 3 ], { \"deep\": \"\\u00e9\\ud83d\\ude00\\n\" } ], \"empty\": {}, \"big\": 9007199254740993 }";
	stock::json_document document;

	if ( !report.expect ( stock::json_read ( source, stock::length ( source ), document ), document.problem.get ( ) ) )
		return;

	report.expect ( stock::json_kind_of ( document, 0 ) == stock::json_kind::OBJECT && stock::json_at ( document, 0 )->count == 9, "the root object holds nine members" );
	report.expect ( stock::equal ( stock::json_text_of ( document, stock::json_member ( document, 0, "name" ) ), "Ember" ), "text values" );
	report.same ( stock::json_integer_of ( document, stock::json_member ( document, 0, "ticks" ), -1 ), 60, "whole numbers" );
	report.expect ( stock::json_number_of ( document, stock::json_member ( document, 0, "scale" ), 0.0 ) == -150.0 && stock::json_integer_of ( document, stock::json_member ( document, 0, "scale" ), 7 ) == 7, "numbers with exponents are not whole" );
	report.expect ( stock::json_truth_of ( document, stock::json_member ( document, 0, "on" ), false ) && !stock::json_truth_of ( document, stock::json_member ( document, 0, "off" ), true ), "truths" );
	report.expect ( stock::json_kind_of ( document, stock::json_member ( document, 0, "none" ) ) == stock::json_kind::NOTHING && stock::json_member ( document, 0, "missing" ) == JSON_NO_NODE, "null, and missing members" );

	int32_t list = stock::json_member ( document, 0, "list" );
	int32_t inner = stock::json_item ( document, list, 1 );
	int32_t deep = stock::json_member ( document, stock::json_item ( document, list, 2 ), "deep" );

	report.expect ( stock::json_at ( document, list )->count == 3 && stock::json_integer_of ( document, stock::json_item ( document, inner, 1 ), 0 ) == 3 && stock::json_item ( document, list, 3 ) == JSON_NO_NODE, "lists in lists" );
	report.expect ( stock::equal ( stock::json_text_of ( document, deep ), "\xC3\xA9\xF0\x9F\x98\x80\n" ), "escapes become UTF-8, surrogate pairs joined" );
	report.expect ( stock::json_kind_of ( document, stock::json_member ( document, 0, "empty" ) ) == stock::json_kind::OBJECT && stock::json_at ( document, stock::json_member ( document, 0, "empty" ) )->count == 0, "empty objects" );
	report.expect ( stock::json_integer_of ( document, stock::json_member ( document, 0, "big" ), 0 ) == 9007199254740993ll && stock::json_number_of ( document, stock::json_member ( document, 0, "big" ), 0.0 ) == 9007199254740992.0, "whole numbers past 2^53 stay exact beside their rounded double" );
	report.expect ( stock::equal ( stock::json_key_of ( document, stock::json_member ( document, 0, "on" ) ), "on" ) && stock::json_key_of ( document, 0 ) == nullptr, "members know their names" );

	const char* twice = "{ \"a\": 1, \"a\": 2 }";

	report.expect ( stock::json_read ( twice, stock::length ( twice ), document ) && stock::json_integer_of ( document, stock::json_member ( document, 0, "a" ), 0 ) == 2, "a repeated name finds the last" );

}

void tests::json_accepts_what_the_standard_allows ( check& report ) {

	const char* fine [ 24 ] = {

		"0", "-0", "1", "-1", "123", "1.5", "-0.25", "1e3", "1E+3", "1e-3", "2.5E-3", "\"\"", "\" \"", "[]", "{}", " \t\r\n[ 1 , 2 ] \n", "\"\\\"\\\\\\/\\b\\f\\n\\r\\t\"", "\"\\u0000\"", "\"\xE6\x97\xA5\xE6\x9C\xAC\"", "[[[[[[[[[[1]]]]]]]]]]", "{\"\":0}", "\"\xEF\xBF\xBD\"", "\xEF\xBB\xBF{}", "1.7976931348623157e308"

	};

	bool all = true;
	stock::writer failed;

	for ( const char* one : fine ) {

		if ( !json_reads ( one ) ) {

			all = false;
			failed.add ( one ).add ( "  " );

		}

	}

	report.expect ( all, all ? "every allowed form reads" : failed.get ( ) );

	stock::writer deep;

	deep.repeat ( '[', JSON_DEPTH_MOST ).repeat ( ']', JSON_DEPTH_MOST );
	report.expect ( json_reads ( deep.get ( ) ), "lists nest to the depth limit" );
	deep.clear ( );
	deep.repeat ( '[', JSON_DEPTH_MOST + 1 ).repeat ( ']', JSON_DEPTH_MOST + 1 );
	report.expect ( !json_reads ( deep.get ( ) ), "and no deeper" );

}

void tests::json_refuses_what_the_standard_refuses ( check& report ) {

	const char* wrong [ 44 ] = {

		"", " ", "01", "-01", "1.", ".5", "+1", "-", "1e", "1e+", "0x10", "NaN", "Infinity", "-Infinity", "1e400", "tru", "nul", "falsey", "True", "[1,]", "[,1]", "[1 2]", "{\"a\":1,}", "{\"a\" 1}", "{a:1}", "{'a':1}", "{\"a\":}", "[", "]", "{} {}", "\"abc", "\"\\x\"", "\"\\u12\"", "\"\\ud800\"", "\"\\udc00\"", "\"\\ud800\\u0041\"", "\"a\tb\"", "\"\xC3\"", "\"\xED\xA0\x80\"", "\"\xFF\"", "// note\n1", "/* note */ 1", "[1] x", "{\"a\":1 \"b\":2}"

	};

	bool none = true;
	stock::writer passed;

	for ( const char* one : wrong ) {

		if ( json_reads ( one ) ) {

			none = false;
			passed.add ( one ).add ( "  " );

		}

	}

	report.expect ( none, none ? "every refused form is refused" : passed.get ( ) );

	stock::json_document document;
	const char zero [ 4 ] = { '[', '1', 0, ']' };

	report.expect ( !stock::json_read ( zero, 4, document ) && !stock::json_read ( nullptr, 10, document ), "a zero byte or no text is refused" );

}

void tests::json_options_allow_comments_and_trailing_commas ( check& report ) {

	stock::json_options loose;

	loose.comments = true;
	loose.trailing_commas = true;

	const char* config = "// settings\n{\n  \"volume\": 0.8, /* loud enough */\n  \"keys\": [ \"a\", \"b\", ],\n}\n// end";

	report.expect ( json_reads ( config, loose ), "comments and trailing commas read when asked for" );
	report.expect ( !json_reads ( config ), "and not otherwise" );
	report.expect ( !json_reads ( "/* never closed", loose ) && !json_reads ( "[1,,]", loose ) && !json_reads ( "[,]", loose ), "a comment must close and a comma needs an item before it" );

	stock::json_options shallow;

	shallow.depth_most = 2;
	report.expect ( json_reads ( "[[1]]", shallow ) && !json_reads ( "[[[1]]]", shallow ), "the depth limit can be lowered" );

}

void tests::json_writes_and_reads_back ( check& report ) {

	stock::json_writer compact;

	stock::json_begin_object ( compact );
	stock::json_key ( compact, "name" );
	stock::json_write_text ( compact, "line\n\"quoted\"\x01" );
	stock::json_key ( compact, "values" );
	stock::json_begin_list ( compact );
	stock::json_write_integer ( compact, -42 );
	stock::json_write_number ( compact, 0.1 );
	stock::json_write_number ( compact, stock::double_nan );
	stock::json_write_truth ( compact, true );
	stock::json_write_nothing ( compact );
	stock::json_begin_object ( compact );
	stock::json_end ( compact );
	stock::json_end ( compact );
	stock::json_end ( compact );
	report.same ( stock::text ( compact.out.get ( ) ), "{\"name\":\"line\\n\\\"quoted\\\"\\u0001\",\"values\":[-42,0.1,null,true,null,{}]}", "compact output" );

	stock::json_writer pretty;

	pretty.pretty = true;
	stock::json_begin_object ( pretty );
	stock::json_key ( pretty, "a" );
	stock::json_write_integer ( pretty, 1 );
	stock::json_key ( pretty, "b" );
	stock::json_begin_list ( pretty );
	stock::json_write_integer ( pretty, 2 );
	stock::json_write_integer ( pretty, 3 );
	stock::json_end ( pretty );
	stock::json_key ( pretty, "c" );
	stock::json_begin_list ( pretty );
	stock::json_end ( pretty );
	stock::json_end ( pretty );
	report.same ( stock::text ( pretty.out.get ( ) ), "{\n  \"a\": 1,\n  \"b\": [\n    2,\n    3\n  ],\n  \"c\": []\n}", "pretty output, two spaces deep" );

	stock::json_document document;
	stock::json_writer again;

	report.expect ( stock::json_read ( compact.out.get ( ), compact.out.size ( ), document ), "compact output reads back" );
	stock::json_write_node ( again, document, 0 );
	report.same ( stock::text ( again.out.get ( ) ), compact.out.get ( ), "and writes out the same" );

	stock::random_state random = stock::random_seeded ( 99 );
	stock::json_writer numbers;
	stock::list < double > made;

	stock::json_begin_list ( numbers );

	for ( int32_t i = 0; i < 2000; i++ ) {

		uint64_t bits = ( static_cast < uint64_t > ( stock::random_next ( random ) ) << 32 ) | stock::random_next ( random );
		double value = stock::double_from_bits ( bits );

		if ( !stock::is_finite ( value ) )
			value = static_cast < double > ( i ) * 0.1;

		made.push ( value );
		stock::json_write_number ( numbers, value );

	}

	stock::json_end ( numbers );

	bool exact = stock::json_read ( numbers.out.get ( ), numbers.out.size ( ), document );

	for ( int32_t i = 0; i < made.count ( ) && exact; i++ ) {

		double back = stock::json_number_of ( document, stock::json_item ( document, 0, i ), stock::double_nan );

		exact = stock::double_bits ( back ) == stock::double_bits ( made [ i ] ) || ( back == 0.0 && made [ i ] == 0.0 );

	}

	report.expect ( exact, "two thousand random doubles come back with the same bits" );

}

void tests::json_reports_where_it_failed ( check& report ) {

	stock::json_document document;
	const char* broken = "{\n  \"a\": 1,\n  \"b\": [ 1, 2 x ]\n}";

	report.expect ( !stock::json_read ( broken, stock::length ( broken ), document ), "a broken document is refused" );
	report.expect ( document.line == 3 && document.column == 15 && document.problem == "list items need a comma between them", "with the line, column and reason" );
	report.expect ( document.nodes.empty ( ) && document.letters.empty ( ), "and nothing half read is kept" );

}

void tests::json_survives_damaged_input ( check& report ) {

	const char* source = "{\"name\":\"\\u00e9mber\",\"list\":[1,2.5e-3,true,null,{\"x\":[\"\\ud83d\\ude00\"]}],\"n\":-0}";
	int32_t size = stock::length ( source );
	stock::random_state random = stock::random_seeded ( 17 );
	stock::list < char > copy;
	stock::json_document document;
	int32_t read = 0;
	bool sane = true;

	for ( int32_t round = 0; round < 20000 && sane; round++ ) {

		copy.clear ( );
		copy.add ( source, size );

		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( random, 3 ) );

		for ( int32_t i = 0; i < changes; i++ )
			copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size ) ) ) ] = static_cast < char > ( stock::random_next ( random ) );

		int32_t cut = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size + 1 ) ) );

		if ( stock::json_read ( copy.data ( ), cut, document ) )
			read++;
		else
			sane = !document.problem.empty ( ) && document.line >= 1 && document.column >= 1;

	}

	report.expect ( sane, "damaged and cut documents are refused with a reason, never read outside" );
	report.expect ( read > 0, "and some damage still leaves valid JSON" );

}

void tests::json_tests ( suite& into ) {

	into.add ( "json_reads_every_kind_of_value", json_reads_every_kind_of_value );
	into.add ( "json_accepts_what_the_standard_allows", json_accepts_what_the_standard_allows );
	into.add ( "json_refuses_what_the_standard_refuses", json_refuses_what_the_standard_refuses );
	into.add ( "json_options_allow_comments_and_trailing_commas", json_options_allow_comments_and_trailing_commas );
	into.add ( "json_writes_and_reads_back", json_writes_and_reads_back );
	into.add ( "json_reports_where_it_failed", json_reports_where_it_failed );
	into.add ( "json_survives_damaged_input", json_survives_damaged_input );

}