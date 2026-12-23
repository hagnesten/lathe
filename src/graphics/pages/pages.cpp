#include "graphics/pages/pages.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

bool graphics::pages_fit ( int32_t width, int32_t height ) {

	return width > 0 && height > 0 && width <= PAGES_PICTURE_MOST && height <= PAGES_PICTURE_MOST;

}

bool graphics::pages_reuse ( page_set& set, int32_t width, int32_t height, page_spot& out ) {

	int32_t best = -1;

	for ( int32_t i = 0; i < set.given_back.count ( ); i++ ) {

		const page_spot& one = set.given_back [ i ];

		if ( one.width >= width && one.height >= height && ( best < 0 || one.width * one.height < set.given_back [ best ].width * set.given_back [ best ].height ) )
			best = i;

	}

	if ( best < 0 )
		return false;

	out = set.given_back [ best ];
	set.given_back [ best ] = set.given_back.back ( );
	set.given_back.pop ( );

	return true;

}

bool graphics::pages_shelve ( page_set& set, int32_t width, int32_t height, page_spot& out ) {

	page_shelf* best = nullptr;

	for ( page_shelf& shelf : set.shelves )
		if ( shelf.height >= height && shelf.used + width <= PAGES_SIDE && ( !best || shelf.height < best->height ) )
			best = &shelf;

	if ( !best || best->height > height + height / 2 ) {

		for ( int32_t p = 0; p < set.pages.count ( ); p++ ) {

			int32_t top = 0;

			for ( const page_shelf& shelf : set.shelves )
				top = shelf.page == p ? stock::max ( top, shelf.y + shelf.height ) : top;

			if ( top + height > PAGES_SIDE )
				continue;

			page_shelf made;

			made.page = p;
			made.y = top;
			made.height = height;
			set.shelves.push ( made );
			best = &set.shelves.back ( );

			break;

		}

	}

	if ( !best )
		return false;

	out.page = best->page;
	out.x = best->used;
	out.y = best->y;
	out.width = width;
	out.height = best->height;
	best->used += width;

	return true;

}

bool graphics::pages_take ( page_set& set, gpu::device on, int32_t width, int32_t height, page_spot& out ) {

	if ( !pages_fit ( width, height ) )
		return false;

	int32_t wide = width + PAGES_EDGE * 2;
	int32_t high = ( height + PAGES_EDGE * 2 + PAGES_STEP - 1 ) / PAGES_STEP * PAGES_STEP;

	if ( pages_reuse ( set, wide, high, out ) || pages_shelve ( set, wide, high, out ) )
		return true;

	if ( set.pages.count ( ) >= PAGES_MOST )
		return false;

	gpu::texture_desc desc;

	desc.pixels = gpu::format::RGBA8_UNORM;
	desc.width = PAGES_SIDE;
	desc.height = PAGES_SIDE;
	desc.name = "shared pictures";

	gpu::texture page = gpu::texture_make ( on, desc );

	if ( !page.value )
		return false;

	set.pages.push ( page );

	return pages_shelve ( set, wide, high, out );

}

void graphics::pages_give_back ( page_set& set, page_spot& spot ) {

	if ( spot.page >= 0 )
		set.given_back.push ( spot );

	spot = page_spot ( );

}

void graphics::pages_write ( const uint8_t* pixels, int32_t width, int32_t height, uint8_t* into ) {

	const int64_t row = static_cast < int64_t > ( width ) * 4;

	for ( int32_t y = -PAGES_EDGE; y < height + PAGES_EDGE; y++ ) {

		const uint8_t* from = pixels + stock::clamp ( y, 0, height - 1 ) * row;

		stock::bytes_copy ( into, from, 4 );
		stock::bytes_copy ( into + 4, from, row );
		stock::bytes_copy ( into + 4 + row, from + row - 4, 4 );
		into += row + PAGES_EDGE * 8;

	}

}

void graphics::pages_stop ( page_set& set, gpu::device on ) {

	for ( gpu::texture page : set.pages )
		gpu::texture_destroy ( on, page );

	set = page_set ( );

}