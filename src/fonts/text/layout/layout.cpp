#include "fonts/text/layout/layout.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

void fonts::layout_places ( const char* letters, int32_t amount, stock::list < stock::wrap_place >& out ) {

	stock::list < uint32_t > codes;
	int32_t at = 0;

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( letters + at, amount - at, code );

		at += used > 0 ? used : 1;
		codes.push ( code );

	}

	stock::wrapping_find ( codes.data ( ), codes.count ( ), out );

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
	stock::list < stock::wrap_place > places;

	if ( style.wrap > 0.0f )
		layout_places ( letters, amount, places );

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

			continue;

		}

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

			pen -= shift;
			baseline += out.line_height;
			out.lines++;
			word = -1;

		}

		placed_glyph made;

		made.glyph = glyph;
		made.x = pen + kern;
		made.y = baseline;
		made.cluster = cluster;
		out.glyphs.push ( made );
		pen += kern + advance;
		previous = glyph;

		if ( code != ' ' )
			out.width = stock::max ( out.width, pen );

	}

	out.height = out.line_height * static_cast < float > ( out.lines );

}