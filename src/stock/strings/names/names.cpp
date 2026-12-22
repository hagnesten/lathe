#include "stock/strings/names/names.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "os/memory/pages/pages.h"

constinit stock::name_table stock::names_now;

stock::name::name ( const char* words ) : at ( names_find ( words, words ? length ( words ) : 0 ) ) {

}

stock::name::name ( const text& words ) : at ( names_find ( words.get ( ), words.size ( ) ) ) {

}

const stock::name_entry* stock::names_find ( const char* words, int32_t size ) {

	if ( size <= 0 )
		return nullptr;

	uint64_t hash = hash_bytes ( words, size );
	atomic < const name_entry* >& first = names_now.first [ hash % NAMES_BUCKETS ];
	const name_entry* found = names_seek ( first.load ( ), hash, words, size );

	if ( found )
		return found;

	spin_hold hold ( names_now.making );

	found = names_seek ( first.load ( ), hash, words, size );

	if ( found )
		return found;

	uint8_t* room = names_room ( static_cast < int64_t > ( sizeof ( name_entry ) ) + size + 1 );

	if ( !room )
		return nullptr;

	name_entry* made = construct < name_entry > ( room );
	char* kept = reinterpret_cast < char* > ( room + sizeof ( name_entry ) );

	bytes_copy ( kept, words, size );
	kept [ size ] = 0;
	made->next = first.load ( );
	made->hash = hash;
	made->words = kept;
	made->size = size;
	first.store ( made );

	return made;

}

const stock::name_entry* stock::names_seek ( const name_entry* from, uint64_t hash, const char* words, int32_t size ) {

	while ( from && ( from->hash != hash || from->size != size || !bytes_equal ( from->words, words, size ) ) )
		from = from->next;

	return from;

}

uint8_t* stock::names_room ( int64_t size ) {

	int64_t whole = ( size + 7 ) & ~7ll;

	if ( names_now.left < whole ) {

		int64_t page = max < int64_t > ( NAMES_PAGE, whole );

		names_now.room = static_cast < uint8_t* > ( os::pages_take ( page ) );
		names_now.left = names_now.room ? page : 0;

		if ( !names_now.room )
			return nullptr;

	}

	uint8_t* made = names_now.room;

	names_now.room += whole;
	names_now.left -= whole;

	return made;

}