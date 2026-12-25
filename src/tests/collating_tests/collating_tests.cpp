#include "tests/collating_tests/collating_tests.h"
#include "tests/characters_tests/characters_tests.h"
#include "stock/characters/collating/ordering/ordering.h"
#include "stock/strings/writer/writer.h"

void tests::collating_orders_as_the_standard_says ( check& report ) {

	stock::list < uint8_t > bytes;
	characters_case before;
	characters_case now;
	int32_t at = 0;
	int32_t lines = 0;
	int32_t wrong = 0;
	stock::writer first;

	if ( !characters_open ( report, "CollationTest_NON_IGNORABLE_SHORT.txt", bytes ) )
		return;

	while ( characters_line ( bytes, at, now ) ) {

		if ( lines > 0 && stock::collating_compare ( nullptr, before.codes, before.count, now.codes, now.count ) > 0 ) {

			if ( wrong == 0 )
				for ( int32_t i = 0; i < now.count; i++ )
					first.hex ( now.codes [ i ], 4 ).letter ( ' ' );

			wrong++;

		}

		before = now;
		lines++;

	}

	report.expect ( lines > 200000, "the file holds the standard's cases" );
	report.same ( wrong, 0, first.get ( ) );

}

void tests::collating_orders_everyday_words ( check& report ) {

	const char* words [ 10 ] = { "10", "apple", "Apple", "\xC3\xA4pple", "apples", "caf\xC3\xA9", "cafes", "Zebra", "\xCE\xB1", "\xE6\xBC\xA2" };

	for ( int32_t i = 0; i + 1 < 10; i++ )
		report.expect ( stock::text_order ( stock::text ( words [ i ] ), stock::text ( words [ i + 1 ] ), "en" ) < 0, words [ i + 1 ] );

	report.expect ( stock::text_order ( stock::text ( "caf\xC3\xA9" ), stock::text ( "caf\xC3\xA9" ), "en" ) == 0, "a word is equal to itself" );
	report.expect ( stock::text_order ( stock::text ( ), stock::text ( "a" ), "en" ) < 0, "and nothing comes before everything" );

}

void tests::collating_follows_the_language ( check& report ) {

	const collating_case cases [ 12 ] = {
		{ "de", { "\xC3\x84pfel", "Zebra" } },
		{ "sv", { "zebra", "\xC3\xA5ka", "\xC3\xA4ta", "\xC3\xB6ga" } },
		{ "sv-SE", { "zebra", "\xC3\xA5ka", "\xC3\xA4ta", "\xC3\xB6ga" } },
		{ "nb", { "zebra", "\xC3\xA6re", "\xC3\xB8l", "\xC3\xA5r" } },
		{ "cs", { "cukr", "\xC4\x8D""as", "hrad", "chata" } },
		{ "es", { "nube", "nz", "\xC3\xB1u", "oca" } },
		{ "tr", { "cam", "\xC3\xA7""am", "\xC4\xB1rmak", "iz" } },
		{ "pl", { "lz", "\xC5\x82""a", "ma", "z\xC5\x82oty" } },
		{ "hu", { "cz", "csak", "d", "dzsem" } },
		{ "ru", { "10", "\xD1\x8F\xD0\xB1\xD0\xBB\xD0\xBE\xD0\xBA\xD0\xBE", "apple", "zebra" } },
		{ "el", { "10", "\xCF\x89\xCF\x81\xCE\xB1", "apple", "zebra" } },
		{ "th", { "10", "\xE0\xB8\x81\xE0\xB8\xB2", "\xE0\xB9\x80\xE0\xB8\x81", "apple" } }
	};

	for ( int32_t k = 0; k < 12; k++ ) {

		const char* const* words = cases [ k ].words;

		for ( int32_t i = 0; i + 1 < COLLATING_CASE_WORDS && words [ i + 1 ]; i++ ) {

			stock::writer said;

			said.add ( cases [ k ].language ).add ( " puts " ).add ( words [ i ] ).add ( " before " ).add ( words [ i + 1 ] );

			report.expect ( stock::text_order ( stock::text ( words [ i ] ), stock::text ( words [ i + 1 ] ), cases [ k ].language ) < 0, said.get ( ) );
			report.expect ( stock::text_order ( stock::text ( words [ i + 1 ] ), stock::text ( words [ i ] ), cases [ k ].language ) > 0, said.get ( ) );

		}

	}

}

void tests::collating_orders_the_same_both_ways ( check& report ) {

	uint32_t seed = 17;
	int32_t wrong = 0;

	for ( int32_t i = 0; i < 20000; i++ ) {

		uint32_t codes [ 2 ] [ 6 ] = { };

		for ( int32_t k = 0; k < 12; k++ ) {

			seed = seed * 1664525u + 1013904223u;
			codes [ k / 6 ] [ k % 6 ] = ( seed >> 8 ) % ( k % 3 == 0 ? 0x110000u : 0x370u );

		}

		const stock::collating_tailor* tailor = &stock::collating_tailors [ i % COLLATING_TAILORS ];
		int32_t there = stock::collating_compare ( tailor, codes [ 0 ], 6, codes [ 1 ], 6 );
		int32_t back = stock::collating_compare ( tailor, codes [ 1 ], 6, codes [ 0 ], 6 );

		if ( there != -back || stock::collating_compare ( tailor, codes [ 0 ], 6, codes [ 0 ], 6 ) != 0 )
			wrong++;

	}

	report.same ( wrong, 0, "scrambled text has one order, whichever side it is on" );

}

void tests::collating_tests ( suite& into ) {

	into.add ( "collating_orders_as_the_standard_says", collating_orders_as_the_standard_says );
	into.add ( "collating_orders_everyday_words", collating_orders_everyday_words );
	into.add ( "collating_follows_the_language", collating_follows_the_language );
	into.add ( "collating_orders_the_same_both_ways", collating_orders_the_same_both_ways );

}