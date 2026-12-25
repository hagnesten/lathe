#include "graphics/glyphs/glyphs.h"
#include "fonts/text/spares/spares.h"
#include "gpu/frames/frames.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::glyphs_begin ( glyph_drawer& drawer, gpu::device on, gpu::format target ) {

	drawer = glyph_drawer ( );
	drawer.on = on;

	if ( !sprites_begin ( drawer.sprites, on, target, true, false, true ) ) {

		drawer.problem = drawer.sprites.problem;

		return false;

	}

	return true;

}

void graphics::glyphs_end ( glyph_drawer& drawer ) {

	sprites_end ( drawer.sprites );

	for ( gpu::texture page : drawer.pages )
		gpu::texture_destroy ( drawer.on, page );

	drawer = glyph_drawer ( );

}

bool graphics::glyphs_page ( glyph_drawer& drawer, int32_t page ) {

	while ( drawer.pages.count ( ) <= page ) {

		gpu::texture_desc desc;

		desc.pixels = gpu::format::R8_UNORM;
		desc.width = drawer.atlas.page_size;
		desc.height = drawer.atlas.page_size;
		desc.name = "glyph page";

		gpu::texture made = gpu::texture_make ( drawer.on, desc );

		if ( !made.value )
			return false;

		drawer.pages.push ( made );

	}

	return true;

}

bool graphics::glyphs_add ( glyph_drawer& drawer, const fonts::face& font, uint32_t face_id, float size, const fonts::text_layout& layout, float x, float y, const float* color, int32_t layer ) {

	bool fine = true;
	const float shifts = static_cast < float > ( ATLAS_SHIFTS );

	for ( const fonts::placed_glyph& placed : layout.glyphs ) {

		float quarters = stock::round ( ( x + placed.x ) * shifts );
		int32_t pen_x = static_cast < int32_t > ( stock::floor ( quarters / shifts ) );
		int32_t shift = static_cast < int32_t > ( quarters - static_cast < float > ( pen_x ) * shifts );
		int32_t pen_y = static_cast < int32_t > ( stock::round ( y + placed.y ) );
		fonts::atlas_entry entry;

		if ( !fonts::atlas_glyph ( drawer.atlas, fonts::spares_face_id ( font, face_id, placed.spare ), fonts::spares_face ( font, placed.spare ), placed.glyph, size, shift, entry ) ) {

			drawer.missing++;
			fine = false;

			continue;

		}

		if ( entry.width == 0 || entry.height == 0 )
			continue;

		if ( !glyphs_page ( drawer, entry.page ) )
			return false;

		sprite one;

		one.page = drawer.pages [ entry.page ];
		one.source [ 0 ] = static_cast < float > ( entry.x );
		one.source [ 1 ] = static_cast < float > ( entry.y );
		one.source [ 2 ] = static_cast < float > ( entry.width );
		one.source [ 3 ] = static_cast < float > ( entry.height );
		one.position [ 0 ] = static_cast < float > ( pen_x + entry.left );
		one.position [ 1 ] = static_cast < float > ( pen_y + entry.top );
		one.size [ 0 ] = static_cast < float > ( entry.width );
		one.size [ 1 ] = static_cast < float > ( entry.height );
		one.pivot [ 0 ] = 0.0f;
		one.pivot [ 1 ] = 0.0f;
		one.layer = layer;

		for ( int32_t c = 0; c < 4; c++ )
			one.tint [ c ] = color [ c ];

		sprites_add ( drawer.sprites, one );

	}

	return fine;

}

bool graphics::glyphs_upload ( glyph_drawer& drawer, gpu::commands list ) {

	fonts::glyph_atlas& atlas = drawer.atlas;
	bool fine = true;

	for ( int32_t p = 0; p < atlas.pages.count ( ); p++ ) {

		const fonts::atlas_page& page = atlas.pages [ p ];

		if ( !page.changed )
			continue;

		if ( !glyphs_page ( drawer, p ) )
			return false;

		int32_t width = page.dirty [ 2 ] - page.dirty [ 0 ];
		int32_t height = page.dirty [ 3 ] - page.dirty [ 1 ];
		gpu::upload_slice slice = gpu::upload ( drawer.on, static_cast < int64_t > ( width ) * height );

		if ( !slice.write )
			return false;

		for ( int32_t row = 0; row < height; row++ )
			stock::bytes_copy ( slice.write + static_cast < int64_t > ( row ) * width, page.pixels.data ( ) + static_cast < int64_t > ( page.dirty [ 1 ] + row ) * atlas.page_size + page.dirty [ 0 ], width );

		gpu::texture_copy region;

		region.buffer_offset = slice.offset;
		region.row_pixels = width;
		region.rows = height;
		region.x = page.dirty [ 0 ];
		region.y = page.dirty [ 1 ];
		region.width = width;
		region.height = height;
		fine = gpu::copy_to_texture ( list, slice.from, drawer.pages [ p ], region ) && fine;

	}

	fonts::atlas_clean ( atlas );

	return fine;

}

bool graphics::glyphs_draw ( glyph_drawer& drawer, gpu::commands list, const float* camera ) {

	return sprites_draw ( drawer.sprites, list, camera );

}

bool graphics::glyphs_prepare ( glyph_drawer& drawer ) {

	return sprites_prepare ( drawer.sprites );

}

bool graphics::glyphs_draw_span ( glyph_drawer& drawer, gpu::commands list, const float* camera, int32_t first, int32_t count, const stencil_cut* cut ) {

	return sprites_draw_span ( drawer.sprites, list, camera, first, count, cut );

}

void graphics::glyphs_clear ( glyph_drawer& drawer ) {

	sprites_clear ( drawer.sprites );

}