#include "tests/lines_tests/lines_tests.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/random/random.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::lines_reads ( const char* letters ) {

	stock::lines_document document;

	return stock::lines_read ( letters, stock::length ( letters ), document );

}

void tests::lines_read_words_numbers_text_and_references ( check& report ) {

	const char* source = "# a scene\n\n@12 entity\r\n@12 name \"Player \\\"one\\\" \\u00e9\"  # the hero\n\t@12 position 1.5 -2 0 1e3\n@12 big 9007199254740993 -0\n@12 limits inf -inf nan\n@12 parent @0 art/hero.png space.ship_2:a-b\n";
	stock::lines_document document;

	if ( !report.expect ( stock::lines_read ( source, stock::length ( source ), document ), document.problem.get ( ) ) )
		return;

	report.same ( stock::lines_count ( document ), 6, "six lines of facts, comments and blank lines skipped" );
	report.expect ( stock::lines_token_at ( document, 0, 0 )->kind == stock::lines_kind::REFERENCE && stock::lines_token_at ( document, 0, 0 )->reference == 12 && stock::lines_word_is ( document, 0, 1, "entity" ), "references and words" );
	report.expect ( document.lines [ 1 ].number == 4 && stock::lines_tokens ( document, 1 ) == 3, "lines keep their numbers in the file and lose their comments" );
	report.expect ( stock::equal ( stock::lines_letters ( document, stock::lines_token_at ( document, 1, 2 ) ), "Player \"one\" \xC3\xA9" ), "text with escapes" );

	const stock::lines_token* x = stock::lines_token_at ( document, 2, 2 );
	const stock::lines_token* y = stock::lines_token_at ( document, 2, 3 );
	const stock::lines_token* e = stock::lines_token_at ( document, 2, 5 );

	report.expect ( x->number == 1.5 && !x->whole && y->whole && y->integer == -2 && e->number == 1000.0 && !e->whole, "numbers, whole or not" );
	report.expect ( stock::lines_token_at ( document, 3, 2 )->integer == 9007199254740993ll && stock::is_negative ( stock::lines_token_at ( document, 3, 3 )->number ), "whole numbers stay exact and -0 keeps its sign" );
	report.expect ( stock::lines_token_at ( document, 4, 2 )->number == stock::double_infinity && stock::lines_token_at ( document, 4, 3 )->number == -stock::double_infinity && stock::is_nan ( stock::lines_token_at ( document, 4, 4 )->number ), "infinities and nan" );
	report.expect ( stock::lines_token_at ( document, 5, 2 )->reference == 0 && stock::lines_word_is ( document, 5, 3, "art/hero.png" ) && stock::lines_word_is ( document, 5, 4, "space.ship_2:a-b" ), "words may hold dots, dashes, slashes and colons" );
	report.expect ( stock::lines_token_at ( document, 9, 0 ) == nullptr && stock::lines_token_at ( document, 0, 5 ) == nullptr, "tokens past the end are null" );

}

void tests::lines_refuse_broken_lines ( check& report ) {

	const char* wrong [ 18 ] = {

		"\"open", "\"a\\x\"", "\"\\ud800\"", "a\"b\"", "1a", "01", "1.", "-", "@", "@01", "@x", "@99999999999999999999", "\"tab\there\"", "\"\xFF\"", "$", "{", "1e400", "-infinity"

	};

	bool none = true;
	stock::writer passed;

	for ( const char* one : wrong ) {

		if ( lines_reads ( one ) ) {

			none = false;
			passed.add ( one ).add ( "  " );

		}

	}

	report.expect ( none, none ? "every broken token is refused" : passed.get ( ) );

	stock::lines_document document;
	const char* broken = "@1 entity\n@1 name \"ok\"\n@1 size 2x\n";

	report.expect ( !stock::lines_read ( broken, stock::length ( broken ), document ) && document.line == 3 && document.column == 10 && document.problem == "tokens need space between them", "with the line, column and reason" );
	report.expect ( document.tokens.empty ( ) && document.lines.empty ( ), "and nothing half read is kept" );

}

void tests::lines_write_and_read_back ( check& report ) {

	stock::lines_writer to;

	stock::lines_reference ( to, 7 );
	stock::lines_word ( to, "name" );
	stock::lines_text ( to, "say \"hi\"\n" );
	stock::lines_end ( to );
	stock::lines_reference ( to, 7 );
	stock::lines_word ( to, "position" );
	stock::lines_number ( to, 0.1 );
	stock::lines_number ( to, 0.1f );
	stock::lines_integer ( to, -3 );
	stock::lines_number ( to, -stock::double_infinity );
	stock::lines_end ( to );
	report.same ( stock::text ( to.out.get ( ) ), "@7 name \"say \\\"hi\\\"\\n\"\n@7 position 0.1 0.1 -3 -inf\n", "one fact per line, shortest numbers" );

	stock::random_state random = stock::random_seeded ( 61 );
	stock::lines_writer numbers;
	stock::list < double > doubles;
	stock::list < float > floats;

	for ( int32_t i = 0; i < 1000; i++ ) {

		uint64_t bits = ( static_cast < uint64_t > ( stock::random_next ( random ) ) << 32 ) | stock::random_next ( random );
		double wide = stock::double_from_bits ( bits );
		float narrow = stock::float_from_bits ( stock::random_next ( random ) );

		if ( stock::is_nan ( wide ) )
			wide = 1.0;

		if ( stock::is_nan ( narrow ) )
			narrow = 2.0f;

		doubles.push ( wide );
		floats.push ( narrow );
		stock::lines_number ( numbers, wide );
		stock::lines_number ( numbers, narrow );
		stock::lines_end ( numbers );

	}

	stock::lines_document document;
	bool exact = stock::lines_read ( numbers.out.get ( ), numbers.out.size ( ), document ) && stock::lines_count ( document ) == 1000;

	for ( int32_t i = 0; i < 1000 && exact; i++ ) {

		double wide = stock::lines_token_at ( document, i, 0 )->number;
		float narrow = static_cast < float > ( stock::lines_token_at ( document, i, 1 )->number );

		exact = stock::double_bits ( wide ) == stock::double_bits ( doubles [ i ] ) && stock::float_bits ( narrow ) == stock::float_bits ( floats [ i ] );

	}

	report.expect ( exact, "a thousand random doubles and floats come back with the same bits" );

}

void tests::lines_survive_damaged_input ( check& report ) {

	const char* source = "@1 entity\n@1 name \"\\u00e9 x\"\n@1 pos 1.5 -2e3 inf\n@2 parent @1 # note\n";
	int32_t size = stock::length ( source );
	stock::random_state random = stock::random_seeded ( 29 );
	stock::list < char > copy;
	stock::lines_document document;
	bool sane = true;

	for ( int32_t round = 0; round < 20000 && sane; round++ ) {

		copy.clear ( );
		copy.add ( source, size );
		copy [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size ) ) ) ] = static_cast < char > ( stock::random_next ( random ) );

		int32_t cut = static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( size + 1 ) ) );

		if ( !stock::lines_read ( copy.data ( ), cut, document ) )
			sane = !document.problem.empty ( ) && document.line >= 1 && document.column >= 1;

	}

	report.expect ( sane, "damaged and cut lines are read or refused with a reason" );

}

void tests::lines_know_a_file_by_its_first_line ( check& report ) {

	const char* wrong [ 6 ] = { "lathe project", "lathe project 1.5", "lathe project one", "lathe project \"3\"", "lathe project 3 4", "" };
	stock::lines_document document;

	stock::lines_read ( "# mine\nlathe project 3\n", 23, document );
	report.expect ( stock::lines_heads ( document, "project" ) && !stock::lines_heads ( document, "scene" ), "a file names its kind on its first line of facts" );
	report.same ( stock::lines_version ( document ), 3, "with its version after it" );

	for ( const char* letters : wrong ) {

		stock::lines_read ( letters, stock::length ( letters ), document );
		report.same ( stock::lines_version ( document ), 0, letters );

	}

	report.expect ( !stock::lines_heads ( document, "project" ), "an empty file is of no kind" );

}

void tests::lines_tests ( suite& into ) {

	into.add ( "lines_read_words_numbers_text_and_references", lines_read_words_numbers_text_and_references );
	into.add ( "lines_refuse_broken_lines", lines_refuse_broken_lines );
	into.add ( "lines_write_and_read_back", lines_write_and_read_back );
	into.add ( "lines_survive_damaged_input", lines_survive_damaged_input );
	into.add ( "lines_know_a_file_by_its_first_line", lines_know_a_file_by_its_first_line );

}