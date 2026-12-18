#include "stock/memory/arena/arena.h"

stock::arena::~arena ( ) {

	arena_release ( *this );

}

void* stock::arena_take ( arena& from, int64_t size, int64_t align ) {

	if ( size < 0 || align <= 0 || ( align & ( align - 1 ) ) != 0 )
		return nullptr;

	if ( size == 0 )
		size = 1;

	for ( int32_t attempt = 0; attempt < 2; attempt++ ) {

		arena_block* block = from.top;

		if ( block ) {

			uintptr_t base = reinterpret_cast < uintptr_t > ( block ) + ARENA_HEAD_BYTES;
			uintptr_t at = ( base + static_cast < uintptr_t > ( block->used ) + static_cast < uintptr_t > ( align - 1 ) ) & ~static_cast < uintptr_t > ( align - 1 );
			int64_t end = static_cast < int64_t > ( at - base ) + size;

			if ( end <= block->size ) {

				block->used = end;

				return reinterpret_cast < void* > ( at );

			}

		}

		if ( attempt == 1 )
			break;

		int64_t room = max ( from.block_bytes, size + align );
		arena_block* made = static_cast < arena_block* > ( allocate ( ARENA_HEAD_BYTES + room, from.tag ) );

		if ( !made )
			return nullptr;

		made->previous = from.top;
		made->size = room;
		made->used = 0;
		made->spare = 0;
		from.top = made;

	}

	return nullptr;

}

stock::arena_mark stock::arena_save ( const arena& from ) {

	return { from.top, from.top ? from.top->used : 0 };

}

void stock::arena_rewind ( arena& from, arena_mark mark ) {

	while ( from.top && from.top != mark.block ) {

		arena_block* below = from.top->previous;

		release ( from.top );
		from.top = below;

	}

	if ( from.top )
		from.top->used = min ( from.top->used, mark.used );

}

void stock::arena_reset ( arena& from ) {

	while ( from.top && from.top->previous ) {

		arena_block* below = from.top->previous;

		release ( from.top );
		from.top = below;

	}

	if ( from.top )
		from.top->used = 0;

}

void stock::arena_release ( arena& from ) {

	while ( from.top ) {

		arena_block* below = from.top->previous;

		release ( from.top );
		from.top = below;

	}

}

int64_t stock::arena_used ( const arena& from ) {

	int64_t total = 0;

	for ( const arena_block* block = from.top; block; block = block->previous )
		total += block->used;

	return total;

}

int32_t stock::arena_blocks ( const arena& from ) {

	int32_t count = 0;

	for ( const arena_block* block = from.top; block; block = block->previous )
		count++;

	return count;

}