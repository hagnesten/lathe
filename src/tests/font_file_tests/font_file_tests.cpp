#include "tests/font_file_tests/font_file_tests.h"
#include "fonts/file/cmap/cmap.h"
#include "fonts/file/cff/cff.h"
#include "fonts/file/kern/kern.h"
#include "fonts/outline/path/path.h"
#include "stock/math/scalar/scalar.h"

void tests::font_sample ( fonts::font_builder& into, bool cff ) {

	into = fonts::font_builder ( );
	into.family = "Lathe T\xC3\xABst";
	into.style = "Regular";
	into.cff = cff;

	int32_t missing = fonts::builder_add_glyph ( into, 500 );
	int32_t a = fonts::builder_add_glyph ( into, 600 );
	int32_t b = fonts::builder_add_glyph ( into, 550 );
	int32_t c = fonts::builder_add_glyph ( into, 600 );
	int32_t d = fonts::builder_add_glyph ( into, 450 );
	int32_t e = fonts::builder_add_glyph ( into, 1150 );
	int32_t space = fonts::builder_add_glyph ( into, 250 );

	fonts::builder_rectangle ( into.glyphs [ missing ], 50, 0, 450, 700 );
	fonts::builder_rectangle ( into.glyphs [ a ], 100, 0, 500, 700 );
	fonts::builder_rectangle ( into.glyphs [ b ], 0, 0, 200, 300 );
	fonts::builder_rectangle ( into.glyphs [ b ], 300, 0, 500, 300 );

	fonts::builder_point bowl [ 4 ] = { { 0, 0, true }, { 0, 500, false }, { 500, 500, true }, { 500, 0, true } };
	fonts::builder_point round [ 4 ] = { { 0, 0, false }, { 0, 400, false }, { 400, 400, false }, { 400, 0, false } };

	fonts::builder_contour ( into.glyphs [ c ], bowl, 4 );
	fonts::builder_contour ( into.glyphs [ d ], round, 4 );
	into.glyphs [ e ].parts.push ( fonts::builder_part { static_cast < uint32_t > ( a ), 0, 0, 1.0f } );
	into.glyphs [ e ].parts.push ( fonts::builder_part { static_cast < uint32_t > ( b ), 600, 100, 1.0f } );

	fonts::builder_map ( into, 'A', static_cast < uint32_t > ( a ) );
	fonts::builder_map ( into, 'B', static_cast < uint32_t > ( b ) );
	fonts::builder_map ( into, 'C', static_cast < uint32_t > ( c ) );
	fonts::builder_map ( into, 'D', static_cast < uint32_t > ( d ) );
	fonts::builder_map ( into, 'E', static_cast < uint32_t > ( e ) );
	fonts::builder_map ( into, ' ', static_cast < uint32_t > ( space ) );
	fonts::builder_map ( into, 0x1F600, static_cast < uint32_t > ( d ) );
	fonts::builder_kern ( into, static_cast < uint32_t > ( a ), static_cast < uint32_t > ( b ), -50 );
	fonts::builder_kern ( into, static_cast < uint32_t > ( b ), static_cast < uint32_t > ( a ), -30 );

}

bool tests::font_sample_bytes ( stock::list < uint8_t >& out, bool cff ) {

	fonts::font_builder sample;

	font_sample ( sample, cff );

	return fonts::builder_write ( sample, out );

}

fonts::view tests::font_view ( const stock::list < uint8_t >& bytes ) {

	return fonts::view { bytes.data ( ), bytes.count ( ) };

}

void tests::font_exercise ( const fonts::view& file ) {

	int32_t faces = fonts::face_count ( file );

	for ( int32_t index = 0; index < faces && index < 4; index++ ) {

		fonts::face font;

		if ( !fonts::face_open ( file, index, font ) )
			continue;

		fonts::outline shape;
		uint32_t codes [ 8 ] = { 0, 'A', 'B', 'C', 'E', ' ', 0x1F600, 0xFFFF };

		for ( uint32_t code : codes )
			fonts::face_glyph ( font, code, 0xFE00 );

		for ( int32_t glyph = 0; glyph < font.glyph_count && glyph < 64; glyph++ ) {

			fonts::face_glyph_metrics ( font, static_cast < uint32_t > ( glyph ) );
			fonts::face_outline ( font, static_cast < uint32_t > ( glyph ), shape );
			fonts::outline_extent ( shape );
			fonts::face_kerning ( font, static_cast < uint32_t > ( glyph ), 2 );

		}

		fonts::face_family ( font );
		fonts::face_style ( font );

	}

}

void tests::built_font_opens_with_its_metrics ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	report.expect ( font_sample_bytes ( bytes, false ), "the sample font is written" );
	report.same ( fonts::face_count ( font_view ( bytes ) ), 1, "a plain font holds one face" );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the sample font opens" ) )
		return;

	fonts::face other;

	report.expect ( !fonts::face_open ( font_view ( bytes ), 1, other ), "a plain font has no second face" );
	report.same ( font.units_per_em, 1000, "units per em" );
	report.same ( font.glyph_count, 7, "glyph count" );
	report.same ( font.ascender, 800, "ascender" );
	report.same ( font.descender, -200, "descender" );
	report.same ( font.line_gap, 90, "line gap" );
	report.same ( font.x_height, 400, "x height" );
	report.same ( font.cap_height, 560, "cap height" );
	report.same ( font.weight, 400, "weight" );
	report.same ( font.underline_position, -100, "underline position" );
	report.same ( font.underline_thickness, 50, "underline thickness" );
	report.same ( font.x_least, 0, "box left" );
	report.same ( font.x_most, 1100, "box right" );
	report.same ( font.y_most, 700, "box top" );
	report.same ( fonts::face_glyph ( font, 'A' ), 1, "A maps to glyph 1" );
	report.same ( fonts::face_glyph ( font, 'E' ), 5, "E maps to glyph 5" );
	report.same ( fonts::face_glyph ( font, 'Z' ), 0, "an unmapped code gives glyph 0" );
	report.same ( fonts::face_glyph ( font, 0x1F600 ), 4, "a code past the basic plane maps through format 12" );
	report.same ( font.map.format, 12, "format 12 is chosen over format 4" );

	fonts::glyph_metrics a = fonts::face_glyph_metrics ( font, 1 );
	fonts::glyph_metrics space = fonts::face_glyph_metrics ( font, 6 );

	report.same ( a.advance, 600, "A advance" );
	report.same ( a.left_bearing, 100, "A left bearing" );
	report.same ( a.vertical_advance, 1000, "vertical advance falls back to the line height" );
	report.same ( a.top_bearing, 100, "top bearing falls back to the ascender minus the box top" );
	report.same ( space.advance, 250, "space advance" );
	report.same ( fonts::face_glyph_metrics ( font, 99 ).advance, 0, "a glyph past the end has no metrics" );

}

void tests::built_font_gives_outlines_with_exact_areas ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::outline shape;

	font_sample_bytes ( bytes, false );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the sample font opens" ) )
		return;

	report.expect ( fonts::face_outline ( font, 1, shape ), "A has an outline" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 280000.0, 0.001, "A is a 400 by 700 rectangle" );
	report.expect ( fonts::outline_area ( shape ) < 0.0, "TrueType outer contours run clockwise" );

	fonts::extent box = fonts::outline_extent ( shape );

	report.close ( box.x_least, 100.0, 0.0, "A box left" );
	report.close ( box.y_most, 700.0, 0.0, "A box top" );
	report.expect ( fonts::face_outline ( font, 2, shape ), "B has an outline" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 120000.0, 0.001, "B is two 200 by 300 rectangles" );
	report.expect ( fonts::face_outline ( font, 3, shape ), "C has an outline" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 125000.0 + 250000.0 / 3.0, 0.01, "a quadratic bowl adds two thirds of its hull" );
	report.expect ( fonts::face_outline ( font, 4, shape ), "D has an outline" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 80000.0 + 160000.0 / 3.0, 0.01, "all off-curve points get implied midpoints" );
	report.same ( shape.steps.count ( ), 5, "four implied curves after one move" );
	report.expect ( fonts::face_outline ( font, 6, shape ) && shape.empty ( ), "space has an empty outline" );
	report.expect ( !fonts::face_outline ( font, 7, shape ), "a glyph past the end has no outline" );

}

void tests::composite_glyphs_place_their_parts ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;
	fonts::outline shape;

	font_sample_bytes ( bytes, false );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the sample font opens" ) )
		return;

	report.expect ( fonts::face_outline ( font, 5, shape ), "E has an outline" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 400000.0, 0.001, "E holds A and B" );

	fonts::extent box = fonts::outline_extent ( shape );

	report.close ( box.x_most, 1100.0, 0.0, "B is moved right by 600" );
	report.close ( box.y_least, 0.0, 0.0, "A keeps its place" );

	fonts::font_builder scaled;

	font_sample ( scaled, false );
	scaled.glyphs [ 5 ].parts [ 1 ].scale = 0.5f;
	fonts::builder_write ( scaled, bytes );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the scaled font opens" ) )
		return;

	fonts::face_outline ( font, 5, shape );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 280000.0 + 30000.0, 0.001, "a half-scaled part has a quarter of the area" );

	fonts::font_builder looped;

	font_sample ( looped, false );
	looped.glyphs [ 5 ].parts [ 1 ].glyph = 5;
	fonts::builder_write ( looped, bytes );
	report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the looped font opens" );
	report.expect ( !fonts::face_outline ( font, 5, shape ), "a glyph that holds itself is refused" );
	report.expect ( shape.empty ( ), "a refused glyph leaves no outline" );

}

void tests::kern_table_gives_pair_values ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	font_sample_bytes ( bytes, false );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the sample font opens" ) )
		return;

	report.same ( fonts::face_kerning ( font, 1, 2 ), -50, "A then B" );
	report.same ( fonts::face_kerning ( font, 2, 1 ), -30, "B then A" );
	report.same ( fonts::face_kerning ( font, 1, 1 ), 0, "A then A has no pair" );

	stock::list < uint8_t > apple;

	fonts::builder_u32 ( apple, 0x00010000u );
	fonts::builder_u32 ( apple, 1 );
	fonts::builder_u32 ( apple, 8 + 8 + 12 );
	fonts::builder_u16 ( apple, 0x0000 );
	fonts::builder_u16 ( apple, 0 );
	fonts::builder_u16 ( apple, 2 );
	fonts::builder_u16 ( apple, 12 );
	fonts::builder_u16 ( apple, 1 );
	fonts::builder_u16 ( apple, 0 );
	fonts::builder_u16 ( apple, 3 );
	fonts::builder_u16 ( apple, 4 );
	fonts::builder_u16 ( apple, static_cast < uint32_t > ( -20 ) );
	fonts::builder_u16 ( apple, 3 );
	fonts::builder_u16 ( apple, 9 );
	fonts::builder_u16 ( apple, 15 );
	report.same ( fonts::kern_value ( font_view ( apple ), 3, 4 ), -20, "the Apple header is read" );
	report.same ( fonts::kern_value ( font_view ( apple ), 3, 9 ), 15, "the last Apple pair is found" );
	report.same ( fonts::kern_value ( font_view ( apple ), 4, 3 ), 0, "pairs are ordered" );

}

void tests::names_decode_to_utf8 ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	font_sample_bytes ( bytes, false );

	if ( !report.expect ( fonts::face_open ( font_view ( bytes ), 0, font ), "the sample font opens" ) )
		return;

	report.same ( fonts::face_family ( font ), "Lathe T\xC3\xABst", "family name round trips through UTF-16" );
	report.same ( fonts::face_style ( font ), "Regular", "style name" );
	report.same ( fonts::face_name ( font, FACE_NAME_FULL ), "Lathe T\xC3\xABst Regular", "full name" );
	report.same ( fonts::face_name ( font, FACE_NAME_POSTSCRIPT ), "LatheT\xC3\xABst-Regular", "PostScript name" );
	report.same ( fonts::face_name ( font, 300 ), "", "a missing name is empty" );

}

void tests::cff_font_gives_the_same_outlines_as_glyf ( check& report ) {

	stock::list < uint8_t > plain;
	stock::list < uint8_t > compact;
	fonts::face left;
	fonts::face right;

	report.expect ( font_sample_bytes ( plain, false ) && font_sample_bytes ( compact, true ), "both fonts are written" );

	if ( !report.expect ( fonts::face_open ( font_view ( plain ), 0, left ) && fonts::face_open ( font_view ( compact ), 0, right ), "both fonts open" ) )
		return;

	report.expect ( right.has_cff, "the CFF table is read" );
	report.same ( right.glyph_count, left.glyph_count, "same glyph count" );

	for ( uint32_t glyph = 0; glyph < static_cast < uint32_t > ( left.glyph_count ); glyph++ ) {

		fonts::outline a;
		fonts::outline b;
		float width = 0.0f;

		bool both = fonts::face_outline ( left, glyph, a ) && fonts::face_outline ( right, glyph, b );

		report.expect ( both, "every glyph has both outlines" );
		report.close ( fonts::outline_area ( b ), fonts::outline_area ( a ), 0.5, "CFF and glyf areas agree" );

		fonts::extent box_a = fonts::outline_extent ( a );
		fonts::extent box_b = fonts::outline_extent ( b );

		report.close ( box_b.x_least, box_a.x_least, 0.01, "CFF and glyf boxes agree on the left" );
		report.close ( box_b.y_most, box_a.y_most, 0.01, "CFF and glyf boxes agree on the top" );
		fonts::cff_outline ( right.charstrings, glyph, b, width );
		report.close ( width, fonts::face_glyph_metrics ( left, glyph ).advance, 0.0, "the charstring width is the advance" );

	}

}

void tests::cff_charstrings_handle_every_curve_operator ( check& report ) {

	stock::list < stock::list < uint8_t > > programs;
	stock::list < stock::list < uint8_t > > none;
	stock::list < uint8_t >& code = programs.emplace ( );
	stock::list < uint8_t > code_index;
	stock::list < uint8_t > empty_index;
	fonts::cff_font font;

	auto put = [ & ] ( const int32_t* given, int32_t count, int32_t op ) {

		for ( int32_t i = 0; i < count; i++ )
			fonts::builder_cff_number ( code, static_cast < float > ( given [ i ] ) );

		if ( op >= 1200 ) {

			fonts::builder_u8 ( code, 12 );
			fonts::builder_u8 ( code, static_cast < uint32_t > ( op - 1200 ) );

		} else {

			fonts::builder_u8 ( code, static_cast < uint32_t > ( op ) );

		}

	};

	int32_t stems [ 5 ] = { 500, 10, 20, 30, 40 };
	int32_t mask [ 2 ] = { 50, 60 };
	int32_t move [ 2 ] = { 10, 20 };
	int32_t lines [ 3 ] = { 100, 50, -30 };
	int32_t rise [ 1 ] = { 40 };
	int32_t curve [ 6 ] = { 10, 20, 30, 40, 50, 60 };
	int32_t flat [ 5 ] = { 7, 10, 20, 30, 40 };
	int32_t steep [ 5 ] = { 3, 10, 20, 30, 40 };
	int32_t turn [ 5 ] = { 10, 20, 30, 40, 50 };
	int32_t back [ 4 ] = { 10, 20, 30, 40 };
	int32_t curve_line [ 8 ] = { 1, 2, 3, 4, 5, 6, 7, 8 };
	int32_t line_curve [ 8 ] = { 1, 1, 1, 2, 3, 4, 5, 6 };
	int32_t flex [ 13 ] = { 10, 0, 10, 0, 10, 0, 10, 0, 10, 0, 10, 0, 50 };
	int32_t hflex [ 7 ] = { 5, 5, 5, 5, 5, 5, 5 };
	int32_t hflex1 [ 9 ] = { 1, 1, 1, 1, 1, 1, 1, 1, 1 };
	int32_t flex1 [ 11 ] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 9 };

	put ( stems, 5, 18 );
	put ( mask, 2, 19 );
	fonts::builder_u8 ( code, 0xFF );
	put ( move, 2, 21 );
	put ( lines, 3, 6 );
	put ( rise, 1, 7 );
	put ( curve, 6, 8 );
	put ( flat, 5, 27 );
	put ( steep, 5, 26 );
	put ( turn, 5, 31 );
	put ( back, 4, 30 );
	put ( curve_line, 8, 24 );
	put ( line_curve, 8, 25 );
	put ( flex, 13, 1235 );
	put ( hflex, 7, 1234 );
	put ( hflex1, 9, 1236 );
	put ( flex1, 11, 1237 );
	put ( nullptr, 0, 14 );

	fonts::builder_cff_index ( code_index, programs );
	fonts::builder_cff_index ( empty_index, none );
	fonts::cff_index_read ( font_view ( code_index ), 0, font.char_strings );
	fonts::cff_index_read ( font_view ( empty_index ), 0, font.global_subrs );

	fonts::outline shape;
	float width = 0.0f;

	if ( !report.expect ( fonts::cff_outline ( font, 0, shape, width ), "the charstring runs" ) )
		return;

	report.close ( width, 500.0, 0.0, "the odd stem argument is the width" );
	report.same ( shape.steps.count ( ), 22, "one move, six lines and fifteen curves" );
	report.close ( shape.points.back ( ).x, 525.0, 0.0, "the pen ends at x 525" );
	report.close ( shape.points.back ( ).y, 504.0, 0.0, "the pen ends at y 504" );

	stock::list < stock::list < uint8_t > > selfish;
	stock::list < uint8_t > selfish_index;
	stock::list < uint8_t >& call = selfish.emplace ( );

	fonts::builder_cff_number ( call, -107.0f );
	fonts::builder_u8 ( call, 29 );
	fonts::builder_cff_index ( selfish_index, selfish );
	fonts::cff_index_read ( font_view ( selfish_index ), 0, font.global_subrs );
	fonts::cff_index_read ( font_view ( selfish_index ), 0, font.char_strings );
	report.expect ( !fonts::cff_outline ( font, 0, shape, width ), "a subroutine that calls itself stops at the depth limit" );

}

void tests::cmap_formats_six_thirteen_and_fourteen_map_codes ( check& report ) {

	stock::list < uint8_t > table;

	fonts::builder_u16 ( table, 0 );
	fonts::builder_u16 ( table, 3 );
	fonts::builder_u16 ( table, 0 );
	fonts::builder_u16 ( table, 5 );
	fonts::builder_u32 ( table, 28 );
	fonts::builder_u16 ( table, 3 );
	fonts::builder_u16 ( table, 1 );
	fonts::builder_u32 ( table, 28 + 38 );
	fonts::builder_u16 ( table, 3 );
	fonts::builder_u16 ( table, 10 );
	fonts::builder_u32 ( table, 28 + 38 + 16 );

	fonts::builder_u16 ( table, 14 );
	fonts::builder_u32 ( table, 38 );
	fonts::builder_u32 ( table, 1 );
	fonts::builder_u8 ( table, 0x00 );
	fonts::builder_u16 ( table, 0xFE00 );
	fonts::builder_u32 ( table, 21 );
	fonts::builder_u32 ( table, 29 );
	fonts::builder_u32 ( table, 1 );
	fonts::builder_u8 ( table, 0 );
	fonts::builder_u16 ( table, 0x2000 );
	fonts::builder_u8 ( table, 2 );
	fonts::builder_u32 ( table, 1 );
	fonts::builder_u8 ( table, 0 );
	fonts::builder_u16 ( table, 0x41 );
	fonts::builder_u16 ( table, 9 );

	fonts::builder_u16 ( table, 6 );
	fonts::builder_u16 ( table, 16 );
	fonts::builder_u16 ( table, 0 );
	fonts::builder_u16 ( table, 0x41 );
	fonts::builder_u16 ( table, 3 );
	fonts::builder_u16 ( table, 5 );
	fonts::builder_u16 ( table, 6 );
	fonts::builder_u16 ( table, 7 );

	fonts::builder_u16 ( table, 13 );
	fonts::builder_u16 ( table, 0 );
	fonts::builder_u32 ( table, 16 + 24 );
	fonts::builder_u32 ( table, 0 );
	fonts::builder_u32 ( table, 2 );
	fonts::builder_u32 ( table, 0x41 );
	fonts::builder_u32 ( table, 0x5A );
	fonts::builder_u32 ( table, 3 );
	fonts::builder_u32 ( table, 0x2000 );
	fonts::builder_u32 ( table, 0x2002 );
	fonts::builder_u32 ( table, 4 );

	fonts::cmap_table map;

	if ( !report.expect ( fonts::cmap_open ( font_view ( table ), map ), "the cmap opens" ) )
		return;

	report.same ( map.format, 13, "format 13 under 3,10 wins" );
	report.same ( fonts::cmap_glyph ( map, 'A', 0 ), 3, "format 13 maps A" );
	report.same ( fonts::cmap_glyph ( map, 'Z', 0 ), 3, "format 13 maps a whole range to one glyph" );
	report.same ( fonts::cmap_glyph ( map, 0x2001, 0 ), 4, "format 13 second range" );
	report.same ( fonts::cmap_glyph ( map, 0x2003, 0 ), 0, "past the last range" );
	report.same ( fonts::cmap_glyph ( map, 'A', 0xFE00 ), 9, "a non-default variation picks its own glyph" );
	report.same ( fonts::cmap_glyph ( map, 0x2001, 0xFE00 ), 4, "a default variation keeps the plain glyph" );
	report.same ( fonts::cmap_variant ( map, 0x2002, 0xFE00 ), CMAP_DEFAULT_VARIANT, "the default range covers its extra count" );
	report.same ( fonts::cmap_variant ( map, 0x2003, 0xFE00 ), CMAP_NO_VARIANT, "past the default range" );
	report.same ( fonts::cmap_variant ( map, 'A', 0xFE01 ), CMAP_NO_VARIANT, "an unknown selector" );
	report.expect ( fonts::cmap_selector ( 0xFE0F ) && fonts::cmap_selector ( 0xE0100 ) && !fonts::cmap_selector ( 'A' ), "selectors are recognized" );

	fonts::view trimmed = font_view ( table ).rest ( 28 + 38 );

	report.same ( fonts::cmap_trimmed ( trimmed, 0x41 ), 5, "format 6 first code" );
	report.same ( fonts::cmap_trimmed ( trimmed, 0x43 ), 7, "format 6 last code" );
	report.same ( fonts::cmap_trimmed ( trimmed, 0x44 ), 0, "format 6 past the end" );
	report.same ( fonts::cmap_trimmed ( trimmed, 0x40 ), 0, "format 6 before the start" );

	table.cut ( 28 + 38 + 16 + 20 );
	fonts::cmap_open ( font_view ( table ), map );
	report.same ( map.format, 6, "a truncated format 13 is skipped" );

}

void tests::collections_open_each_face ( check& report ) {

	stock::list < stock::list < uint8_t > > parts;
	stock::list < uint8_t > joined;
	fonts::font_builder bold;

	font_sample_bytes ( parts.emplace ( ), false );
	font_sample ( bold, true );
	bold.style = "Bold";
	bold.weight = 700;
	fonts::builder_write ( bold, parts.emplace ( ) );

	if ( !report.expect ( fonts::builder_collection ( parts, joined ), "the collection is written" ) )
		return;

	fonts::face first;
	fonts::face second;

	report.same ( fonts::face_count ( font_view ( joined ) ), 2, "two faces" );
	report.expect ( fonts::face_open ( font_view ( joined ), 0, first ), "the first face opens" );
	report.expect ( fonts::face_open ( font_view ( joined ), 1, second ), "the second face opens" );
	report.expect ( !fonts::face_open ( font_view ( joined ), 2, second ) && !fonts::face_open ( font_view ( joined ), -1, second ), "there is no third face" );
	fonts::face_open ( font_view ( joined ), 1, second );
	report.same ( fonts::face_style ( first ), "Regular", "first style" );
	report.same ( fonts::face_style ( second ), "Bold", "second style" );
	report.expect ( second.bold && !first.bold, "the bold face says so" );
	report.same ( second.weight, 700, "bold weight" );
	report.expect ( second.has_cff && !first.has_cff, "each face keeps its own outlines" );

	fonts::outline shape;

	report.expect ( fonts::face_outline ( second, 1, shape ), "the second face has outlines" );
	report.close ( stock::abs ( fonts::outline_area ( shape ) ), 280000.0, 0.01, "the second face's A is right" );

}

void tests::truncated_fonts_never_read_outside ( check& report ) {

	stock::list < uint8_t > bytes;
	int32_t opened = 0;

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		font_sample_bytes ( bytes, kind == 1 );

		int32_t size = bytes.count ( );

		for ( int32_t cut = 0; cut < size; cut += 3 ) {

			stock::list < uint8_t > part;

			part.add ( bytes.data ( ), cut );

			fonts::face font;

			opened += fonts::face_open ( font_view ( part ), 0, font ) ? 1 : 0;
			font_exercise ( font_view ( part ) );

		}

	}

	report.expect ( opened >= 0, "every truncated font was read without a fault" );

}

void tests::corrupted_fonts_never_crash ( check& report ) {

	stock::list < uint8_t > bytes;
	uint32_t seed = 12345;
	int32_t runs = 0;

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		font_sample_bytes ( bytes, kind == 1 );

		for ( int32_t round = 0; round < 1500; round++ ) {

			stock::list < uint8_t > broken = bytes;
			int32_t flips = 1 + round % 8;

			for ( int32_t i = 0; i < flips; i++ ) {

				seed = seed * 1103515245u + 12345u;

				int32_t at = static_cast < int32_t > ( ( seed >> 8 ) % static_cast < uint32_t > ( broken.count ( ) ) );

				seed = seed * 1103515245u + 12345u;
				broken [ at ] = static_cast < uint8_t > ( seed >> 16 );

			}

			font_exercise ( font_view ( broken ) );
			runs++;

		}

	}

	report.same ( runs, 3000, "every corrupted font was read without a fault" );

}

void tests::font_file_tests ( suite& into ) {

	into.add ( "built_font_opens_with_its_metrics", built_font_opens_with_its_metrics );
	into.add ( "built_font_gives_outlines_with_exact_areas", built_font_gives_outlines_with_exact_areas );
	into.add ( "composite_glyphs_place_their_parts", composite_glyphs_place_their_parts );
	into.add ( "kern_table_gives_pair_values", kern_table_gives_pair_values );
	into.add ( "names_decode_to_utf8", names_decode_to_utf8 );
	into.add ( "cff_font_gives_the_same_outlines_as_glyf", cff_font_gives_the_same_outlines_as_glyf );
	into.add ( "cff_charstrings_handle_every_curve_operator", cff_charstrings_handle_every_curve_operator );
	into.add ( "cmap_formats_six_thirteen_and_fourteen_map_codes", cmap_formats_six_thirteen_and_fourteen_map_codes );
	into.add ( "collections_open_each_face", collections_open_each_face );
	into.add ( "truncated_fonts_never_read_outside", truncated_fonts_never_read_outside );
	into.add ( "corrupted_fonts_never_crash", corrupted_fonts_never_crash );

}