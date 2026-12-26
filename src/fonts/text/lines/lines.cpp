#include "fonts/text/lines/lines.h"
#include "fonts/text/placing/placing.h"
#include "fonts/text/shaping/shaping.h"
#include "fonts/text/spares/spares.h"
#include "stock/characters/kinds/kinds.h"
#include "stock/characters/linking/linking.h"
#include "stock/characters/siding/siding.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/utf/utf.h"

bool fonts::lines_needed ( const char* letters, int32_t amount ) {

	bool plain = true;

	for ( int32_t i = 0; i < amount && plain; i++ )
		plain = static_cast < uint8_t > ( letters [ i ] ) < 0x80u;

	if ( plain )
		return false;

	stock::list < uint32_t > codes;

	layout_codes ( letters, amount, codes );

	return stock::siding_needed ( codes.data ( ), codes.count ( ) ) || shaping_needed ( codes.data ( ), codes.count ( ) );

}

void fonts::lines_read ( const char* letters, int32_t amount, text_lines& out ) {

	int32_t at = 0;

	while ( at < amount ) {

		uint32_t code = 0;
		int32_t used = stock::utf8_read ( letters + at, amount - at, code );

		out.codes.push ( code );
		out.offsets.push ( at );
		at += used > 0 ? used : 1;

	}

	stock::wrapping_find ( out.codes.data ( ), out.codes.count ( ), out.places );

}

void fonts::lines_pick_fonts ( text_lines& of ) {

	for ( int32_t i = 0; i < of.codes.count ( ); i++ ) {

		uint32_t code = of.codes [ i ];
		stock::character_kind kind = stock::character_kind_of ( code );
		bool mark = kind == stock::character_kind::MARK || kind == stock::character_kind::ENCLOSING_MARK || ( i > 0 && of.codes [ i - 1 ] == LINES_JOINER );
		int32_t before = i > 0 ? of.spares [ i - 1 ] : 0;
		bool follows = i > 0 && ( kind == stock::character_kind::FORMAT || ( mark && face_glyph ( spares_face ( *of.font, before ), code ) != 0 ) );

		int32_t colored = !follows && i + 1 < of.codes.count ( ) && of.codes [ i + 1 ] == SPARES_COLORED ? spares_colored ( *of.font, code ) : 0;

		if ( follows || colored > 0 )
			of.spares.push ( follows ? before : colored );
		else
			of.spares.push ( face_glyph ( *of.font, code ) == 0 ? spares_find ( *of.font, code ) : 0 );

	}

}

uint32_t fonts::lines_script ( const text_lines& of, int32_t from, int32_t to ) {

	for ( int32_t i = from; i < to; i++ ) {

		uint32_t script = stock::character_script_of ( of.codes [ i ] );

		if ( script )
			return script;

	}

	return tag ( "latn" );

}

int32_t fonts::lines_run_end ( const text_lines& of, int32_t from, int32_t to, uint32_t script ) {

	int32_t end = from;

	while ( end < to ) {

		uint32_t here = stock::character_script_of ( of.codes [ end ] );

		if ( of.levels [ end ] != of.levels [ from ] || of.spares [ end ] != of.spares [ from ] || ( here && here != script ) )
			break;

		end++;

	}

	return end;

}

void fonts::lines_shape ( text_lines& of, int32_t from, int32_t to, uint32_t script ) {

	const face& font = spares_face ( *of.font, of.spares [ from ] );
	float scale = of.size / static_cast < float > ( font.units_per_em );
	bool turned = of.levels [ from ] % 2 == 1;
	int32_t first = of.pieces.count ( );
	stock::list < uint32_t > codes;
	stock::list < int32_t > made_at;
	shaping_run shaped;
	placing_run placed;

	for ( int32_t i = from; i < to; i++ )
		codes.push ( turned ? stock::siding_mirrored ( of.codes [ i ] ) : of.codes [ i ] );

	shaping_glyphs ( font, codes.data ( ), codes.count ( ), script, shaped );
	placing_glyphs ( shaped, script, turned, placed );

	for ( int32_t i = 0; i < shaped.glyphs.count ( ); i++ ) {

		const shaped_glyph& one = shaped.glyphs [ i ];
		const glyph_place& place = placed.places [ i ];
		stock::character_kind kind = stock::character_kind_of ( one.code );
		bool hidden = kind == stock::character_kind::FORMAT || kind == stock::character_kind::CONTROL;
		bool mark = shaping_glyph_class ( font, one.glyph ) == glyph_class::MARK || kind == stock::character_kind::MARK || kind == stock::character_kind::ENCLOSING_MARK;

		made_at.push ( hidden ? -1 : of.pieces.count ( ) );

		if ( hidden )
			continue;

		line_piece made;

		made.glyph = one.glyph == 0 && one.code == ' ' ? SPARES_BLANK : one.glyph;
		made.code = from + one.start;
		made.held_by = place.held_by >= 0 ? made_at [ place.held_by ] : -1;
		made.spare = of.spares [ from ];
		made.x = static_cast < float > ( place.x ) * scale;
		made.y = static_cast < float > ( place.y ) * scale;

		if ( !mark || shaped.keeps_widths )
			made.advance = static_cast < float > ( face_glyph_metrics ( font, one.glyph ).advance + place.advance ) * scale;
		else if ( shaped.widens_marks )
			made.advance = static_cast < float > ( place.advance ) * scale;

		if ( made.held_by < first )
			made.held_by = -1;

		of.pieces.push ( made );

	}

}

void fonts::lines_end ( text_lines& of, int32_t from, int32_t to, int32_t base ) {

	text_line made;

	made.from = from;
	made.to = to;
	made.shown = to;
	made.base = base;

	while ( made.shown > from && of.codes [ of.pieces [ made.shown - 1 ].code ] == ' ' )
		made.shown--;

	of.lines.push ( made );

}

void fonts::lines_fit ( text_lines& of, int32_t from, int32_t base, float wrap ) {

	int32_t start = from;
	int32_t word = from;
	float pen = 0.0f;

	for ( int32_t i = from; i < of.pieces.count ( ); i++ ) {

		const line_piece& one = of.pieces [ i ];
		bool begins = i > start && one.code != of.pieces [ i - 1 ].code;

		if ( begins && of.places [ one.code ] == stock::wrap_place::MAY )
			word = i;

		if ( wrap > 0.0f && word > start && of.codes [ one.code ] != ' ' && pen + one.advance > wrap ) {

			lines_end ( of, start, word, base );
			start = word;
			pen = 0.0f;

			for ( int32_t k = start; k < i; k++ )
				pen += of.pieces [ k ].advance;

		}

		pen += one.advance;

	}

	lines_end ( of, start, of.pieces.count ( ), base );

}

void fonts::lines_place ( text_lines& of, const text_line& line, float baseline, text_layout& out ) {

	if ( line.from >= line.to )
		return;

	stock::list < uint8_t > levels;
	stock::list < int32_t > order;
	float pen = 0.0f;

	stock::siding_end_line ( of.codes.data ( ), of.pieces [ line.from ].code, of.pieces [ line.to - 1 ].code + 1, line.base, of.levels );

	for ( int32_t i = line.from; i < line.shown; i++ )
		levels.push ( of.levels [ of.pieces [ i ].code ] );

	stock::siding_order ( levels, 0, levels.count ( ), order );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		line_piece& one = of.pieces [ line.from + order [ i ] ];

		one.at = pen + one.x;
		pen += one.advance;

	}

	float shift = line.base == 1 ? out.width - pen : 0.0f;
	float before = shift;
	float after = pen;

	for ( int32_t i = line.from; i < line.shown; i++ ) {

		line_piece& one = of.pieces [ i ];

		if ( one.held_by >= line.from ) {

			one.at = of.pieces [ one.held_by ].at + one.x;
			one.y += of.pieces [ one.held_by ].y;

		}

	}

	for ( int32_t i = 0; i < line.to - line.from; i++ ) {

		bool trailing = i >= order.count ( );
		const line_piece& one = of.pieces [ line.from + ( trailing ? i : order [ i ] ) ];
		placed_glyph made;

		made.glyph = one.glyph;
		made.x = one.at + shift;
		made.y = baseline - one.y;
		made.advance = one.advance;
		made.cluster = of.offsets [ one.code ];
		made.spare = one.spare;
		made.turned = trailing ? line.base == 1 : of.levels [ one.code ] % 2 == 1;

		if ( trailing ) {

			before -= one.advance;
			made.x = made.turned ? before : after;
			after += one.advance;

		}

		out.glyphs.push ( made );

	}

}

void fonts::lines_layout ( const face& font, const char* letters, int32_t amount, const text_style& style, text_layout& out ) {

	text_lines of;
	int32_t from = 0;

	of.font = &font;
	of.size = style.size;
	lines_read ( letters, amount, of );
	lines_pick_fonts ( of );

	while ( from <= of.codes.count ( ) ) {

		stock::list < uint8_t > levels;
		int32_t first = of.pieces.count ( );
		int32_t end = from;

		while ( end < of.codes.count ( ) && of.codes [ end ] != '\n' )
			end++;

		int32_t whole = stock::min ( end + 1, of.codes.count ( ) );
		int32_t base = stock::siding_levels ( of.codes.data ( ) + from, whole - from, SIDING_AUTO, levels );

		for ( uint8_t level : levels )
			of.levels.push ( level );

		for ( int32_t at = from; at < end; ) {

			uint32_t script = lines_script ( of, at, end );
			int32_t until = lines_run_end ( of, at, end, script );

			lines_shape ( of, at, until, script );
			at = until;

		}

		lines_fit ( of, first, base, style.wrap );
		from = end + 1;

	}

	for ( const text_line& line : of.lines ) {

		float wide = 0.0f;

		for ( int32_t i = line.from; i < line.shown; i++ )
			wide += of.pieces [ i ].advance;

		out.width = stock::max ( out.width, wide );

	}

	out.lines = of.lines.count ( );
	out.height = out.line_height * static_cast < float > ( out.lines );

	for ( int32_t i = 0; i < of.lines.count ( ); i++ )
		lines_place ( of, of.lines [ i ], out.ascent + out.line_height * static_cast < float > ( i ), out );

}