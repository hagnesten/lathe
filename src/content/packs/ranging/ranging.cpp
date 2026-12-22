#include "content/packs/ranging/ranging.h"
#include "content/cooking/serving/serving.h"
#include "content/following/following.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

content::mounted_range* content::ranging_open ( const stock::text& path ) {

	stock::list < uint8_t > cooked;
	stock::text loose;
	int64_t size = -1;
	bool followed = following_place ( path, loose );

	if ( !followed ) {

		os::read_hold hold ( mounting_now.lock );
		const billet* from = nullptr;
		const billet_entry* found = mounting_find ( path, from );

		size = found ? found->size : -1;

	}

	if ( size < 0 && ( ( !followed && !serving_changes ( path ) ) || serving_load ( followed ? loose : path, cooked ) != os::file_error::NONE ) )
		return nullptr;

	mounted_range* made = stock::create < mounted_range > ( stock::memory_tag::ASSETS );

	made->path = path;
	made->whole = size < 0;
	made->size = size < 0 ? cooked.count ( ) : size;
	made->bytes = stock::move ( cooked );
	made->room.resize ( 1 );

	return made;

}

os::file_error content::ranging_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got ) {

	mounted_range& range = *static_cast < mounted_range* > ( given );

	if ( range.whole ) {

		got = stock::clamp ( static_cast < int64_t > ( range.bytes.count ( ) ) - offset, static_cast < int64_t > ( 0 ), size );
		stock::bytes_copy ( into, range.bytes.data ( ) + stock::min ( offset, static_cast < int64_t > ( range.bytes.count ( ) ) ), got );

		return os::file_error::NONE;

	}

	os::read_hold hold ( mounting_now.lock );
	const billet* from = nullptr;
	const billet_entry* found = mounting_find ( range.path, from );
	int64_t start = 0;

	got = 0;

	if ( !found )
		return os::file_error::NOT_FOUND;

	for ( int32_t i = found->first; i < found->first + found->count && got < size; i++ ) {

		const billet_block& block = from->list.blocks [ i ];
		int64_t inside = offset + got - start;

		start += block.raw;

		if ( inside >= block.raw )
			continue;

		if ( range.held != block.first || range.bytes.count ( ) != static_cast < int32_t > ( block.raw ) ) {

			range.held = 0;
			range.bytes.resize ( static_cast < int32_t > ( block.raw ) );

			if ( !billet_block_read ( *from, block, range.bytes.data ( ), range.room [ 0 ] ) )
				return os::file_error::FAILED;

			range.held = block.first;

		}

		int64_t part = stock::min ( size - got, static_cast < int64_t > ( block.raw ) - inside );

		stock::bytes_copy ( static_cast < uint8_t* > ( into ) + got, range.bytes.data ( ) + inside, part );
		got += part;

	}

	return os::file_error::NONE;

}

void content::ranging_drop ( void* given ) {

	stock::destroy ( static_cast < mounted_range* > ( given ) );

}