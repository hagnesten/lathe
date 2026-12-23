#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"

#define PAGES_SIDE 1285
#define PAGES_MOST 16
#define PAGES_PICTURE_MOST 256
#define PAGES_EDGE 1
#define PAGES_STEP 8

namespace graphics {

	struct page_spot {

		int32_t page = -1;
		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct page_shelf {

		int32_t page = 0;
		int32_t y = 0;
		int32_t height = 0;
		int32_t used = 0;

	};

	struct page_set {

		stock::list < gpu::texture > pages;
		stock::list < page_shelf > shelves;
		stock::list < page_spot > given_back;

	};

	bool pages_fit ( int32_t width, int32_t height );

	bool pages_reuse ( page_set& set, int32_t width, int32_t height, page_spot& out );

	bool pages_shelve ( page_set& set, int32_t width, int32_t height, page_spot& out );

	bool pages_take ( page_set& set, gpu::device on, int32_t width, int32_t height, page_spot& out );

	void pages_give_back ( page_set& set, page_spot& spot );

	void pages_write ( const uint8_t* pixels, int32_t width, int32_t height, uint8_t* into );

	void pages_stop ( page_set& set, gpu::device on );

}