#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define STORE_PAGE_BYTES 65536
#define STORE_CLASSES 13
#define STORE_SMALLEST 16

namespace world {

	struct store_handle {

		uint32_t slot = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

	};

	struct store_slot {

		int32_t page = -1;
		int32_t offset = 0;
		int32_t size = 0;
		int32_t room = 0;
		uint32_t generation = 1;
		bool alive = false;

	};

	struct store_block {

		int32_t page = 0;
		int32_t offset = 0;

	};

	struct store_page {

		stock::list < uint8_t > bytes;
		int32_t used = 0;

	};

	struct store {

		stock::list < store_page > pages;
		stock::list < store_slot > slots;
		stock::list < uint32_t > free_slots;
		stock::list < store_block > free_blocks [ STORE_CLASSES ];
		int32_t open_page = -1;
		int32_t alive = 0;

	};

	int32_t store_class ( int32_t size );

	int32_t store_class_room ( int32_t which );

	bool store_place ( store& into, int32_t room, store_block& out );

	void store_give_back ( store& into, const store_slot& slot );

	store_handle store_make ( store& into, int32_t size );

	store_slot* store_slot_of ( store& in, store_handle handle );

	const store_slot* store_slot_of ( const store& in, store_handle handle );

	uint8_t* store_bytes ( store& in, store_handle handle );

	const uint8_t* store_bytes ( const store& in, store_handle handle );

	int32_t store_size ( const store& in, store_handle handle );

	bool store_resize ( store& in, store_handle handle, int32_t size );

	bool store_free ( store& in, store_handle handle );

	bool store_text_set ( store& in, store_handle& handle, const char* letters );

	bool store_put ( store& in, store_handle& handle, const void* bytes, int32_t size );

	const char* store_text ( const store& in, store_handle handle );

}