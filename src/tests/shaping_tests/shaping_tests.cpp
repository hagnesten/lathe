#include "tests/shaping_tests/shaping_tests.h"
#include "fonts/writing/builder/builder.h"
#include "fonts/system/system.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void tests::shaping_words ( const uint32_t* words, int32_t count, stock::list < uint8_t >& out ) {

	for ( int32_t i = 0; i < count; i++ )
		fonts::builder_u16 ( out, words [ i ] );

}

void tests::shaping_swaps ( stock::list < uint8_t >& out ) {

	const uint32_t head [ ] = { 1, 0, 10, 38, 88 };
	const uint32_t scripts [ ] = { 1, 0x6172, 0x6162, 8, 4, 0, 0, 0xFFFF, 4, 0, 1, 2, 3 };
	const uint32_t features [ ] = {

		4,
		0x6669, 0x6E61, 26,
		0x696E, 0x6974, 32,
		0x6D65, 0x6469, 38,
		0x726C, 0x6967, 44,
		0, 1, 0,
		0, 1, 1,
		0, 1, 2,
		0, 1, 3

	};
	const uint32_t lookups [ ] = { 4, 10, 32, 54, 76 };
	const uint32_t single [ ] = { 1, 0, 1, 8, 1, 6, 3, 1, 1, SHAPING_TEST_BEH, 0 };
	const uint32_t joined [ ] = { 4, 0, 1, 8, 1, 8, 1, 14, 1, 1, SHAPING_TEST_LAM, 1, 4, SHAPING_TEST_LAM_ALEF, 2, SHAPING_TEST_ALEF };
	const uint32_t steps [ ] = { 3, 1, 2 };

	out.clear ( );
	shaping_words ( head, 5, out );
	shaping_words ( scripts, 13, out );
	out.resize ( 38 );
	shaping_words ( features, 25, out );
	shaping_words ( lookups, 5, out );

	for ( uint32_t step : steps ) {

		int32_t at = out.count ( );

		shaping_words ( single, 11, out );
		fonts::builder_set_u16 ( out, at + 12, step );

	}

	shaping_words ( joined, 16, out );

}

void tests::shaping_marks ( stock::list < uint8_t >& out ) {

	const uint32_t words [ ] = {

		1, 0, 10, 30, 44,
		1, 0x6172, 0x6162, 8, 4, 0, 0, 0xFFFF, 1, 0,
		1, 0x6D61, 0x726B, 8, 0, 1, 0,
		1, 4,
		4, 0, 1, 8,
		1, 12, 18, 1, 24, 36,
		1, 1, SHAPING_TEST_MARK,
		1, 1, SHAPING_TEST_BEH,
		1, 0, 6, 1, 100, 0,
		1, 4, 1, 300, 500

	};

	out.clear ( );
	shaping_words ( words, sizeof ( words ) / sizeof ( words [ 0 ] ), out );

}

bool tests::shaping_font ( stock::list < uint8_t >& bytes, fonts::face& font ) {

	const uint32_t kinds [ ] = { 1, 0, 12, 0, 0, 0, 1, SHAPING_TEST_MARK, 1, 3 };
	fonts::font_builder sample;
	stock::list < uint8_t > table;

	for ( int32_t i = 0; i < SHAPING_TEST_GLYPHS; i++ ) {

		int32_t at = fonts::builder_add_glyph ( sample, 400 + i * 50 );

		fonts::builder_rectangle ( sample.glyphs [ at ], 50, 0, 300, 400 );

	}

	fonts::builder_map ( sample, 0x0628, SHAPING_TEST_BEH );
	fonts::builder_map ( sample, 0x0644, SHAPING_TEST_LAM );
	fonts::builder_map ( sample, 0x0627, SHAPING_TEST_ALEF );
	fonts::builder_map ( sample, 0x064E, SHAPING_TEST_MARK );
	shaping_swaps ( table );
	fonts::builder_table_add ( sample, fonts::tag ( "GSUB" ), table );
	shaping_marks ( table );
	fonts::builder_table_add ( sample, fonts::tag ( "GPOS" ), table );
	table.clear ( );
	shaping_words ( kinds, 10, table );
	fonts::builder_table_add ( sample, fonts::tag ( "GDEF" ), table );

	return fonts::builder_write ( sample, bytes ) && fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, font );

}

bool tests::shaping_shows ( const fonts::text_layout& made, const uint32_t* glyphs, int32_t count ) {

	if ( made.glyphs.count ( ) != count )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( made.glyphs [ i ].glyph != glyphs [ i ] )
			return false;

	return true;

}

void tests::shaping_joins_letters ( check& report ) {

	const uint32_t word [ ] = { SHAPING_TEST_BEH_LAST, SHAPING_TEST_BEH_MIDDLE, SHAPING_TEST_BEH_FIRST };
	const uint32_t alone [ ] = { SHAPING_TEST_BEH };
	const uint32_t apart [ ] = { SHAPING_TEST_BEH, SHAPING_TEST_BEH };
	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::text_layout made;
	fonts::text_style style;

	if ( !report.expect ( shaping_font ( bytes, font ), "the test font is built" ) )
		return;

	style.size = 10.0f;
	fonts::layout_text ( font, "\xD8\xA8\xD8\xA8\xD8\xA8", 6, style, made );
	report.expect ( shaping_shows ( made, word, 3 ), "a word shows its last, middle and first forms from left to right" );
	report.expect ( stock::abs ( made.width - 16.5f ) < 1e-4f && made.glyphs [ 2 ].cluster == 0, "as wide as the forms it shows" );
	fonts::layout_text ( font, "\xD8\xA8", 2, style, made );
	report.expect ( shaping_shows ( made, alone, 1 ), "a letter alone keeps its own form" );
	fonts::layout_text ( font, "\xD8\xA8\xE2\x80\x8C\xD8\xA8", 7, style, made );
	report.expect ( shaping_shows ( made, apart, 2 ), "a non-joiner keeps two letters apart and is not drawn" );

}

void tests::shaping_makes_joined_pairs ( check& report ) {

	const uint32_t pair [ ] = { SHAPING_TEST_LAM_ALEF };
	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::text_layout made;
	fonts::text_style style;

	if ( !report.expect ( shaping_font ( bytes, font ), "the test font is built" ) )
		return;

	style.size = 10.0f;
	fonts::layout_text ( font, "\xD9\x84\xD8\xA7", 4, style, made );
	report.expect ( shaping_shows ( made, pair, 1 ), "lam and alef become the one glyph the font has for them" );
	report.expect ( made.glyphs.count ( ) == 1 && fonts::layout_caret ( made, 0 ) == made.width && fonts::layout_caret ( made, 4 ) == 0.0f, "with the caret before it at the right and after it at the left" );

}

void tests::shaping_puts_marks_on_letters ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::text_layout made;
	fonts::text_style style;

	if ( !report.expect ( shaping_font ( bytes, font ), "the test font is built" ) )
		return;

	style.size = 10.0f;
	fonts::layout_text ( font, "\xD8\xA8\xD9\x8E", 4, style, made );

	if ( !report.same ( made.glyphs.count ( ), 2, "the letter and its mark are placed" ) )
		return;

	const fonts::placed_glyph& mark = made.glyphs [ 0 ];
	const fonts::placed_glyph& letter = made.glyphs [ 1 ];

	report.expect ( mark.glyph == SHAPING_TEST_MARK && letter.glyph == SHAPING_TEST_BEH, "the mark is drawn with its letter" );
	report.expect ( stock::abs ( mark.x - letter.x - 2.0f ) < 1e-4f && stock::abs ( letter.y - mark.y - 5.0f ) < 1e-4f, "at the point the font gives for it" );
	report.expect ( stock::abs ( made.width - 4.5f ) < 1e-4f, "and takes no room of its own" );

}

void tests::shaping_survives_damage ( check& report ) {

	const char* words = "\xD8\xA8\xD9\x8E\xD8\xA8\xD9\x84\xD8\xA7\xD8\xA8";
	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::text_layout made;
	fonts::text_style style;
	bool fits = true;

	if ( !report.expect ( shaping_font ( bytes, font ), "the test font is built" ) )
		return;

	fonts::view tables [ ] = { font.gsub, font.gpos, font.gdef };

	for ( const fonts::view& table : tables ) {

		int64_t from = table.bytes - bytes.data ( );

		for ( int64_t i = 0; i < table.size; i++ ) {

			uint8_t kept = bytes [ static_cast < int32_t > ( from + i ) ];

			for ( int32_t value = 0; value < 256; value += 51 ) {

				bytes [ static_cast < int32_t > ( from + i ) ] = static_cast < uint8_t > ( value );
				fonts::layout_text ( font, words, stock::length ( words ), style, made );
				fits = fits && made.glyphs.count ( ) <= 6 * 8 + 64;

			}

			bytes [ static_cast < int32_t > ( from + i ) ] = kept;

		}

	}

	report.expect ( fits, "a font with any damaged byte in its shaping tables still lays out text" );

	fonts::face cut = font;

	for ( int64_t size = 0; size < font.gsub.size; size++ ) {

		cut.gsub = font.gsub.part ( 0, size );
		cut.gpos = font.gpos.part ( 0, stock::min ( size, font.gpos.size ) );
		fonts::layout_text ( cut, words, stock::length ( words ), style, made );

	}

	report.expect ( !made.glyphs.empty ( ), "and so does one whose tables end early" );

}

void tests::shaping_works_with_installed_fonts ( check& report ) {

	const char* files [ ] = { "segoeui.ttf", "tahoma.ttf", "arial.ttf", "times.ttf" };
	fonts::text_style style;
	int32_t tried = 0;

	style.size = 40.0f;

	for ( const char* file : files ) {

		stock::list < uint8_t > bytes;
		fonts::face font;
		fonts::text_layout made;

		if ( !fonts::system_open ( file, bytes, font ) || fonts::face_glyph ( font, 0x0628 ) == 0 )
			continue;

		uint32_t alone = fonts::face_glyph ( font, 0x0628 );

		tried++;
		fonts::layout_text ( font, "\xD8\xA8\xD8\xA8\xD8\xA8", 6, style, made );

		if ( !report.same ( made.glyphs.count ( ), 3, file ) )
			continue;

		uint32_t last = made.glyphs [ 0 ].glyph;
		uint32_t middle = made.glyphs [ 1 ].glyph;
		uint32_t first = made.glyphs [ 2 ].glyph;

		report.expect ( middle != last && first != last && first != alone && middle != alone, "a word's letters take joined forms" );
		fonts::layout_text ( font, "\xD9\x84\xD8\xA7", 4, style, made );

		bool joined = !made.glyphs.empty ( ) && made.glyphs.count ( ) <= 2;

		for ( const fonts::placed_glyph& one : made.glyphs )
			joined = joined && one.glyph != fonts::face_glyph ( font, 0x0644 ) && one.glyph != fonts::face_glyph ( font, 0x0627 );

		report.expect ( joined, "lam and alef are drawn as a pair" );
		fonts::layout_text ( font, "\xD8\xA8\xD9\x8E", 4, style, made );

		if ( report.same ( made.glyphs.count ( ), 2, "a letter and its vowel mark are placed" ) )
			report.expect ( made.glyphs [ 0 ].x < made.width && made.glyphs [ 0 ].x > -made.width, "with the mark over the letter" );

	}

	if ( tried == 0 )
		report.skip ( "this machine has none of the Arabic fonts it looks for" );

}

void tests::shaping_tests ( suite& into ) {

	into.add ( "shaping_joins_letters", shaping_joins_letters );
	into.add ( "shaping_makes_joined_pairs", shaping_makes_joined_pairs );
	into.add ( "shaping_puts_marks_on_letters", shaping_puts_marks_on_letters );
	into.add ( "shaping_survives_damage", shaping_survives_damage );
	into.add ( "shaping_works_with_installed_fonts", shaping_works_with_installed_fonts );

}