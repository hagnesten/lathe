#include "workshop/spanning/spanning.h"
#include "workshop/writing/writing.h"
#include "stock/characters/joining/joining.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool workshop::spanning_plain ( const stock::text& line ) {

	for ( int32_t i = 0; i < line.size ( ); i++ )
		if ( static_cast < uint8_t > ( line [ i ] ) >= 0x80u )
			return false;

	return true;

}

void workshop::spanning_line ( const fonts::face* font, float size, float advance, const stock::text& line, line_span& out ) {

	out = line_span ( );
	out.advance = advance;
	out.plain = !font || spanning_plain ( line );

	if ( out.plain )
		return;

	stock::writer words;
	fonts::text_style style;
	int32_t column = 0;

	for ( int32_t i = 0; i < line.size ( ); i++ ) {

		uint8_t code = static_cast < uint8_t > ( line [ i ] );

		out.shown.push ( words.size ( ) );

		if ( line [ i ] == '\t' ) {

			int32_t next = ( column / WRITING_TAB_WIDTH + 1 ) * WRITING_TAB_WIDTH;

			words.repeat ( ' ', next - column );
			column = next;

			continue;

		}

		words.letter ( line [ i ] );

		if ( ( code & 0xC0u ) != 0x80u )
			column++;

	}

	out.shown.push ( words.size ( ) );
	style.size = size;
	fonts::layout_text ( *font, words.get ( ), words.size ( ), style, out.layout );

}

float workshop::spanning_x ( const line_span& of, const stock::text& line, int32_t column ) {

	if ( of.plain )
		return static_cast < float > ( writing_visual ( line, column ) ) * of.advance;

	return fonts::layout_caret ( of.layout, of.shown [ stock::clamp ( column, 0, of.shown.count ( ) - 1 ) ] );

}

int32_t workshop::spanning_column ( const line_span& of, const stock::text& line, float x ) {

	if ( of.plain )
		return writing_column_at ( line, stock::max ( 0, static_cast < int32_t > ( stock::round ( x / of.advance ) ) ) );

	int32_t best = 0;
	int32_t at = 0;
	float nearest = stock::abs ( spanning_x ( of, line, 0 ) - x );

	while ( at < line.size ( ) ) {

		at = stock::joining_next ( line.get ( ), line.size ( ), at );

		float away = stock::abs ( spanning_x ( of, line, at ) - x );

		if ( away < nearest ) {

			nearest = away;
			best = at;

		}

	}

	return best;

}

void workshop::spanning_strips ( const line_span& of, const stock::text& line, int32_t from, int32_t to, stock::list < fonts::text_strip >& out ) {

	out.clear ( );

	if ( from >= to )
		return;

	if ( !of.plain ) {

		int32_t last = of.shown.count ( ) - 1;

		fonts::layout_strips ( of.layout, of.shown [ stock::clamp ( from, 0, last ) ], of.shown [ stock::clamp ( to, 0, last ) ], out );

		return;

	}

	fonts::text_strip made;

	made.from = spanning_x ( of, line, from );
	made.to = spanning_x ( of, line, to );
	out.push ( made );

}

void workshop::spanning_part ( const line_span& of, int32_t from, int32_t to, fonts::text_layout& out ) {

	int32_t last = of.shown.count ( ) - 1;

	out = fonts::text_layout ( );
	out.ascent = of.layout.ascent;
	out.width = of.layout.width;
	out.height = of.layout.height;
	out.line_height = of.layout.line_height;
	out.lines = of.layout.lines;

	if ( last < 0 )
		return;

	int32_t first = of.shown [ stock::clamp ( from, 0, last ) ];
	int32_t end = of.shown [ stock::clamp ( to, 0, last ) ];

	for ( const fonts::placed_glyph& one : of.layout.glyphs )
		if ( one.cluster >= first && one.cluster < end )
			out.glyphs.push ( one );

}