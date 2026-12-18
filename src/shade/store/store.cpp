#include "shade/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/text/text.h"

shade::store::~store ( ) {

	while ( blocks ) {

		store_block* next = blocks->next;

		stock::release ( blocks );
		blocks = next;

	}

}

void* shade::store::take ( int64_t size ) {

	int64_t wanted = ( size + 7 ) & ~static_cast < int64_t > ( 7 );

	if ( wanted > left ) {

		int64_t room = wanted > STORE_BLOCK_SIZE / 4 ? wanted : STORE_BLOCK_SIZE;
		store_block* made = static_cast < store_block* > ( stock::allocate ( room + 16, stock::memory_tag::SHADE ) );

		made->next = blocks;
		blocks = made;

		if ( room != STORE_BLOCK_SIZE ) {

			void* whole = reinterpret_cast < uint8_t* > ( made ) + 16;

			stock::bytes_zero ( whole, wanted );
			taken += wanted;

			return whole;

		}

		open = reinterpret_cast < uint8_t* > ( made ) + 16;
		left = room;

	}

	void* given = open;

	open += wanted;
	left -= wanted;
	taken += wanted;
	stock::bytes_zero ( given, wanted );

	return given;

}

shade::slice shade::store::keep ( const char* letters, int32_t size ) {

	slice kept;
	char* made = static_cast < char* > ( take ( static_cast < int64_t > ( size ) + 1 ) );

	stock::bytes_copy ( made, letters, size );
	kept.letters = made;
	kept.size = size;

	return kept;

}

shade::slice shade::slice_of ( const char* letters ) {

	slice made;

	made.letters = letters;
	made.size = stock::length ( letters );

	return made;

}

bool shade::slice_same ( slice a, slice b ) {

	return a.size == b.size && stock::bytes_equal ( a.letters, b.letters, a.size );

}

bool shade::slice_is ( slice a, const char* b ) {

	int32_t at = 0;

	while ( at < a.size && b [ at ] && a.letters [ at ] == b [ at ] )
		at++;

	return at == a.size && b [ at ] == 0;

}