#include "tests/text_tests/text_tests.h"
#include "tests/gpu_tests/gpu_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "tests/gpu_resources_tests/gpu_resources_tests.h"
#include "graphics/glyphs/glyphs.h"
#include "fonts/writing/builder/builder.h"
#include "fonts/builtin/pixel/pixel.h"
#include "fonts/raster/coverage/coverage.h"
#include "stock/containers/lookup/lookup.h"
#include "gpu/frames/frames.h"
#include "gpu/drawing/drawing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::text_bar_font ( stock::list < uint8_t >& bytes, fonts::face& font ) {

	fonts::font_builder sample;

	fonts::builder_add_glyph ( sample, 500 );

	int32_t bar = fonts::builder_add_glyph ( sample, 700 );
	int32_t space = fonts::builder_add_glyph ( sample, 250 );
	int32_t box = fonts::builder_add_glyph ( sample, 600 );

	fonts::builder_rectangle ( sample.glyphs [ bar ], 100, 0, 600, 700 );
	fonts::builder_rectangle ( sample.glyphs [ box ], 50, -200, 550, 450 );
	fonts::builder_map ( sample, 'I', static_cast < uint32_t > ( bar ) );
	fonts::builder_map ( sample, ' ', static_cast < uint32_t > ( space ) );
	fonts::builder_map ( sample, 'o', static_cast < uint32_t > ( box ) );
	fonts::builder_map ( sample, 0x05D0, static_cast < uint32_t > ( box ) );
	fonts::builder_map ( sample, 0x05D1, static_cast < uint32_t > ( bar ) );
	fonts::builder_kern ( sample, static_cast < uint32_t > ( bar ), static_cast < uint32_t > ( bar ), -100 );

	return fonts::builder_write ( sample, bytes ) && fonts::face_open ( fonts::view { bytes.data ( ), bytes.count ( ) }, 0, font );

}

void tests::lookup_finds_what_it_keeps ( check& report ) {

	stock::lookup table;
	bool found = true;

	report.same ( stock::lookup_find ( table, 5 ), -1, "an empty table finds nothing" );

	for ( int32_t i = 0; i < 1000; i++ )
		stock::lookup_set ( table, static_cast < uint64_t > ( i ) * 0x9E3779B97F4A7C15ull, i );

	for ( int32_t i = 0; i < 1000; i++ )
		found = found && stock::lookup_find ( table, static_cast < uint64_t > ( i ) * 0x9E3779B97F4A7C15ull ) == i;

	report.expect ( found, "a thousand keys are found again after the table grows" );
	report.same ( stock::lookup_find ( table, 12345 ), -1, "a key never set is not found" );
	stock::lookup_set ( table, 0, 77 );
	report.expect ( stock::lookup_find ( table, 0 ) == 77 && table.used == 1000, "setting a key again replaces its value" );
	stock::lookup_clear ( table );
	report.same ( stock::lookup_find ( table, 0 ), -1, "a cleared table is empty" );

}

void tests::layout_places_glyphs_with_kerning_and_lines ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	fonts::text_layout made;
	fonts::text_style style;

	style.size = 10.0f;
	fonts::layout_text ( font, "II I", 4, style, made );
	report.same ( made.glyphs.count ( ), 4, "every letter is placed, the space too" );
	report.expect ( made.glyphs [ 0 ].x == 0.0f && stock::abs ( made.glyphs [ 1 ].x - 6.0f ) < 1e-5f && stock::abs ( made.glyphs [ 2 ].x - 13.0f ) < 1e-5f && stock::abs ( made.glyphs [ 3 ].x - 15.5f ) < 1e-5f, "advances are scaled and the I I pair is kerned closer" );
	report.expect ( made.glyphs [ 0 ].y == 8.0f && made.lines == 1 && stock::abs ( made.width - 22.5f ) < 1e-5f, "the first baseline sits one ascender down" );
	report.expect ( stock::abs ( made.line_height - 10.9f ) < 1e-5f, "a line is ascender, descender and gap" );
	fonts::layout_text ( font, "I\nI", 3, style, made );
	report.expect ( made.glyphs.count ( ) == 2 && made.glyphs [ 1 ].x == 0.0f && stock::abs ( made.glyphs [ 1 ].y - 18.9f ) < 1e-4f && made.lines == 2, "a new line returns to the left one line down" );
	style.wrap = 15.0f;
	fonts::layout_text ( font, "II II", 5, style, made );
	report.expect ( made.lines == 2 && made.glyphs [ 3 ].x == 0.0f && made.glyphs [ 4 ].x == 6.0f && stock::abs ( made.glyphs [ 3 ].y - 18.9f ) < 1e-4f, "a word that runs past the wrap width moves to the next line whole" );
	fonts::layout_text ( font, "\xE4\xB8\xAD\xE6\x96\x87\xE5\xAD\x97\xE4\xB8\xAD\xE6\x96\x87\xE5\xAD\x97", 18, style, made );
	report.expect ( made.glyphs.count ( ) == 6 && made.lines > 1 && made.glyphs [ 5 ].y > made.glyphs [ 0 ].y && made.width <= style.wrap, "Chinese wraps between its characters, without spaces" );
	fonts::layout_text ( font, "II\xC2\xA0II", 6, style, made );
	report.same ( made.lines, 1, "a space that holds words together does not wrap" );

}

void tests::layout_runs_right_to_left ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	fonts::text_layout made;
	fonts::text_style style;

	style.size = 10.0f;
	fonts::layout_text ( font, "I \xD7\x90\xD7\x91", 6, style, made );

	if ( !report.same ( made.glyphs.count ( ), 4, "every letter is placed" ) )
		return;

	report.expect ( made.glyphs [ 0 ].cluster == 0 && made.glyphs [ 2 ].cluster == 4 && made.glyphs [ 3 ].cluster == 2, "Hebrew after a Latin letter shows its last letter first" );
	report.expect ( stock::abs ( made.glyphs [ 2 ].x - 9.5f ) < 1e-4f && stock::abs ( made.glyphs [ 3 ].x - 16.5f ) < 1e-4f && stock::abs ( made.width - 22.5f ) < 1e-4f, "and takes the same room" );
	report.expect ( fonts::layout_caret ( made, 0 ) == 0.0f && stock::abs ( fonts::layout_caret ( made, 1 ) - 7.0f ) < 1e-4f, "the caret goes right through the Latin letters" );
	report.expect ( stock::abs ( fonts::layout_caret ( made, 2 ) - 22.5f ) < 1e-4f && stock::abs ( fonts::layout_caret ( made, 4 ) - 16.5f ) < 1e-4f && stock::abs ( fonts::layout_caret ( made, 6 ) - 9.5f ) < 1e-4f, "and left through the Hebrew ones" );

	stock::list < fonts::text_strip > strips;

	fonts::layout_strips ( made, 0, 4, strips );

	if ( report.same ( strips.count ( ), 2, "a selection across both directions is drawn in two strips" ) )
		report.expect ( strips [ 0 ].from == 0.0f && stock::abs ( strips [ 0 ].to - 9.5f ) < 1e-4f && stock::abs ( strips [ 1 ].from - 16.5f ) < 1e-4f && stock::abs ( strips [ 1 ].to - 22.5f ) < 1e-4f, "one over the Latin letters, one over the first Hebrew letter" );

	style.wrap = 15.0f;
	fonts::layout_text ( font, "\xD7\x90\xD7\x91 I", 6, style, made );

	if ( !report.same ( made.glyphs.count ( ), 4, "the wrapped letters are placed" ) )
		return;

	report.expect ( made.lines == 2 && made.glyphs [ 0 ].cluster == 2 && stock::abs ( made.glyphs [ 1 ].x - 7.0f ) < 1e-4f, "a line that starts in Hebrew begins at its right edge" );
	report.expect ( stock::abs ( made.glyphs [ 3 ].x - 6.0f ) < 1e-4f && made.glyphs [ 3 ].y > made.glyphs [ 0 ].y, "and so does the line after it" );

}

void tests::atlas_packs_each_glyph_once ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	fonts::glyph_atlas atlas;
	fonts::atlas_entry first;
	fonts::atlas_entry again;
	fonts::atlas_entry shifted;
	fonts::atlas_entry space;
	uint32_t bar = fonts::face_glyph ( font, 'I' );

	atlas.page_size = 64;
	report.expect ( fonts::atlas_glyph ( atlas, 1, font, bar, 10.0f, 0, first ), "a glyph is rasterized into the atlas" );
	report.expect ( atlas.pages.count ( ) == 1 && atlas.pages [ 0 ].changed && atlas.pages [ 0 ].dirty [ 2 ] == first.x + first.width, "its page is marked changed around it" );
	report.expect ( fonts::atlas_glyph ( atlas, 1, font, bar, 10.0f, 0, again ) && again.x == first.x && again.y == first.y && atlas.entries.count ( ) == 1, "asking again finds the same place" );
	report.expect ( fonts::atlas_glyph ( atlas, 1, font, bar, 10.0f, 2, shifted ) && atlas.entries.count ( ) == 2 && shifted.x != first.x, "a half-pixel shift is a glyph of its own" );
	report.expect ( fonts::atlas_glyph ( atlas, 1, font, fonts::face_glyph ( font, ' ' ), 10.0f, 0, space ) && space.width == 0 && space.page == -1, "an empty glyph takes no room" );
	fonts::atlas_clean ( atlas );

	stock::list < fonts::atlas_entry > placed;

	for ( int32_t size = 6; size < 30; size++ ) {

		fonts::atlas_entry made;

		if ( fonts::atlas_glyph ( atlas, 1, font, bar, static_cast < float > ( size ), 0, made ) )
			placed.push ( made );

	}

	bool apart = true;

	for ( int32_t a = 0; a < placed.count ( ); a++ )
		for ( int32_t b = a + 1; b < placed.count ( ); b++ )
			if ( placed [ a ].page == placed [ b ].page )
				apart = apart && ( placed [ a ].x + placed [ a ].width <= placed [ b ].x || placed [ b ].x + placed [ b ].width <= placed [ a ].x || placed [ a ].y + placed [ a ].height <= placed [ b ].y || placed [ b ].y + placed [ b ].height <= placed [ a ].y );

	report.same ( placed.count ( ), 24, "two dozen sizes all fit" );
	report.expect ( apart, "no two glyphs on a page overlap" );
	report.expect ( atlas.pages.count ( ) > 1, "a full page opens another" );

	bool copied = true;
	const fonts::atlas_entry& big = placed.back ( );

	for ( int32_t row = 0; row < big.height; row++ )
		for ( int32_t x = 0; x < big.width; x++ )
			copied = copied && atlas.pages [ big.page ].pixels [ ( big.y + row ) * atlas.page_size + big.x + x ] == atlas.bitmap.values [ row * big.width + x ];

	report.expect ( copied, "the page holds the glyph's coverage exactly" );

}

bool tests::text_scene_draw ( gpu::device on, const fonts::face& font, uint8_t* pixels ) {

	graphics::glyph_drawer drawer;

	if ( !graphics::glyphs_begin ( drawer, on, gpu::format::RGBA8_UNORM ) )
		return false;

	fonts::text_layout layout;
	fonts::text_style style;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	const float yellow [ 4 ] = { 1.0f, 1.0f, 0.0f, 1.0f };

	style.size = 20.0f;
	fonts::layout_text ( font, "II", 2, style, layout );

	bool fine = graphics::glyphs_add ( drawer, font, 1, 20.0f, layout, 4.0f, 10.0f, white, 0 );

	style.size = 10.0f;
	fonts::layout_text ( font, "I o", 3, style, layout );
	fine = fine && graphics::glyphs_add ( drawer, font, 1, 10.0f, layout, 4.5f, 40.0f, yellow, 0 );

	gpu::texture_desc target_desc;

	target_desc.width = TEXT_SCENE_SIZE;
	target_desc.height = TEXT_SCENE_SIZE;
	target_desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE;

	gpu::texture target = gpu::texture_make ( on, target_desc );
	gpu::buffer readback = gpu_readback_buffer ( on, TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4 );
	float camera [ 16 ] = { };

	graphics::sprites_camera_pixels ( TEXT_SCENE_SIZE, TEXT_SCENE_SIZE, true, camera );
	fine = fine && target.value && readback.value;

	if ( fine ) {

		gpu::frame_begin ( on );

		gpu::commands list = gpu::commands_begin ( on );
		gpu::pass_desc pass;
		gpu::texture_copy region;

		fine = graphics::glyphs_upload ( drawer, list );
		pass.colors [ 0 ].target = gpu::texture_view ( on, target );
		pass.colors [ 0 ].clear.real [ 3 ] = 1.0f;
		pass.color_count = 1;
		pass.width = TEXT_SCENE_SIZE;
		pass.height = TEXT_SCENE_SIZE;
		fine = fine && gpu::pass_begin ( list, pass ) && graphics::glyphs_draw ( drawer, list, camera );
		gpu::pass_end ( list );
		region.width = TEXT_SCENE_SIZE;
		region.height = TEXT_SCENE_SIZE;
		fine = fine && gpu::copy_to_buffer ( list, target, readback, region );

		uint64_t ticket = gpu::commands_submit ( on, list );

		gpu::frame_end ( on );
		fine = fine && gpu::read ( on, readback, ticket, 0, pixels, TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4, true );

	}

	graphics::glyphs_end ( drawer );
	gpu::texture_destroy ( on, target );
	gpu::buffer_destroy ( on, readback );

	return fine;

}

void tests::glyphs_draw_text_on_the_reference ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	stock::list < uint8_t > pixels;

	pixels.resize ( TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4 );
	report.expect ( text_scene_draw ( on, font, pixels.data ( ) ), "the text is drawn" );
	gpu::device_close ( on );

	auto red = [ & ] ( int32_t x, int32_t y ) { return static_cast < int32_t > ( pixels [ ( y * TEXT_SCENE_SIZE + x ) * 4 ] ); };
	auto blue = [ & ] ( int32_t x, int32_t y ) { return static_cast < int32_t > ( pixels [ ( y * TEXT_SCENE_SIZE + x ) * 4 + 2 ] ); };
	bool first = true;

	for ( int32_t y = 12; y < 26; y++ )
		for ( int32_t x = 6; x < 16; x++ )
			first = first && red ( x, y ) == 255;

	report.expect ( first, "the first bar fills its ten by fourteen pixels above the baseline" );
	report.expect ( red ( 5, 20 ) == 0 && red ( 16, 20 ) == 0 && red ( 10, 11 ) == 0 && red ( 10, 26 ) == 0, "and nothing around it" );
	report.expect ( red ( 18, 20 ) == 255 && red ( 27, 20 ) == 255 && red ( 17, 20 ) == 0 && red ( 28, 20 ) == 0, "the kerned second bar starts twelve pixels after the first" );
	report.expect ( red ( 5, 44 ) >= 126 && red ( 5, 44 ) <= 129 && red ( 6, 44 ) == 255 && red ( 10, 44 ) >= 126 && red ( 10, 44 ) <= 129 && blue ( 6, 44 ) == 0, "a pen half a pixel along gives half-covered edge pixels in the text color" );
	report.expect ( red ( 16, 45 ) == 255 && red ( 16, 49 ) == 255 && red ( 16, 50 ) == 0 && red ( 16, 47 ) == 255, "the box glyph hangs two pixels below the baseline" );

}

void tests::glyphs_match_vulkan ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( text_bar_font ( bytes, font ), "the test font is built" ) )
		return;

	stock::list < uint8_t > hardware;
	stock::list < uint8_t > reference;

	hardware.resize ( TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4 );
	reference.resize ( TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4 );

	gpu_session session;

	if ( !gpu_begin ( "glyphs_match_vulkan", report, session ) )
		return;

	bool drawn = text_scene_draw ( session.device, font, hardware.data ( ) );

	gpu_end ( session );

	if ( !report.expect ( drawn, "the text is drawn on Vulkan" ) )
		return;

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) )
		return;

	report.expect ( text_scene_draw ( on, font, reference.data ( ) ), "and on the reference" );
	gpu::device_close ( on );

	int32_t wrong = 0;

	for ( int32_t i = 0; i < TEXT_SCENE_SIZE * TEXT_SCENE_SIZE * 4; i++ )
		wrong += stock::abs ( static_cast < int32_t > ( hardware [ i ] ) - reference [ i ] ) > 1 ? 1 : 0;

	report.same ( wrong, 0, "the text matches the hardware within one step" );

}

void tests::pixel_font_lands_on_whole_pixels ( check& report ) {

	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !report.expect ( fonts::pixel_font_open ( bytes, font ), "the built-in pixel font is built and opened" ) )
		return;

	report.expect ( font.units_per_em == 1000 && fonts::face_family ( font ) == "Lathe Pixel", "it names itself and has 1000 units per em" );

	fonts::raster_work work;
	int32_t wrong = 0;
	int32_t first_wrong = -1;

	for ( int32_t g = 0; g < PIXEL_FONT_COUNT; g++ ) {

		uint32_t code = static_cast < uint32_t > ( PIXEL_FONT_FIRST + g );
		uint32_t glyph = fonts::face_glyph ( font, code );
		fonts::coverage made;

		if ( glyph == 0 || fonts::face_glyph_metrics ( font, glyph ).advance != PIXEL_FONT_UNIT * 6 ) {

			wrong++;

			continue;

		}

		fonts::raster_glyph ( font, glyph, 8.0f, 0.0f, work, made );

		for ( int32_t k = 0; k < made.height; k++ ) {

			for ( int32_t j = 0; j < made.width; j++ ) {

				int32_t c = made.left + j;
				int32_t r = made.top + k + 7;
				bool ink = c >= 0 && c < PIXEL_FONT_COLUMNS && r >= 0 && r < PIXEL_FONT_ROWS && fonts::pixel_font_rows [ g ] [ r ] [ c ] == '#';

				if ( made.values [ k * made.width + j ] != ( ink ? 255 : 0 ) ) {

					if ( wrong++ == 0 )
						first_wrong = static_cast < int32_t > ( code );

					k = made.height;

					break;

				}

			}

		}

	}

	stock::writer line;

	line.add ( "every printable ASCII glyph draws its pattern exactly at 8 pixels, one design pixel to one screen pixel (first wrong code " ).number ( first_wrong ).letter ( ')' );
	report.same ( wrong, 0, line.get ( ) );

	fonts::coverage big;

	fonts::raster_glyph ( font, fonts::face_glyph ( font, 'H' ), 16.0f, 0.0f, work, big );

	bool doubled = true;

	for ( int32_t k = 0; k < big.height; k++ ) {

		for ( int32_t j = 0; j < big.width; j++ ) {

			int32_t x = big.left + j;
			int32_t y = big.top + k;
			int32_t c = x >= 0 ? x / 2 : -1;
			int32_t r = y + 14 >= 0 ? ( y + 14 ) / 2 : -1;
			bool ink = c >= 0 && c < PIXEL_FONT_COLUMNS && r >= 0 && r < PIXEL_FONT_ROWS && fonts::pixel_font_rows [ 'H' - PIXEL_FONT_FIRST ] [ r ] [ c ] == '#';

			doubled = doubled && big.values [ k * big.width + j ] == ( ink ? 255 : 0 );

		}

	}

	report.expect ( doubled, "at 16 pixels each design pixel is a sharp 2 by 2 block" );

}

void tests::text_tests ( suite& into ) {

	into.add ( "pixel_font_lands_on_whole_pixels", pixel_font_lands_on_whole_pixels );

	into.add ( "lookup_finds_what_it_keeps", lookup_finds_what_it_keeps );
	into.add ( "layout_places_glyphs_with_kerning_and_lines", layout_places_glyphs_with_kerning_and_lines );
	into.add ( "layout_runs_right_to_left", layout_runs_right_to_left );
	into.add ( "atlas_packs_each_glyph_once", atlas_packs_each_glyph_once );
	into.add ( "glyphs_draw_text_on_the_reference", glyphs_draw_text_on_the_reference );
	into.add ( "glyphs_match_vulkan", glyphs_match_vulkan );

}