#include "tests/characters_tests/characters_tests.h"
#include "os/files/files/files.h"
#include "os/process/environment/environment.h"
#include "stock/characters/casing/casing.h"
#include "stock/characters/composing/composing.h"
#include "stock/characters/joining/joining.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/characters/linking/linking.h"
#include "stock/characters/siding/siding.h"
#include "stock/characters/wrapping/wrapping.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool tests::characters_open ( check& report, const char* name, stock::list < uint8_t >& out ) {

	stock::text folder;

	if ( !os::environment_get ( CHARACTERS_TEST_FOLDER, folder ) || folder.empty ( ) ) {

		report.skip ( CHARACTERS_TEST_FOLDER " names no folder with the standard's own cases" );

		return false;

	}

	return report.expect ( os::file_load ( stock::path_join ( folder, name ), out ) == os::file_error::NONE, name );

}

bool tests::characters_line ( const stock::list < uint8_t >& from, int32_t& at, characters_case& out ) {

	while ( at < from.count ( ) ) {

		uint32_t number = 0;
		bool digits = false;
		bool comment = false;

		out = characters_case ( );

		for ( ; at < from.count ( ) && from [ at ] != '\n'; at++ ) {

			uint8_t letter = from [ at ];
			bool ten = letter >= '0' && letter <= '9';
			bool six = letter >= 'A' && letter <= 'F';

			comment = comment || letter == '#';

			if ( comment )
				continue;

			if ( ten || six ) {

				number = number * 16 + static_cast < uint32_t > ( ten ? letter - '0' : letter - 'A' + 10 );
				digits = true;

				continue;

			}

			if ( digits && out.count < CHARACTERS_TEST_POINTS )
				out.codes [ out.count++ ] = number;

			digits = false;
			number = 0;

			if ( letter == 'x' && out.count < CHARACTERS_TEST_POINTS )
				out.codes [ out.count++ ] = CHARACTERS_TEST_DROPPED;

			if ( letter == ';' && out.fields < CHARACTERS_TEST_FIELDS )
				out.ends [ out.fields++ ] = out.count;

			if ( letter == 0xB7 && at > 0 && from [ at - 1 ] == 0xC3 )
				out.split [ out.count ] = true;

		}

		at++;

		if ( digits && out.count < CHARACTERS_TEST_POINTS )
			out.codes [ out.count++ ] = number;

		if ( out.count > 0 )
			return true;

	}

	return false;

}

void tests::characters_know_their_kind ( check& report ) {

	report.expect ( stock::character_kind_of ( 'A' ) == stock::character_kind::UPPER_LETTER && stock::character_kind_of ( 'z' ) == stock::character_kind::LOWER_LETTER, "Latin letters have a case" );
	report.expect ( stock::character_is_letter ( 0x05D0 ) && stock::character_is_letter ( 0x4E00 ) && stock::character_is_letter ( 0xAC00 ), "Hebrew, Chinese and Korean letters are letters" );
	report.expect ( stock::character_is_digit ( '7' ) && stock::character_is_digit ( 0x0667 ) && !stock::character_is_digit ( 0x00BD ), "digits of other scripts are digits, a half is not" );
	report.expect ( stock::character_is_space ( ' ' ) && stock::character_is_space ( '\t' ) && stock::character_is_space ( 0x3000 ) && !stock::character_is_space ( 0x200B ), "wide spaces are spaces, a zero width one is not" );
	report.expect ( stock::character_is_mark ( 0x0301 ) && !stock::character_is_mark ( 0x00E9 ), "an accent alone is a mark" );
	report.expect ( stock::character_kind_of ( 0x0378 ) == stock::character_kind::UNASSIGNED && stock::character_kind_of ( 0xFFFFFFFFu ) == stock::character_kind_of ( CHARACTERS_LAST ), "what is not assigned or too large is safe to ask about" );

}

void tests::characters_join_into_what_is_seen ( check& report ) {

	report.same ( stock::joining_count ( "abc", 3 ), 3, "plain letters stand alone" );
	report.same ( stock::joining_count ( "e\xCC\x81x", 4 ), 2, "an accent belongs to its letter" );
	report.same ( stock::joining_count ( "\r\n\n", 3 ), 2, "a return and a new line are one" );
	report.same ( stock::joining_count ( "\xF0\x9F\x87\xB8\xF0\x9F\x87\xAA\xF0\x9F\x87\xAB\xF0\x9F\x87\xB7", 16 ), 2, "flags go in pairs" );
	report.same ( stock::joining_count ( "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x9A\x80", 11 ), 1, "joined pictures are one" );
	report.same ( stock::joining_count ( "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB", 9 ), 1, "Korean parts make one syllable" );
	report.same ( stock::joining_count ( "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xB7", 9 ), 1, "a Hindi conjunct is one" );
	report.same ( stock::joining_count ( "", 0 ), 0, "nothing has none" );

}

void tests::characters_step_both_ways ( check& report ) {

	const char* words = "ae\xCC\x81\r\nz";
	const int32_t stops [ 5 ] = { 0, 1, 4, 6, 7 };

	for ( int32_t i = 0; i < 4; i++ ) {

		report.same ( stock::joining_next ( words, 7, stops [ i ] ), stops [ i + 1 ], "a step forward" );
		report.same ( stock::joining_before ( words, 7, stops [ i + 1 ] ), stops [ i ], "a step back" );

	}

	report.expect ( stock::joining_before ( words, 7, 0 ) == 0 && stock::joining_next ( words, 7, 7 ) == 7, "both ends hold" );

}

void tests::characters_join_as_the_standard_says ( check& report ) {

	stock::list < uint8_t > bytes;
	characters_case one;
	int32_t at = 0;
	int32_t cases = 0;
	int32_t wrong = 0;

	if ( !characters_open ( report, "GraphemeBreakTest.txt", bytes ) )
		return;

	while ( characters_line ( bytes, at, one ) ) {

		stock::joining_state state;
		bool fine = true;

		for ( int32_t i = 0; i < one.count; i++ ) {

			fine = fine && stock::joining_splits ( state, one.codes [ i ] ) == one.split [ i ];
			stock::joining_take ( state, one.codes [ i ] );

		}

		cases++;

		if ( !fine && wrong++ < 5 ) {

			stock::writer said;

			said.add ( "case " ).number ( cases ).add ( " starts with " ).number ( static_cast < int64_t > ( one.codes [ 0 ] ) );
			report.expect ( false, said.get ( ) );

		}

	}

	report.expect ( cases > 1000, "the file holds its cases" );
	report.same ( wrong, 0, "every case splits where the standard says" );

}

void tests::characters_marks ( const char* letters, stock::writer& out ) {

	stock::list < uint32_t > codes;
	stock::list < stock::wrap_place > places;
	int32_t amount = stock::length ( letters );
	int32_t at = 0;

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( letters + at, amount - at, code );

		at += used > 0 ? used : 1;
		codes.push ( code );

	}

	stock::wrapping_find ( codes.data ( ), codes.count ( ), places );

	for ( stock::wrap_place one : places )
		out.letter ( one == stock::wrap_place::MUST ? '!' : one == stock::wrap_place::MAY ? '|' : '.' );

}

void tests::characters_wrap_where_a_line_may_end ( check& report ) {

	const char* cases [ ] [ 2 ] = {
		{ "one two", "....|.." },
		{ "a\nb", "..!" },
		{ "well-made", ".....|..." },
		{ "$3.50 (or so)", "......|...|.." },
		{ "\xE4\xB8\xAD\xE6\x96\x87\xE3\x80\x82\xE5\xAD\x97", ".|.|" },
		{ "a\xC2\xA0z", "..." },
		{ "a\xE2\x80\x8Bz", "..|" }
	};

	for ( const auto& one : cases ) {

		stock::writer made;

		characters_marks ( one [ 0 ], made );
		report.same ( stock::text ( made.get ( ), made.size ( ) ), one [ 1 ], one [ 0 ] );

	}

}

void tests::characters_wrap_as_the_standard_says ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < stock::wrap_place > places;
	characters_case one;
	int32_t at = 0;
	int32_t cases = 0;
	int32_t wrong = 0;

	if ( !characters_open ( report, "LineBreakTest.txt", bytes ) )
		return;

	while ( characters_line ( bytes, at, one ) ) {

		int32_t off = -1;

		stock::wrapping_find ( one.codes, one.count, places );

		for ( int32_t i = 1; i < one.count && off < 0; i++ )
			if ( ( places [ i ] != stock::wrap_place::NEVER ) != one.split [ i ] )
				off = i;

		cases++;

		if ( off > 0 && wrong++ < 12 ) {

			stock::writer said;

			said.add ( "case " ).number ( cases ).add ( " at " ).number ( off ).add ( one.split [ off ] ? " wants a break, kinds" : " wants none, kinds" );

			for ( int32_t i = 0; i < one.count; i++ )
				said.letter ( ' ' ).number ( static_cast < int64_t > ( stock::wrapping_kind ( one.codes [ i ] ) ) );

			report.expect ( false, said.get ( ) );

		}

	}

	report.expect ( cases > 16000, "the file holds its cases" );
	report.same ( wrong, 0, "every line breaks where the standard says" );

}

void tests::characters_change_case ( check& report ) {

	report.same ( stock::text_upper ( "stra\xC3\x9F" "e \xC3\xA9 \xD0\xB6 \xCF\x89 7" ), "STRA\xC3\x9F" "E \xC3\x89 \xD0\x96 \xCE\xA9 7", "small letters of every script become capitals" );
	report.same ( stock::text_lower ( "\xC3\x89T\xC3\x89 \xD0\x96 \xCE\xA9" ), "\xC3\xA9t\xC3\xA9 \xD0\xB6 \xCF\x89", "and capitals small letters" );
	report.expect ( stock::character_fold ( 0x03C2 ) == stock::character_fold ( 0x03A3 ), "both small sigmas fold to one" );
	report.expect ( stock::character_upper ( 0x4E00 ) == 0x4E00 && stock::character_lower ( 0x05D0 ) == 0x05D0, "scripts without case stay as they are" );
	report.expect ( stock::contains_folded ( "Caf\xC3\xA9 \xD0\x9C\xD0\x98\xD0\xA0", "F\xC3\x89 \xD0\xBC\xD0\xB8" ) && !stock::contains_folded ( "caf\xC3\xA9", "caf\xC3\xA8" ), "a search ignores case in every script" );
	report.expect ( !stock::equal_folded ( "\xE2\x84\xAA", "k" ), "a host name never matches a look-alike letter" );

}

void tests::characters_take_the_form_their_neighbors_ask ( check& report ) {

	const uint32_t word [ ] = { 0x0643, 0x062A, 0x0627, 0x0628 };
	const uint32_t marked [ ] = { 0x0628, 0x064E, 0x0628 };
	const uint32_t held [ ] = { 0x0628, 0x200D, ' ', 0x0628, 0x200C, 0x0628 };
	stock::list < stock::letter_form > forms;

	stock::linking_forms ( word, 4, forms );
	report.expect ( forms [ 0 ] == stock::letter_form::FIRST && forms [ 1 ] == stock::letter_form::MIDDLE && forms [ 2 ] == stock::letter_form::LAST && forms [ 3 ] == stock::letter_form::ALONE, "a letter that joins only backward ends the joined part of a word" );
	stock::linking_forms ( marked, 3, forms );
	report.expect ( forms [ 0 ] == stock::letter_form::FIRST && forms [ 1 ] == stock::letter_form::NONE && forms [ 2 ] == stock::letter_form::LAST, "letters join through the marks between them" );
	stock::linking_forms ( held, 6, forms );
	report.expect ( forms [ 0 ] == stock::letter_form::FIRST && forms [ 3 ] == stock::letter_form::ALONE && forms [ 5 ] == stock::letter_form::ALONE, "a joiner asks for the joined form and a non-joiner keeps letters apart" );
	report.expect ( stock::character_script_of ( 0x0628 ) == 0x61726162u && stock::character_script_of ( 'a' ) == 0x6C61746Eu && stock::character_script_of ( ' ' ) == 0u, "a letter knows its script, and a space has none" );

}

void tests::characters_come_apart_and_together ( check& report ) {

	report.same ( stock::text_composed ( "e\xCC\x81" ), "\xC3\xA9", "a letter and an accent become one letter" );
	report.same ( stock::text_composed ( "\xE1\x84\x92\xE1\x85\xA1\xE1\x86\xAB" ), "\xED\x95\x9C", "Korean parts become a syllable" );
	report.same ( stock::text_composed ( "plain" ), "plain", "plain words stay" );
	report.expect ( stock::contains_folded ( "Caf\xC3\xA9", "FE\xCC\x81" ) && stock::contains_folded ( "Cafe\xCC\x81", "f\xC3\x89" ), "a search finds an accent typed either way" );

}

bool tests::characters_same ( const stock::list < uint32_t >& made, const characters_case& one, int32_t field ) {

	int32_t from = field > 0 ? one.ends [ field - 1 ] : 0;

	if ( made.count ( ) != one.ends [ field ] - from )
		return false;

	for ( int32_t i = 0; i < made.count ( ); i++ )
		if ( made [ i ] != one.codes [ from + i ] )
			return false;

	return true;

}

void tests::characters_compose_as_the_standard_says ( check& report ) {

	stock::list < uint8_t > bytes;
	stock::list < uint32_t > made;
	characters_case one;
	int32_t at = 0;
	int32_t cases = 0;
	int32_t wrong = 0;

	if ( !characters_open ( report, "NormalizationTest.txt", bytes ) )
		return;

	while ( characters_line ( bytes, at, one ) ) {

		bool fine = true;

		if ( one.fields < 5 )
			continue;

		for ( int32_t field = 0; field < 5; field++ ) {

			int32_t from = field > 0 ? one.ends [ field - 1 ] : 0;
			int32_t amount = one.ends [ field ] - from;

			stock::composing_together ( one.codes + from, amount, made );
			fine = fine && characters_same ( made, one, field < 3 ? 1 : 3 );
			stock::composing_apart ( one.codes + from, amount, made );
			fine = fine && characters_same ( made, one, field < 3 ? 2 : 4 );

		}

		cases++;

		if ( !fine && wrong++ < 5 )
			report.expect ( false, stock::writer ( ).add ( "case " ).number ( cases ).add ( " starts with " ).number ( static_cast < int64_t > ( one.codes [ 0 ] ) ).get ( ) );

	}

	report.expect ( cases > 19000, "the file holds its cases" );
	report.same ( wrong, 0, "every case comes apart and together as the standard says" );

}

void tests::characters_run_both_ways ( check& report ) {

	const uint32_t mixed [ 6 ] = { 'a', ' ', 0x05D0, 0x05D1, ' ', '1' };
	const uint32_t plain [ 3 ] = { 'a', 0x00E9, 0x4E00 };
	const int32_t seen [ 6 ] = { 0, 1, 5, 4, 3, 2 };
	stock::list < uint8_t > levels;
	stock::list < int32_t > order;

	report.expect ( stock::siding_needed ( mixed, 6 ) && !stock::siding_needed ( plain, 3 ), "only text with letters that run left needs ordering" );
	report.same ( stock::siding_levels ( mixed, 6, SIDING_AUTO, levels ), 0, "a line that starts with a Latin letter runs right" );
	stock::siding_order ( levels, 0, 6, order );

	bool fine = order.count ( ) == 6;

	for ( int32_t i = 0; fine && i < 6; i++ )
		fine = order [ i ] == seen [ i ];

	report.expect ( fine, "Hebrew inside it is shown from its right end, with the number after it on the left" );
	report.same ( stock::siding_levels ( mixed + 2, 4, SIDING_AUTO, levels ), 1, "a line that starts with a Hebrew letter runs left" );
	report.expect ( stock::siding_mirrored ( '(' ) == ')' && stock::siding_mirrored ( 'a' ) == 'a', "brackets turn round in text that runs left" );

}

uint32_t tests::characters_decimal ( uint32_t read ) {

	uint32_t made = 0;

	for ( int32_t shift = 28; shift >= 0; shift -= 4 )
		made = made * 10 + ( ( read >> shift ) & 15u );

	return made;

}

bool tests::characters_sided ( const characters_case& one ) {

	stock::list < uint8_t > levels;
	stock::list < int32_t > order;
	int32_t amount = one.ends [ 0 ];
	int32_t wanted = one.codes [ amount ] == 2 ? SIDING_AUTO : static_cast < int32_t > ( one.codes [ amount ] );
	int32_t base = stock::siding_levels ( one.codes, amount, wanted, levels );
	int32_t place = one.ends [ 3 ];

	stock::siding_end_line ( one.codes, 0, amount, base, levels );
	stock::siding_order ( levels, 0, amount, order );

	if ( base != static_cast < int32_t > ( one.codes [ one.ends [ 1 ] ] ) || one.ends [ 3 ] - one.ends [ 2 ] != amount )
		return false;

	for ( int32_t i = 0; i < amount; i++ ) {

		uint32_t level = one.codes [ one.ends [ 2 ] + i ];

		if ( level != CHARACTERS_TEST_DROPPED && characters_decimal ( level ) != levels [ i ] )
			return false;

	}

	for ( int32_t i = 0; i < amount; i++ ) {

		if ( one.codes [ one.ends [ 2 ] + order [ i ] ] == CHARACTERS_TEST_DROPPED )
			continue;

		if ( place >= one.count || static_cast < int32_t > ( characters_decimal ( one.codes [ place++ ] ) ) != order [ i ] )
			return false;

	}

	return place == one.count;

}

void tests::characters_run_as_the_standard_says ( check& report ) {

	stock::list < uint8_t > bytes;
	characters_case one;
	int32_t at = 0;
	int32_t cases = 0;
	int32_t wrong = 0;

	if ( !characters_open ( report, "BidiCharacterTest.txt", bytes ) )
		return;

	while ( characters_line ( bytes, at, one ) ) {

		if ( one.fields < 4 )
			continue;

		cases++;

		if ( characters_sided ( one ) || wrong++ >= 6 )
			continue;

		stock::writer said;

		said.add ( "case " ).number ( cases ).add ( " kinds" );

		for ( int32_t i = 0; i < one.ends [ 0 ]; i++ )
			said.letter ( ' ' ).number ( static_cast < int64_t > ( stock::siding_kind ( one.codes [ i ] ) ) );

		report.expect ( false, said.get ( ) );

	}

	report.expect ( cases > 91000, "the file holds its cases" );
	report.same ( wrong, 0, "every line runs as the standard says" );

}

void tests::characters_tests ( suite& into ) {

	into.add ( "characters_know_their_kind", characters_know_their_kind );
	into.add ( "characters_join_into_what_is_seen", characters_join_into_what_is_seen );
	into.add ( "characters_step_both_ways", characters_step_both_ways );
	into.add ( "characters_join_as_the_standard_says", characters_join_as_the_standard_says );
	into.add ( "characters_wrap_where_a_line_may_end", characters_wrap_where_a_line_may_end );
	into.add ( "characters_wrap_as_the_standard_says", characters_wrap_as_the_standard_says );
	into.add ( "characters_change_case", characters_change_case );
	into.add ( "characters_take_the_form_their_neighbors_ask", characters_take_the_form_their_neighbors_ask );
	into.add ( "characters_come_apart_and_together", characters_come_apart_and_together );
	into.add ( "characters_compose_as_the_standard_says", characters_compose_as_the_standard_says );
	into.add ( "characters_run_both_ways", characters_run_both_ways );
	into.add ( "characters_run_as_the_standard_says", characters_run_as_the_standard_says );

}