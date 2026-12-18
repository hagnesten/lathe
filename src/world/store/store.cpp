#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

int32_t world::store_class ( int32_t size ) {

	int32_t room = STORE_SMALLEST;

	for ( int32_t which = 0; which < STORE_CLASSES; which++ ) {

		if ( size <= room )
			return which;

		room *= 2;

	}

	return -1;

}

int32_t world::store_class_room ( int32_t which ) {

	return STORE_SMALLEST << which;

}

bool world::store_place ( store& into, int32_t room, store_block& out ) {

	int32_t which = store_class ( room );

	if ( which >= 0 && !into.free_blocks [ which ].empty ( ) ) {

		out = into.free_blocks [ which ].back ( );
		into.free_blocks [ which ].pop ( );

		return true;

	}

	if ( which < 0 ) {

		store_page large;

		large.bytes.fill ( room, 0 );
		large.used = room;
		into.pages.push ( stock::move ( large ) );
		out = store_block { into.pages.count ( ) - 1, 0 };

		return true;

	}

	if ( into.open_page < 0 || into.pages [ into.open_page ].used + room > STORE_PAGE_BYTES ) {

		store_page fresh;

		fresh.bytes.fill ( STORE_PAGE_BYTES, 0 );
		into.pages.push ( stock::move ( fresh ) );
		into.open_page = into.pages.count ( ) - 1;

	}

	store_page& page = into.pages [ into.open_page ];

	out = store_block { into.open_page, page.used };
	page.used += room;

	return true;

}

void world::store_give_back ( store& into, const store_slot& slot ) {

	int32_t which = store_class ( slot.room );

	if ( which >= 0 && store_class_room ( which ) == slot.room ) {

		into.free_blocks [ which ].push ( store_block { slot.page, slot.offset } );

		return;

	}

	into.pages [ slot.page ].bytes.clear ( );
	into.pages [ slot.page ].used = 0;

}

world::store_handle world::store_make ( store& into, int32_t size ) {

	if ( size < 0 )
		return store_handle ( );

	int32_t which = store_class ( size );
	int32_t room = which >= 0 ? store_class_room ( which ) : size;
	store_block block;

	if ( !store_place ( into, room, block ) )
		return store_handle ( );

	uint32_t index = 0;

	if ( !into.free_slots.empty ( ) ) {

		index = into.free_slots.back ( );
		into.free_slots.pop ( );

	} else {

		index = static_cast < uint32_t > ( into.slots.count ( ) );
		into.slots.push ( store_slot ( ) );

	}

	store_slot& slot = into.slots [ static_cast < int32_t > ( index ) ];

	slot.page = block.page;
	slot.offset = block.offset;
	slot.size = size;
	slot.room = room;
	slot.alive = true;
	into.alive++;
	stock::bytes_zero ( into.pages [ block.page ].bytes.data ( ) + block.offset, room );

	return { index, slot.generation };

}

world::store_slot* world::store_slot_of ( store& in, store_handle handle ) {

	if ( !handle.valid ( ) || handle.slot >= static_cast < uint32_t > ( in.slots.count ( ) ) )
		return nullptr;

	store_slot& slot = in.slots [ static_cast < int32_t > ( handle.slot ) ];

	return slot.alive && slot.generation == handle.generation ? &slot : nullptr;

}

const world::store_slot* world::store_slot_of ( const store& in, store_handle handle ) {

	if ( !handle.valid ( ) || handle.slot >= static_cast < uint32_t > ( in.slots.count ( ) ) )
		return nullptr;

	const store_slot& slot = in.slots [ static_cast < int32_t > ( handle.slot ) ];

	return slot.alive && slot.generation == handle.generation ? &slot : nullptr;

}

uint8_t* world::store_bytes ( store& in, store_handle handle ) {

	store_slot* slot = store_slot_of ( in, handle );

	return slot ? in.pages [ slot->page ].bytes.data ( ) + slot->offset : nullptr;

}

const uint8_t* world::store_bytes ( const store& in, store_handle handle ) {

	const store_slot* slot = store_slot_of ( in, handle );

	return slot ? in.pages [ slot->page ].bytes.data ( ) + slot->offset : nullptr;

}

int32_t world::store_size ( const store& in, store_handle handle ) {

	const store_slot* slot = store_slot_of ( in, handle );

	return slot ? slot->size : 0;

}

bool world::store_resize ( store& in, store_handle handle, int32_t size ) {

	store_slot* slot = store_slot_of ( in, handle );

	if ( !slot || size < 0 )
		return false;

	if ( size <= slot->room ) {

		uint8_t* bytes = in.pages [ slot->page ].bytes.data ( ) + slot->offset;

		if ( size > slot->size )
			stock::bytes_zero ( bytes + slot->size, size - slot->size );

		slot->size = size;

		return true;

	}

	int32_t which = store_class ( size );
	int32_t room = which >= 0 ? store_class_room ( which ) : size;
	store_block block;
	store_slot old = *slot;

	if ( !store_place ( in, room, block ) )
		return false;

	slot = store_slot_of ( in, handle );

	uint8_t* to = in.pages [ block.page ].bytes.data ( ) + block.offset;

	stock::bytes_zero ( to, room );
	stock::bytes_copy ( to, in.pages [ old.page ].bytes.data ( ) + old.offset, old.size );
	store_give_back ( in, old );
	slot->page = block.page;
	slot->offset = block.offset;
	slot->size = size;
	slot->room = room;

	return true;

}

bool world::store_free ( store& in, store_handle handle ) {

	store_slot* slot = store_slot_of ( in, handle );

	if ( !slot )
		return false;

	store_give_back ( in, *slot );
	slot->alive = false;
	slot->generation = slot->generation + 1 == 0 ? 1 : slot->generation + 1;
	in.free_slots.push ( handle.slot );
	in.alive--;

	return true;

}

bool world::store_text_set ( store& in, store_handle& handle, const char* letters ) {

	int32_t size = stock::length ( letters ? letters : "" ) + 1;

	if ( !store_slot_of ( in, handle ) )
		handle = store_make ( in, size );
	else if ( !store_resize ( in, handle, size ) )
		return false;

	uint8_t* bytes = store_bytes ( in, handle );

	if ( !bytes )
		return false;

	stock::bytes_copy ( bytes, letters ? letters : "", size );

	return true;

}

bool world::store_put ( store& in, store_handle& handle, const void* bytes, int32_t size ) {

	if ( size <= 0 ) {

		store_free ( in, handle );
		handle = store_handle ( );

		return true;

	}

	if ( !store_slot_of ( in, handle ) )
		handle = store_make ( in, size );
	else if ( !store_resize ( in, handle, size ) )
		return false;

	uint8_t* place = store_bytes ( in, handle );

	if ( !place )
		return false;

	stock::bytes_copy ( place, bytes, size );

	return true;

}

const char* world::store_text ( const store& in, store_handle handle ) {

	const uint8_t* bytes = store_bytes ( in, handle );

	return bytes && store_size ( in, handle ) > 0 ? reinterpret_cast < const char* > ( bytes ) : "";

}