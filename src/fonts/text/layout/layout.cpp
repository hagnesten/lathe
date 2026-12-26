#include "fonts/text/layout/layout.h"
#include "fonts/text/lines/lines.h"
#include "fonts/text/spares/spares.h"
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

	if ( lines_needed ( letters, amount ) ) {

		lines_layout ( font, letters, amount, style, out );

		return;

	}

	float pen = 0.0f;
	float baseline = out.ascent;
	float own_scale = scale;
	uint32_t previous = 0;
	int32_t previous_spare = 0;
	int32_t word = -1;
	int32_t at = 0;
	int32_t index = -1;
	stock::list < uint32_t > codes;
	stock::list < stock::wrap_place > places;

	if ( style.wrap > 0.0f ) {

		layout_codes ( letters, amount, codes );
		stock::wrapping_find ( codes.data ( ), codes.count ( ), places );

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

			continue;

		}

		uint32_t glyph = face_glyph ( font, code );
		int32_t spare = glyph == 0 ? spares_find ( font, code ) : 0;
		const face& used_font = spares_face ( font, spare );

		if ( spare != 0 ) {

			glyph = face_glyph ( used_font, code );
			scale = style.size / static_cast < float > ( used_font.units_per_em );

		}

		if ( spare != previous_spare )
			previous = 0;

		float advance = static_cast < float > ( face_glyph_metrics ( used_font, glyph ).advance ) * scale;
		float kern = previous ? static_cast < float > ( face_kerning ( used_font, previous, glyph ) ) * scale : 0.0f;

		scale = own_scale;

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

		made.glyph = glyph == 0 && code == ' ' ? SPARES_BLANK : glyph;
		made.x = pen + kern;
		made.y = baseline;
		made.advance = advance;
		made.cluster = cluster;
		made.spare = spare;
		out.glyphs.push ( made );
		pen += kern + advance;
		previous = glyph;
		previous_spare = spare;

		if ( code != ' ' )
			out.width = stock::max ( out.width, pen );

	}

	out.height = out.line_height * static_cast < float > ( out.lines );

}