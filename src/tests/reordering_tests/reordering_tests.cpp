#include "tests/reordering_tests/reordering_tests.h"
#include "fonts/system/system.h"
#include "fonts/text/layout/layout.h"
#include "tests/characters_tests/characters_tests.h"
#include "stock/characters/parting/parting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

stock::text tests::reordering_word ( const stock::text& escaped ) {

	stock::writer out;

	for ( int32_t i = 0; i + 5 < escaped.size ( ); i += 6 ) {

		uint32_t code = 0;
		char letters [ UTF_LONGEST ];

		for ( int32_t k = 2; k < 6; k++ ) {

			char digit = escaped [ i + k ];

			code = code * 16u + static_cast < uint32_t > ( digit <= '9' ? digit - '0' : digit - 'a' + 10 );

		}

		int32_t size = stock::utf8_write ( code, letters );

		for ( int32_t k = 0; k < size; k++ )
			out.letter ( letters [ k ] );

	}

	return out.take ( );

}

void tests::reordering_cut ( const stock::text& line, char at, stock::list < stock::text >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= line.size ( ); i++ ) {

		if ( i < line.size ( ) && line [ i ] != at )
			continue;

		if ( i > from )
			out.push ( line.part ( from, i - from ) );

		from = i + 1;

	}

}

int32_t tests::reordering_number ( const stock::text& digits ) {

	int32_t made = 0;

	for ( int32_t i = 0; i < digits.size ( ); i++ )
		if ( digits [ i ] >= '0' && digits [ i ] <= '9' )
			made = made * 10 + digits [ i ] - '0';

	return digits.starts ( "-" ) ? -made : made;

}

void tests::reordering_knows_the_parts_of_syllables ( check& report ) {

	report.expect ( stock::syllable_part_of ( 0x0915u ) == stock::syllable_part::CONSONANT, "ka is a consonant" );
	report.expect ( stock::syllable_part_of ( 0x094Du ) == stock::syllable_part::HALANT, "the halant takes its vowel away" );
	report.expect ( stock::syllable_side_of ( 0x093Fu ) == stock::syllable_side::LEFT, "the short i is drawn on the left" );
	report.expect ( stock::syllable_side_of ( 0x1031u ) == stock::syllable_side::LEFT, "and so is the Burmese e" );
	report.expect ( stock::syllable_part_of ( 'a' ) == stock::syllable_part::NONE, "Latin letters have no part" );

}

void tests::reordering_agrees_with_another_shaper ( check& report ) {

	stock::list < uint8_t > bytes;

	if ( !characters_open ( report, "shaped.txt", bytes ) )
		return;

	stock::text whole ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	stock::list < stock::text > lines;
	stock::list < uint8_t > file;
	fonts::face font;
	stock::text opened;
	fonts::text_style style;
	int32_t compared = 0;

	style.size = 40.0f;
	reordering_cut ( whole, '\n', lines );

	for ( const stock::text& line : lines ) {

		stock::list < stock::text > words;
		fonts::text_layout made;
		stock::writer got;
		bool same = true;

		reordering_cut ( line, ' ', words );

		if ( words.count ( ) < 5 || line.starts ( "#" ) )
			continue;

		if ( opened != words [ 0 ] ) {

			opened = words [ 0 ];
			font = fonts::face ( );

			if ( !fonts::system_open ( opened.get ( ), file, font ) )
				opened = "";

		}

		if ( opened.empty ( ) )
			continue;

		stock::text shown = reordering_word ( words [ 2 ] );

		fonts::layout_text ( font, shown.get ( ), shown.size ( ), style, made );
		got.add ( line ).add ( " but got" );
		same = made.glyphs.count ( ) == words.count ( ) - 4;

		for ( int32_t i = 0; i < made.glyphs.count ( ); i++ ) {

			const fonts::placed_glyph& one = made.glyphs [ i ];
			int32_t place = static_cast < int32_t > ( stock::round ( one.x * 100.0f ) );

			got.letter ( ' ' ).number ( static_cast < int32_t > ( one.glyph ) ).letter ( '@' ).number ( place );

			if ( !same )
				continue;

			stock::list < stock::text > halves;

			reordering_cut ( words [ i + 4 ], '@', halves );
			same = halves.count ( ) == 2 && reordering_number ( halves [ 0 ] ) == static_cast < int32_t > ( one.glyph );
			same = same && stock::abs ( reordering_number ( halves [ 1 ] ) - place ) <= 2;

		}

		compared++;
		report.expect ( same, got.take ( ).get ( ) );

	}

	report.expect ( compared > 0, "words were compared" );

}

void tests::reordering_survives_scrambled_text ( check& report ) {

	const uint32_t blocks [ ] = { 0x0900u, 0x0980u, 0x0A00u, 0x0B00u, 0x0B80u, 0x0C00u, 0x0C80u, 0x0D00u, 0x0D80u, 0x0E00u, 0x0F00u, 0x1000u, 0x1780u };
	const char* files [ ] = { "Nirmala.ttc", "LeelawUI.ttf", "mmrtext.ttf", "himalaya.ttf" };
	int32_t tried = 0;

	for ( const char* file : files ) {

		stock::list < uint8_t > bytes;
		fonts::face font;
		uint32_t state = 7;
		bool sound = true;

		if ( !fonts::system_open ( file, bytes, font ) )
			continue;

		tried++;

		for ( int32_t round = 0; round < 400; round++ ) {

			stock::writer words;
			fonts::text_style style;
			fonts::text_layout made;
			uint32_t block = blocks [ round % 13 ];

			for ( int32_t i = 0; i < 12; i++ ) {

				char letters [ UTF_LONGEST ];

				state = state * 1664525u + 1013904223u;

				uint32_t code = ( state >> 28 ) == 0 ? 0x200Cu + ( state >> 20 ) % 2u : block + ( state >> 16 ) % 0x80u;
				int32_t size = stock::utf8_write ( code, letters );

				for ( int32_t k = 0; k < size; k++ )
					words.letter ( letters [ k ] );

			}

			style.size = 20.0f;
			style.wrap = 60.0f;
			fonts::layout_text ( font, words.get ( ), words.size ( ), style, made );

			for ( const fonts::placed_glyph& one : made.glyphs )
				sound = sound && one.cluster >= 0 && one.cluster < words.size ( ) && one.x == one.x && stock::abs ( one.x ) < 100000.0f;

		}

		report.expect ( sound, file );

	}

	if ( tried == 0 )
		report.skip ( "this machine has none of the fonts it looks for" );

}

void tests::reordering_tests ( suite& into ) {

	into.add ( "reordering_knows_the_parts_of_syllables", reordering_knows_the_parts_of_syllables );
	into.add ( "reordering_agrees_with_another_shaper", reordering_agrees_with_another_shaper );
	into.add ( "reordering_survives_scrambled_text", reordering_survives_scrambled_text );

}