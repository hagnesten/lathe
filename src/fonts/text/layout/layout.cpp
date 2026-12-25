#include "fonts/text/layout/layout.h"
#include "stock/characters/siding/siding.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void fonts::layout_codes ( const char* letters, int32_t amount, stock::list < uint32_t >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( letters + at, amount - at, code );

		at += used > 0 ? used : 1;
		out.push ( code );

	}

}

void fonts::layout_sides ( const char* letters, int32_t amount, text_sides& out ) {

	bool plain = true;

	for ( int32_t i = 0; i < amount && plain; i++ )
		plain = static_cast < uint8_t > ( letters [ i ] ) < 0x80u;

	if ( plain )
		return;

	layout_codes ( letters, amount, out.codes );
	out.needed = stock::siding_needed ( out.codes.data ( ), out.codes.count ( ) );

	if ( !out.needed )
		return;

	stock::list < uint8_t > levels;
	int32_t from = 0;

	while ( from < out.codes.count ( ) ) {

		int32_t end = from;

		while ( end < out.codes.count ( ) && out.codes [ end ] != '\n' )
			end++;

		end = stock::min ( end + 1, out.codes.count ( ) );

		int32_t base = stock::siding_levels ( out.codes.data ( ) + from, end - from, SIDING_AUTO, levels );

		for ( uint8_t level : levels ) {

			out.levels.push ( level );
			out.bases.push ( static_cast < uint8_t > ( base ) );

		}

		from = end;

	}

	out.starts.push ( 0 );

}

void fonts::layout_turn_line ( const face& font, text_sides& sides, int32_t line, float scale, text_layout& out ) {

	int32_t from = sides.starts [ line ];
	int32_t to = line + 1 < sides.starts.count ( ) ? sides.starts [ line + 1 ] : out.glyphs.count ( );

	if ( from >= to )
		return;

	int32_t first = sides.sources [ from ];
	int32_t last = sides.sources [ to - 1 ] + 1;
	uint8_t base = sides.bases [ first ];
	stock::list < uint8_t > levels;
	stock::list < int32_t > order;
	stock::list < placed_glyph > placed;
	uint32_t previous = 0;
	int32_t shown = to;
	float pen = 0.0f;

	stock::siding_end_line ( sides.codes.data ( ), first, last, base, sides.levels );

	while ( shown > from && sides.codes [ sides.sources [ shown - 1 ] ] == ' ' )
		shown--;

	for ( int32_t i = from; i < shown; i++ ) {

		levels.push ( sides.levels [ sides.sources [ i ] ] );
		out.glyphs [ i ].turned = levels.back ( ) % 2 == 1;

	}

	stock::siding_order ( levels, 0, levels.count ( ), order );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		placed_glyph made = out.glyphs [ from + order [ i ] ];

		pen += previous ? static_cast < float > ( face_kerning ( font, previous, made.glyph ) ) * scale : 0.0f;
		made.x = pen;
		pen += made.advance;
		previous = made.glyph;
		placed.push ( made );

	}

	float shift = base == 1 ? out.width - pen : 0.0f;

	for ( int32_t i = 0; i < placed.count ( ); i++ ) {

		placed [ i ].x += shift;
		out.glyphs [ from + i ] = placed [ i ];

	}

	for ( int32_t i = shown; i < to; i++ ) {

		placed_glyph& one = out.glyphs [ i ];

		one.turned = base == 1;
		shift -= one.advance;
		one.x = one.turned ? shift : pen;
		pen += one.advance;

	}

}

float fonts::layout_caret ( const text_layout& of, int32_t at ) {

	const placed_glyph* last = nullptr;

	for ( const placed_glyph& one : of.glyphs ) {

		if ( one.cluster == at )
			return one.turned ? one.x + one.advance : one.x;

		if ( one.cluster < at && ( !last || one.cluster > last->cluster ) )
			last = &one;

	}

	if ( !last )
		return 0.0f;

	return last->turned ? last->x : last->x + last->advance;

}

void fonts::layout_strips ( const text_layout& of, int32_t from, int32_t to, stock::list < text_strip >& out ) {

	out.clear ( );

	for ( const placed_glyph& one : of.glyphs ) {

		if ( one.cluster < from || one.cluster >= to || one.advance <= 0.0f )
			continue;

		bool goes_on = !out.empty ( ) && stock::abs ( out.back ( ).to - one.x ) < LAYOUT_STRIP_GAP * one.advance;

		if ( goes_on ) {

			out.back ( ).to = one.x + one.advance;

			continue;

		}

		text_strip made;

		made.from = one.x;
		made.to = one.x + one.advance;
		out.push ( made );

	}

}

void fonts::layout_text ( const face& font, const char* letters, int32_t amount, const text_style& style, text_layout& out ) {

	out = text_layout ( );

	if ( font.units_per_em <= 0 )
		return;

	float scale = style.size / static_cast < float > ( font.units_per_em );

	out.ascent = static_cast < float > ( font.ascender ) * scale;
	out.line_height = static_cast < float > ( font.ascender - font.descender + font.line_gap ) * scale * style.line_spacing;
	out.lines = 1;

	float pen = 0.0f;
	float baseline = out.ascent;
	uint32_t previous = 0;
	int32_t word = -1;
	int32_t at = 0;
	int32_t index = -1;
	text_sides sides;
	stock::list < stock::wrap_place > places;

	layout_sides ( letters, amount, sides );

	if ( style.wrap > 0.0f ) {

		if ( sides.codes.empty ( ) )
			layout_codes ( letters, amount, sides.codes );

		stock::wrapping_find ( sides.codes.data ( ), sides.codes.count ( ), places );

	}

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( letters + at, amount - at, code );
		int32_t cluster = at;

		at += used > 0 ? used : 1;
		index++;

		if ( index < places.count ( ) && places [ index ] == stock::wrap_place::MAY )
			word = out.glyphs.count ( );

		if ( code == '\r' )
			continue;

		if ( code == '\n' ) {

			out.lines++;
			pen = 0.0f;
			baseline += out.line_height;
			previous = 0;
			word = -1;

			if ( sides.needed )
				sides.starts.push ( out.glyphs.count ( ) );

			continue;

		}

		if ( sides.needed && sides.levels [ index ] % 2 == 1 )
			code = stock::siding_mirrored ( code );

		uint32_t glyph = face_glyph ( font, code );
		float advance = static_cast < float > ( face_glyph_metrics ( font, glyph ).advance ) * scale;
		float kern = previous ? static_cast < float > ( face_kerning ( font, previous, glyph ) ) * scale : 0.0f;

		if ( style.wrap > 0.0f && code != ' ' && word > 0 && pen + kern + advance > style.wrap ) {

			bool alone = word >= out.glyphs.count ( );
			float shift = alone ? pen : out.glyphs [ word ].x;

			if ( alone )
				kern = 0.0f;

			for ( int32_t i = word; i < out.glyphs.count ( ); i++ ) {

				out.glyphs [ i ].x -= shift;
				out.glyphs [ i ].y += out.line_height;

			}

			if ( sides.needed )
				sides.starts.push ( word );

			pen -= shift;
			baseline += out.line_height;
			out.lines++;
			word = -1;

		}

		placed_glyph made;

		made.glyph = glyph;
		made.x = pen + kern;
		made.y = baseline;
		made.advance = advance;
		made.cluster = cluster;
		out.glyphs.push ( made );
		pen += kern + advance;
		previous = glyph;

		if ( sides.needed )
			sides.sources.push ( index );

		if ( code != ' ' )
			out.width = stock::max ( out.width, pen );

	}

	out.height = out.line_height * static_cast < float > ( out.lines );

	for ( int32_t i = 0; i < sides.starts.count ( ); i++ )
		layout_turn_line ( font, sides, i, scale, out );

}