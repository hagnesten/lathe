#include "fonts/raster/atlas/atlas.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

uint64_t fonts::atlas_key ( uint32_t face_id, uint32_t glyph, float pixels_per_em, int32_t shift ) {

	uint64_t size = static_cast < uint64_t > ( stock::max ( pixels_per_em, 0.0f ) * 64.0f + 0.5f ) & 0x3FFFFFFFull;

	return static_cast < uint64_t > ( face_id & 0xFFFFu ) << 48 | static_cast < uint64_t > ( glyph & 0xFFFFu ) << 32 | size << 2 | static_cast < uint64_t > ( shift & 3 );

}

int32_t fonts::atlas_shift_of ( float fraction ) {

	float part = fraction - stock::floor ( fraction );

	return static_cast < int32_t > ( part * ATLAS_SHIFTS + 0.5f ) % ATLAS_SHIFTS;

}

bool fonts::atlas_place ( glyph_atlas& atlas, int32_t width, int32_t height, int32_t& page, int32_t& x, int32_t& y ) {

	int32_t size = atlas.page_size;
	int32_t wide = width + ATLAS_PADDING;
	int32_t tall = height + ATLAS_PADDING;

	if ( wide > size || tall > size )
		return false;

	for ( int32_t p = 0; p <= atlas.pages.count ( ); p++ ) {

		if ( p == atlas.pages.count ( ) ) {

			if ( atlas.pages.count ( ) >= atlas.pages_most )
				return false;

			atlas_page made;

			made.pixels.fill ( size * size, 0 );
			atlas.pages.push ( stock::move ( made ) );

		}

		atlas_page& into = atlas.pages [ p ];
		atlas_shelf* best = nullptr;

		for ( atlas_shelf& shelf : into.shelves )
			if ( shelf.height >= tall && shelf.height <= tall + tall / 4 + 2 && shelf.used + wide <= size && ( !best || shelf.height < best->height ) )
				best = &shelf;

		if ( !best && into.next_y + tall <= size ) {

			atlas_shelf made;

			made.y = into.next_y;
			made.height = tall;
			into.next_y += tall;
			into.shelves.push ( made );
			best = &into.shelves.back ( );

		}

		if ( !best )
			continue;

		page = p;
		x = best->used;
		y = best->y;
		best->used += wide;

		return true;

	}

	return false;

}

bool fonts::atlas_glyph ( glyph_atlas& atlas, uint32_t face_id, const face& font, uint32_t glyph, float pixels_per_em, int32_t shift, atlas_entry& out ) {

	uint64_t key = atlas_key ( face_id, glyph, pixels_per_em, shift );
	int32_t at = stock::lookup_find ( atlas.found, key );

	if ( at >= 0 ) {

		out = atlas.entries [ at ];

		return true;

	}

	atlas_entry made;

	made.key = key;

	if ( !raster_glyph ( font, glyph, pixels_per_em, static_cast < float > ( shift ) / ATLAS_SHIFTS, atlas.work, atlas.bitmap ) )
		atlas.bitmap = coverage ( );

	const coverage& bitmap = atlas.bitmap;

	made.left = bitmap.left;
	made.top = bitmap.top;

	if ( bitmap.width > 0 && bitmap.height > 0 ) {

		if ( !atlas_place ( atlas, bitmap.width, bitmap.height, made.page, made.x, made.y ) )
			return false;

		atlas_page& into = atlas.pages [ made.page ];

		made.width = bitmap.width;
		made.height = bitmap.height;

		for ( int32_t row = 0; row < bitmap.height; row++ )
			stock::bytes_copy ( into.pixels.data ( ) + static_cast < int64_t > ( made.y + row ) * atlas.page_size + made.x, bitmap.values.data ( ) + row * bitmap.width, bitmap.width );

		if ( !into.changed ) {

			into.dirty [ 0 ] = made.x;
			into.dirty [ 1 ] = made.y;
			into.dirty [ 2 ] = made.x + made.width;
			into.dirty [ 3 ] = made.y + made.height;
			into.changed = true;

		} else {

			into.dirty [ 0 ] = stock::min ( into.dirty [ 0 ], made.x );
			into.dirty [ 1 ] = stock::min ( into.dirty [ 1 ], made.y );
			into.dirty [ 2 ] = stock::max ( into.dirty [ 2 ], made.x + made.width );
			into.dirty [ 3 ] = stock::max ( into.dirty [ 3 ], made.y + made.height );

		}

	}

	atlas.entries.push ( made );
	stock::lookup_set ( atlas.found, key, atlas.entries.count ( ) - 1 );
	out = made;

	return true;

}

void fonts::atlas_clean ( glyph_atlas& atlas ) {

	for ( atlas_page& page : atlas.pages )
		page.changed = false;

}