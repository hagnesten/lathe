#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/threading/locks/locks.h"

#define BOARDS_MARK 0x44524f42u
#define BOARDS_VERSION 1
#define BOARDS_LIST "small.boards"
#define BOARDS_MOST 64
#define BOARDS_KEPT 4
#define BOARDS_SPOTS_MOST 1000000

namespace graphics {

	struct board_spot {

		uint64_t hash = 0;
		int64_t size = 0;
		int32_t board = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct board_picture {

		stock::text path;
		board_spot spot;
		stock::list < uint8_t > pixels;

	};

	struct board_page {

		int32_t which = -1;
		int64_t used = 0;
		stock::list < uint8_t > pixels;

	};

	struct board_shelf {

		stock::text folder;
		stock::list < board_spot > spots;
		stock::list < board_page > pages;
		int64_t clock = 0;
		int64_t given = 0;

	};

	struct board_shelves {

		os::lock guard;
		board_shelf* open = nullptr;

	};

	extern board_shelves boards_now;

	bool boards_before ( const board_spot& one, const board_spot& other );

	stock::text boards_file ( const stock::text& folder, int32_t which );

	bool boards_make ( const stock::text& folder, stock::list < board_picture >& pictures, stock::list < stock::text >& names );

	bool boards_read ( const stock::list < uint8_t >& bytes, stock::list < board_spot >& out );

	bool boards_open ( const stock::text& folder );

	void boards_close ( const stock::text& folder );

	int64_t boards_given ( );

	const board_page* boards_page ( board_shelf& shelf, int32_t which );

	bool boards_take ( const stock::text& path, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

}