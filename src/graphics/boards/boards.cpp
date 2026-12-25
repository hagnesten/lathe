#include "graphics/boards/boards.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/pages/pages.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/packing/packing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit graphics::board_shelves graphics::boards_now;

bool graphics::boards_before ( const board_spot& one, const board_spot& other ) {

	return one.hash != other.hash ? one.hash < other.hash : one.size < other.size;

}

stock::text graphics::boards_file ( const stock::text& folder, int32_t which ) {

	return stock::path_join ( folder, stock::writer ( ).add ( "small_" ).number ( which ).add ( ".board" ).take ( ) );

}

bool graphics::boards_make ( const stock::text& folder, stock::list < board_picture >& pictures, stock::list < stock::text >& names ) {

	page_set set;
	stock::list < board_spot > spots;
	stock::list < stock::list < uint8_t > > boards;
	stock::pack_writer list;
	const int64_t row = PAGES_SIDE * 4ll;

	names.clear ( );
	stock::sort_stable ( pictures, [ ] ( const board_picture& a, const board_picture& b ) { return a.spot.height != b.spot.height ? a.spot.height > b.spot.height : a.path < b.path; } );

	for ( const board_picture& one : pictures ) {

		page_spot place;
		board_spot spot = one.spot;

		if ( !pages_fit ( spot.width, spot.height ) || one.pixels.count ( ) != spot.width * spot.height * 4 )
			continue;

		if ( !pages_shelve ( set, spot.width, spot.height, place ) ) {

			if ( boards.count ( ) >= BOARDS_MOST )
				break;

			set.pages.push ( gpu::texture ( ) );
			boards.push ( stock::list < uint8_t > ( ) );
			boards.back ( ).resize ( static_cast < int32_t > ( row * PAGES_SIDE ) );
			stock::bytes_zero ( boards.back ( ).data ( ), boards.back ( ).count ( ) );

			if ( !pages_shelve ( set, spot.width, spot.height, place ) )
				continue;

		}

		spot.board = place.page;
		spot.x = place.x;
		spot.y = place.y;

		for ( int32_t y = 0; y < spot.height; y++ )
			stock::bytes_copy ( boards [ spot.board ].data ( ) + ( spot.y + y ) * row + spot.x * 4ll, one.pixels.data ( ) + y * spot.width * 4ll, spot.width * 4ll );

		spots.push ( spot );

	}

	if ( spots.empty ( ) )
		return true;

	stock::sort_stable ( spots, boards_before );
	list.u32 ( BOARDS_MARK );
	list.u32 ( BOARDS_VERSION );
	list.u32 ( static_cast < uint32_t > ( spots.count ( ) ) );

	for ( const board_spot& spot : spots ) {

		list.u64 ( spot.hash );
		list.varint ( static_cast < uint64_t > ( spot.size ) );
		list.u16 ( static_cast < uint16_t > ( spot.board ) );
		list.u16 ( static_cast < uint16_t > ( spot.x ) );
		list.u16 ( static_cast < uint16_t > ( spot.y ) );
		list.u16 ( static_cast < uint16_t > ( spot.width ) );
		list.u16 ( static_cast < uint16_t > ( spot.height ) );

	}

	if ( !os::folder_ready ( folder ) || os::file_replace ( stock::path_join ( folder, BOARDS_LIST ), list.bytes ) != os::file_error::NONE )
		return false;

	names.push ( stock::text ( BOARDS_LIST ) );

	for ( int32_t i = 0; i < boards.count ( ); i++ ) {

		stock::text file = boards_file ( folder, i );

		if ( os::file_replace ( file, boards [ i ] ) != os::file_error::NONE )
			return false;

		names.push ( stock::path_name ( file ) );

	}

	return true;

}

bool graphics::boards_read ( const stock::list < uint8_t >& bytes, stock::list < board_spot >& out ) {

	stock::pack_reader from ( bytes.data ( ), bytes.count ( ) );
	bool known = from.u32 ( ) == BOARDS_MARK && from.u32 ( ) == BOARDS_VERSION;
	uint32_t count = from.u32 ( );

	out.clear ( );

	if ( !known || from.failed || count > BOARDS_SPOTS_MOST )
		return false;

	for ( uint32_t i = 0; i < count && !from.failed; i++ ) {

		board_spot spot;

		spot.hash = from.u64 ( );
		spot.size = static_cast < int64_t > ( from.varint ( ) );
		spot.board = from.u16 ( );
		spot.x = from.u16 ( );
		spot.y = from.u16 ( );
		spot.width = from.u16 ( );
		spot.height = from.u16 ( );

		bool ordered = out.empty ( ) || !boards_before ( spot, out.back ( ) );

		if ( from.failed || !ordered || spot.board >= BOARDS_MOST || !pages_fit ( spot.width, spot.height ) || spot.x + spot.width > PAGES_SIDE || spot.y + spot.height > PAGES_SIDE ) {

			out.clear ( );

			return false;

		}

		out.push ( spot );

	}

	return !from.failed && from.left_bytes ( ) == 0;

}

bool graphics::boards_open ( const stock::text& folder ) {

	stock::list < uint8_t > bytes;
	stock::list < board_spot > spots;

	if ( content::mounting_load ( stock::path_join ( folder, BOARDS_LIST ), bytes ) != os::file_error::NONE || !boards_read ( bytes, spots ) )
		return false;

	os::lock_hold hold ( boards_now.guard );

	if ( boards_now.open )
		stock::destroy ( boards_now.open );

	boards_now.open = stock::create < board_shelf > ( stock::memory_tag::ASSETS );
	boards_now.open->folder = folder;
	boards_now.open->spots = stock::move ( spots );

	return true;

}

void graphics::boards_close ( const stock::text& folder ) {

	os::lock_hold hold ( boards_now.guard );

	if ( !boards_now.open || !( boards_now.open->folder == folder ) )
		return;

	stock::destroy ( boards_now.open );
	boards_now.open = nullptr;

}

int64_t graphics::boards_given ( ) {

	os::lock_hold hold ( boards_now.guard );

	return boards_now.open ? boards_now.open->given : 0;

}

const graphics::board_page* graphics::boards_page ( board_shelf& shelf, int32_t which ) {

	board_page* oldest = nullptr;

	shelf.clock++;

	for ( board_page& page : shelf.pages ) {

		if ( page.which == which ) {

			page.used = shelf.clock;

			return &page;

		}

		if ( !oldest || page.used < oldest->used )
			oldest = &page;

	}

	board_page made;

	made.which = which;
	made.used = shelf.clock;

	if ( content::mounting_load ( boards_file ( shelf.folder, which ), made.pixels ) != os::file_error::NONE || made.pixels.count ( ) != PAGES_SIDE * PAGES_SIDE * 4 )
		return nullptr;

	if ( shelf.pages.count ( ) < BOARDS_KEPT ) {

		shelf.pages.push ( stock::move ( made ) );

		return &shelf.pages.back ( );

	}

	*oldest = stock::move ( made );

	return oldest;

}

bool graphics::boards_take ( const stock::text& path, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba ) {

	os::lock_hold hold ( boards_now.guard );
	board_spot wanted;

	if ( !boards_now.open || !content::mounting_print ( path, wanted.hash, wanted.size ) )
		return false;

	board_shelf& shelf = *boards_now.open;
	int32_t at = stock::count_below ( shelf.spots, [ & ] ( const board_spot& one ) { return boards_before ( one, wanted ); } );

	if ( at >= shelf.spots.count ( ) || boards_before ( wanted, shelf.spots [ at ] ) )
		return false;

	const board_spot& spot = shelf.spots [ at ];
	const board_page* page = boards_page ( shelf, spot.board );

	if ( !page )
		return false;

	width = spot.width;
	height = spot.height;
	rgba.clear ( );
	rgba.resize ( width * height * 4 );

	for ( int32_t y = 0; y < height; y++ )
		stock::bytes_copy ( rgba.data ( ) + y * width * 4ll, page->pixels.data ( ) + ( ( spot.y + y ) * static_cast < int64_t > ( PAGES_SIDE ) + spot.x ) * 4, width * 4ll );

	shelf.given++;

	return true;

}