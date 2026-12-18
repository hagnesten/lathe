#include "tests/raster_tests/raster_tests.h"
#include "fonts/writing/builder/builder.h"
#include "stock/math/scalar/scalar.h"

void tests::raster_square ( fonts::outline& shape, float x0, float y0, float x1, float y1, bool clockwise ) {

	shape.move ( x0, y0 );

	if ( clockwise ) {

		shape.line ( x1, y0 );
		shape.line ( x1, y1 );
		shape.line ( x0, y1 );

	} else {

		shape.line ( x0, y1 );
		shape.line ( x1, y1 );
		shape.line ( x1, y0 );

	}

	shape.line ( x0, y0 );

}

void tests::raster_plain ( const fonts::outline& shape, int32_t width, int32_t height, stock::list < uint8_t >& out ) {

	fonts::raster_work work;
	fonts::placement same;

	fonts::outline_flatten ( shape, same, RASTER_TOLERANCE, work.lines );
	out.fill ( width * height, 0 );
	fonts::raster_flat ( work.lines, width, height, work, out.data ( ) );

}

void tests::raster_covers_whole_pixels_exactly ( check& report ) {

	fonts::outline shape;
	stock::list < uint8_t > values;

	raster_square ( shape, 1.0f, 1.0f, 5.0f, 5.0f, true );
	raster_plain ( shape, 6, 6, values );

	bool exact = true;

	for ( int32_t y = 0; y < 6; y++ )
		for ( int32_t x = 0; x < 6; x++ )
			exact = exact && values [ y * 6 + x ] == ( x >= 1 && x < 5 && y >= 1 && y < 5 ? 255 : 0 );

	report.expect ( exact, "a square on whole pixels covers exactly its pixels, fully" );

	stock::list < uint8_t > wide;
	fonts::outline edge;

	raster_square ( edge, 0.0f, 0.0f, 9.0f, 3.0f, false );
	raster_plain ( edge, 9, 3, wide );

	bool full = true;

	for ( uint8_t value : wide )
		full = full && value == 255;

	report.expect ( full, "a shape touching every edge of the bitmap fills it, whichever way it winds" );

}

void tests::raster_splits_pixels_by_area ( check& report ) {

	fonts::outline shape;
	stock::list < uint8_t > values;

	raster_square ( shape, 1.5f, 1.0f, 4.5f, 5.0f, true );
	raster_plain ( shape, 6, 6, values );
	report.expect ( values [ 2 * 6 + 1 ] == 128 && values [ 2 * 6 + 2 ] == 255 && values [ 2 * 6 + 3 ] == 255 && values [ 2 * 6 + 4 ] == 128 && values [ 2 * 6 + 5 ] == 0, "edges through pixel middles cover half of each edge pixel" );

	fonts::outline triangle;
	stock::list < uint8_t > slope;
	int32_t total = 0;

	triangle.move ( 0.0f, 0.0f );
	triangle.line ( 4.0f, 0.0f );
	triangle.line ( 0.0f, 4.0f );
	triangle.line ( 0.0f, 0.0f );
	raster_plain ( triangle, 4, 4, slope );

	for ( uint8_t value : slope )
		total += value;

	report.expect ( slope [ 0 ] == 255 && slope [ 3 ] == 128 && slope [ 4 + 2 ] == 128 && slope [ 15 ] == 0, "a diagonal edge covers the pixels it crosses by half" );
	report.expect ( stock::abs ( total - 8 * 255 ) <= 8, "and the coverage adds up to the triangle's area" );

	fonts::outline round;
	stock::list < uint8_t > disc;
	double sum = 0.0;

	round.move ( 18.0f, 10.0f );
	round.quad ( 18.0f, 18.0f, 10.0f, 18.0f );
	round.quad ( 2.0f, 18.0f, 2.0f, 10.0f );
	round.quad ( 2.0f, 2.0f, 10.0f, 2.0f );
	round.quad ( 18.0f, 2.0f, 18.0f, 10.0f );
	raster_plain ( round, 20, 20, disc );

	for ( uint8_t value : disc )
		sum += value / 255.0;

	fonts::flat lines;
	fonts::placement same;

	fonts::outline_flatten ( round, same, RASTER_TOLERANCE, lines );
	report.expect ( stock::abs ( sum - stock::abs ( fonts::flat_area ( lines ) ) ) < 0.1, "a curved shape's coverage adds up to the area of its flattened outline" );
	report.expect ( stock::abs ( sum - stock::abs ( fonts::outline_area ( round ) ) ) < 1.5, "which is within the flattening tolerance of the curve's own area" );

}

void tests::raster_fills_by_winding ( check& report ) {

	fonts::outline both;
	stock::list < uint8_t > values;

	raster_square ( both, 0.0f, 0.0f, 4.0f, 4.0f, true );
	raster_square ( both, 2.0f, 0.0f, 6.0f, 4.0f, true );
	raster_plain ( both, 6, 4, values );
	report.expect ( values [ 2 ] == 255 && values [ 3 ] == 255 && values [ 5 ] == 255, "two overlapping contours wound the same way fill their overlap once" );

	fonts::outline ring;

	raster_square ( ring, 0.0f, 0.0f, 6.0f, 6.0f, true );
	raster_square ( ring, 2.0f, 2.0f, 4.0f, 4.0f, false );
	raster_plain ( ring, 6, 6, values );
	report.expect ( values [ 0 ] == 255 && values [ 2 * 6 + 2 ] == 0 && values [ 3 * 6 + 3 ] == 0 && values [ 2 * 6 + 1 ] == 255, "an inner contour wound the other way leaves a hole" );

}

void tests::raster_places_a_glyph_bitmap ( check& report ) {

	fonts::font_builder sample;
	stock::list < uint8_t > bytes;
	fonts::face font;

	fonts::builder_add_glyph ( sample, 500 );

	int32_t bar = fonts::builder_add_glyph ( sample, 700 );

	fonts::builder_rectangle ( sample.glyphs [ bar ], 100, 0, 600, 700 );
	fonts::builder_map ( sample, 'I', static_cast < uint32_t > ( bar ) );

	if ( !report.expect ( fonts::builder_write ( sample, bytes ) && fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, font ), "a font with one bar glyph is built and opened" ) )
		return;

	fonts::raster_work work;
	fonts::coverage made;

	report.expect ( fonts::raster_glyph ( font, fonts::face_glyph ( font, 'I' ), 10.0f, 0.0f, work, made ), "the bar is rasterized at 10 pixels per em" );
	report.expect ( made.left == 0 && made.top == -8 && made.width == 7 && made.height == 9, "the bitmap is the glyph's pixel box plus one pixel all round, placed from the pen" );

	bool bar_pixels = true;

	for ( int32_t y = 0; y < made.height; y++ )
		for ( int32_t x = 0; x < made.width; x++ )
			bar_pixels = bar_pixels && made.values [ y * made.width + x ] == ( x >= 1 && x <= 5 && y >= 1 && y <= 7 ? 255 : 0 );

	report.expect ( bar_pixels, "the bar covers five columns from one pixel right of the pen and seven rows above the baseline" );
	fonts::raster_glyph ( font, fonts::face_glyph ( font, 'I' ), 10.0f, 0.5f, work, made );
	report.expect ( made.values [ 4 * made.width + 1 ] == 128 && made.values [ 4 * made.width + 2 ] == 255 && made.values [ 4 * made.width + 6 ] == 128, "half a pixel of shift moves both edges into half-covered pixels" );

}

void tests::raster_tests ( suite& into ) {

	into.add ( "raster_covers_whole_pixels_exactly", raster_covers_whole_pixels_exactly );
	into.add ( "raster_splits_pixels_by_area", raster_splits_pixels_by_area );
	into.add ( "raster_fills_by_winding", raster_fills_by_winding );
	into.add ( "raster_places_a_glyph_bitmap", raster_places_a_glyph_bitmap );

}