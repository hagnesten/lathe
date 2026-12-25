#include "tests/spanning_tests/spanning_tests.h"
#include "tests/text_tests/text_tests.h"
#include "workshop/spanning/spanning.h"
#include "workshop/writing/writing.h"
#include "stock/math/scalar/scalar.h"

void tests::spanning_keeps_plain_lines_on_the_grid ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::line_span span;
	stock::list < fonts::text_strip > strips;
	stock::text line ( "\tab" );

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	workshop::spanning_line ( &font, 10.0f, 7.0f, line, span );
	report.expect ( span.plain && span.layout.glyphs.empty ( ), "a plain line needs no layout" );
	report.expect ( workshop::spanning_x ( span, line, 2 ) == 7.0f * ( WRITING_TAB_WIDTH + 1 ), "its columns are cells of one width" );
	report.same ( workshop::spanning_column ( span, line, 7.0f * ( WRITING_TAB_WIDTH + 1 ) + 1.0f ), 2, "and a click finds the nearest" );
	report.same ( workshop::spanning_column ( span, line, -50.0f ), 0, "a click before the line is its start" );
	workshop::spanning_strips ( span, line, 1, 3, strips );
	report.expect ( strips.count ( ) == 1 && strips [ 0 ].to - strips [ 0 ].from == 14.0f, "a selection is one strip" );

}

void tests::spanning_follows_right_to_left_words ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::line_span span;
	stock::list < fonts::text_strip > strips;
	stock::text line ( "I \xD7\x90\xD7\x91 I" );

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	workshop::spanning_line ( &font, 10.0f, 7.0f, line, span );
	report.expect ( !span.plain, "a line with Hebrew is laid out" );

	float before = workshop::spanning_x ( span, line, 2 );
	float between = workshop::spanning_x ( span, line, 4 );

	report.expect ( between < before, "the caret goes left through a Hebrew word" );
	report.expect ( workshop::spanning_x ( span, line, line.size ( ) ) > before, "and ends at the right, after the last word" );
	report.same ( workshop::spanning_column ( span, line, between ), 4, "a click between its letters finds that place" );
	report.same ( workshop::spanning_column ( span, line, 1000.0f ), line.size ( ), "a click after the line is its end" );
	workshop::spanning_strips ( span, line, 2, 6, strips );
	report.expect ( strips.count ( ) == 1 && stock::abs ( strips [ 0 ].to - strips [ 0 ].from - 13.0f ) < 1e-3f, "selecting the word marks the word" );
	workshop::spanning_strips ( span, line, 0, 4, strips );
	report.same ( strips.count ( ), 2, "a selection that ends inside it is in two parts" );

}

void tests::spanning_keeps_tabs_before_other_scripts ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::line_span span;
	stock::text line ( "\t\xD7\x90" );

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	workshop::spanning_line ( &font, 10.0f, 2.5f, line, span );
	report.same ( span.layout.glyphs.count ( ), WRITING_TAB_WIDTH + 1, "a tab is as many spaces as in a plain line" );
	report.same ( span.shown.count ( ), line.size ( ) + 1, "every byte knows its place" );
	report.same ( span.shown [ 1 ], WRITING_TAB_WIDTH, "the letter comes after them" );

}

void tests::spanning_colors_every_letter_once ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::line_span span;
	fonts::text_layout first;
	fonts::text_layout second;
	stock::text line ( "I \xD7\x90\xD7\x91 I" );

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	workshop::spanning_line ( &font, 10.0f, 7.0f, line, span );
	workshop::spanning_part ( span, 0, 4, first );
	workshop::spanning_part ( span, 4, line.size ( ), second );
	report.same ( first.glyphs.count ( ) + second.glyphs.count ( ), span.layout.glyphs.count ( ), "two colors share out all letters of a line" );
	report.expect ( first.glyphs.count ( ) == 3, "each letter in the color of its own part" );

}

void tests::spanning_tests ( suite& into ) {

	into.add ( "spanning_keeps_plain_lines_on_the_grid", spanning_keeps_plain_lines_on_the_grid );
	into.add ( "spanning_follows_right_to_left_words", spanning_follows_right_to_left_words );
	into.add ( "spanning_keeps_tabs_before_other_scripts", spanning_keeps_tabs_before_other_scripts );
	into.add ( "spanning_colors_every_letter_once", spanning_colors_every_letter_once );

}