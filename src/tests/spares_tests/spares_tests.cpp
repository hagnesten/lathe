#include "tests/spares_tests/spares_tests.h"
#include "fonts/system/system.h"
#include "fonts/text/layout/layout.h"
#include "fonts/writing/builder/builder.h"
#include "gui/game/stage/stage.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool tests::spares_font ( uint32_t code, int32_t advance, int32_t units, stock::list < uint8_t >& bytes, fonts::face& font ) {

	fonts::font_builder sample;

	sample.units_per_em = units;
	fonts::builder_add_glyph ( sample, advance );

	int32_t made = fonts::builder_add_glyph ( sample, advance );

	fonts::builder_rectangle ( sample.glyphs [ made ], 50, 0, 300, 400 );
	fonts::builder_map ( sample, code, static_cast < uint32_t > ( made ) );

	return fonts::builder_write ( sample, bytes ) && fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, font );

}

void tests::spares_draw_what_a_font_lacks ( check& report ) {

	stock::list < uint8_t > own_bytes;
	stock::list < uint8_t > other_bytes;
	fonts::face own;
	fonts::face other;
	fonts::spare_fonts spares;
	fonts::text_layout made;
	fonts::text_style style;

	if ( !report.expect ( spares_font ( 'A', 500, 1000, own_bytes, own ) && spares_font ( 0x0416, 1200, 2000, other_bytes, other ), "two fonts are built" ) )
		return;

	fonts::spares_lend ( spares, other, 40 );
	style.size = 10.0f;
	fonts::layout_text ( own, "A\xD0\x96" "A", 4, style, made );
	report.expect ( made.glyphs.count ( ) == 3 && made.glyphs [ 1 ].glyph == 0 && made.glyphs [ 1 ].spare == 0, "without spares a missing letter is the font's empty box" );
	own.spares = &spares;
	fonts::layout_text ( own, "A\xD0\x96" "A", 4, style, made );

	if ( !report.same ( made.glyphs.count ( ), 3, "all three letters are placed" ) )
		return;

	report.expect ( made.glyphs [ 0 ].spare == 0 && made.glyphs [ 1 ].spare == 1 && made.glyphs [ 2 ].spare == 0, "only the missing letter comes from the spare font" );
	report.expect ( made.glyphs [ 1 ].glyph != 0 && stock::abs ( made.glyphs [ 1 ].advance - 6.0f ) < 1e-4f, "at the size of the text, whatever units its font counts in" );
	report.expect ( stock::abs ( made.width - 16.0f ) < 1e-4f, "and the line is as wide as its letters" );
	report.expect ( fonts::spares_face_id ( own, 3, 0 ) == 3 && fonts::spares_face_id ( own, 3, 1 ) == 40, "each font keeps its own drawn glyphs" );
	report.same ( fonts::spares_find ( own, 0x4E00 ), 0, "a letter no font has stays an empty box" );

}

void tests::spares_keep_marks_with_their_letters ( check& report ) {

	stock::list < uint8_t > own_bytes;
	stock::list < uint8_t > other_bytes;
	fonts::face own;
	fonts::spare_fonts spares;
	fonts::text_layout made;
	fonts::text_style style;
	fonts::font_builder sample;

	spares.listed = true;
	spares.fonts.push ( fonts::spare_font ( ) );

	fonts::spare_font& other = spares.fonts.back ( );

	fonts::builder_add_glyph ( sample, 500 );
	fonts::builder_map ( sample, 0x0628, static_cast < uint32_t > ( fonts::builder_add_glyph ( sample, 500 ) ) );
	fonts::builder_map ( sample, 0x064E, static_cast < uint32_t > ( fonts::builder_add_glyph ( sample, 500 ) ) );
	other.tried = true;
	other.ready = true;

	bool opened = fonts::builder_write ( sample, other_bytes ) && fonts::face_open ( fonts::view { other_bytes.data ( ), other_bytes.count ( ) }, 0, other.font );

	if ( !report.expect ( opened && spares_font ( 0x064E, 500, 1000, own_bytes, own ), "a font with the mark and one with the letter too are built" ) )
		return;

	own.spares = &spares;
	style.size = 10.0f;
	fonts::layout_text ( own, "\xD8\xA8\xD9\x8E", 4, style, made );

	if ( report.same ( made.glyphs.count ( ), 2, "the letter and its mark are placed" ) )
		report.expect ( made.glyphs [ 0 ].spare == 1 && made.glyphs [ 1 ].spare == 1, "both from the font that has the letter" );

}

void tests::spares_come_from_a_style_sheet ( check& report ) {

	stock::list < uint8_t > plain_bytes;
	fonts::face plain;
	gui::stage on;
	gui::sheet made;

	for ( int32_t i = 0; i < 2; i++ ) {

		gui::sheet_font named;

		named.name = stock::text ( i == 0 ? "title" : "other" );
		made.fonts.push ( named );
		on.fonts [ i ].open = spares_font ( i == 0 ? 'B' : 0x0416, 500, 1000, on.fonts [ i ].bytes, on.fonts [ i ].face );
		on.fonts [ i ].id = 20 + static_cast < uint32_t > ( i );

	}

	if ( !report.expect ( on.fonts [ 0 ].open && on.fonts [ 1 ].open && spares_font ( 'A', 500, 1000, plain_bytes, plain ), "three fonts are built" ) )
		return;

	gui::stage_use_sheet ( on, made );
	gui::stage_begin ( on, &plain, 7, 640.0f, 360.0f );

	const fonts::face* shown = on.ui.font;

	if ( !report.expect ( shown != nullptr, "the interface has a font" ) )
		return;

	report.same ( fonts::spares_face_id ( *shown, 7, fonts::spares_find ( *shown, 0x0416 ) ), 21, "a letter the game's font lacks comes from the sheet's font that has it" );
	report.same ( fonts::spares_face_id ( on.fonts [ 0 ].face, 20, fonts::spares_find ( on.fonts [ 0 ].face, 0x0416 ) ), 21, "and so does one a class's font lacks" );
	gui::stage_end ( on );

	gui::sheet empty;

	gui::stage_use_sheet ( on, empty );
	gui::stage_begin ( on, &plain, 7, 640.0f, 360.0f );
	report.same ( fonts::spares_find ( *on.ui.font, 0x0416 ), 0, "a sheet without fonts lends none" );
	gui::stage_end ( on );

}

void tests::spares_come_in_order ( check& report ) {

	fonts::spare_fonts spares;
	stock::list < stock::text > files;

	files.push ( stock::text ( "/fonts/Another.ttf" ) );
	files.push ( stock::text ( "/fonts/seguisym.ttf" ) );
	files.push ( stock::text ( "/fonts/SEGOEUI.TTF" ) );
	fonts::spares_order ( spares, files );

	if ( !report.same ( spares.fonts.count ( ), 3, "every file is listed once" ) )
		return;

	report.same ( spares.fonts [ 0 ].path, "/fonts/SEGOEUI.TTF", "the preferred text font comes first, in any case" );
	report.same ( spares.fonts [ 1 ].path, "/fonts/seguisym.ttf", "then the font for symbols" );
	report.same ( spares.fonts [ 2 ].path, "/fonts/Another.ttf", "then all others" );

}

void tests::spares_skip_what_cannot_be_read ( check& report ) {

	fonts::face own;
	stock::list < uint8_t > bytes;
	fonts::spare_fonts spares;
	stock::list < stock::text > files;

	if ( !report.expect ( spares_font ( 'A', 500, 1000, bytes, own ), "a font is built" ) )
		return;

	files.push ( stock::text ( "no-such-folder/missing.ttf" ) );
	fonts::spares_order ( spares, files );
	own.spares = &spares;
	report.same ( fonts::spares_find ( own, 0x0416 ), 0, "a font that is not there is passed over" );
	report.expect ( spares.fonts [ 0 ].tried && !spares.fonts [ 0 ].ready, "and not tried again" );
	report.same ( fonts::spares_find ( own, '\n' ), 0, "a line end needs no font" );

}

void tests::spares_find_installed_fonts ( check& report ) {

	const uint32_t codes [ ] = { 0x4E2D, 0xD55C, 0x0915, 0x0E01, 0x2713 };
	const char* const files [ ] = { "msyh.ttc", "malgun.ttf", "Nirmala.ttc", "LeelawUI.ttf", "seguisym.ttf" };
	stock::list < uint8_t > bytes;
	fonts::face own;
	fonts::spare_fonts spares;
	int32_t tried = 0;

	if ( !fonts::system_open ( SYSTEM_TEXT_FILE, bytes, own ) )
		return report.skip ( "this machine has no Segoe UI" );

	own.spares = &spares;

	for ( int32_t i = 0; i < 5; i++ ) {

		stock::list < uint8_t > held;
		fonts::face there;

		if ( !fonts::system_open ( files [ i ], held, there ) || fonts::face_glyph ( own, codes [ i ] ) != 0 )
			continue;

		int32_t spare = fonts::spares_find ( own, codes [ i ] );

		tried++;
		report.expect ( spare > 0 && fonts::face_glyph ( fonts::spares_face ( own, spare ), codes [ i ] ) != 0, files [ i ] );

	}

	if ( tried == 0 )
		report.skip ( "this machine has none of the fonts it looks for" );

}

void tests::spares_tests ( suite& into ) {

	into.add ( "spares_draw_what_a_font_lacks", spares_draw_what_a_font_lacks );
	into.add ( "spares_keep_marks_with_their_letters", spares_keep_marks_with_their_letters );
	into.add ( "spares_come_from_a_style_sheet", spares_come_from_a_style_sheet );
	into.add ( "spares_come_in_order", spares_come_in_order );
	into.add ( "spares_skip_what_cannot_be_read", spares_skip_what_cannot_be_read );
	into.add ( "spares_find_installed_fonts", spares_find_installed_fonts );

}