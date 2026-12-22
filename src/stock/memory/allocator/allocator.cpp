#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/check/check.h"
#include "stock/essentials/basics/basics.h"
#include "os/memory/pages/pages.h"
#include "os/threading/thread_storage/thread_storage.h"

constinit stock::memory_state stock::memory_now;

int32_t stock::memory_slot_for ( int64_t total ) {

	if ( total <= 128 )
		return static_cast < int32_t > ( ( total + 15 ) / 16 ) - 1;

	int32_t top = 63 - __builtin_clzll ( static_cast < uint64_t > ( total - 1 ) );
	int64_t step = 1ll << ( top - 2 );
	int32_t part = static_cast < int32_t > ( ( total - 1 - ( 1ll << top ) ) / step );

	return 8 + ( top - 7 ) * 4 + part;

}

int64_t stock::memory_slot_size ( int32_t slot ) {

	if ( slot < 8 )
		return ( slot + 1 ) * 16;

	int32_t top = 7 + ( slot - 8 ) / 4;

	return ( 1ll << top ) + ( ( slot - 8 ) % 4 + 1 ) * ( 1ll << ( top - 2 ) );

}

void stock::memory_count_shared ( int32_t tag, int64_t bytes, int64_t blocks ) {

	int64_t now = memory_now.bytes [ tag ].add ( bytes );

	memory_now.blocks [ tag ].add ( blocks );

	for ( int64_t most = memory_now.most [ tag ].load ( ); now > most; ) {

		if ( memory_now.most [ tag ].swap_if ( most, now ) )
			return;

	}

}

void stock::memory_count ( memory_tag tag, int64_t bytes, int64_t blocks ) {

	memory_count_in ( memory_cache_here ( ), tag, bytes, blocks );

}

void stock::memory_count_in ( memory_cache* cache, memory_tag tag, int64_t bytes, int64_t blocks ) {

	int32_t at = static_cast < int32_t > ( tag );

	if ( !cache ) {

		memory_count_shared ( at, bytes, blocks );

		return;

	}

	int64_t pending_bytes = cache->bytes [ at ].load_relaxed ( ) + bytes;
	int64_t pending_blocks = cache->blocks [ at ].load_relaxed ( ) + blocks;

	if ( pending_bytes < MEMORY_COUNT_FLUSH && pending_bytes > -MEMORY_COUNT_FLUSH ) {

		cache->bytes [ at ].store_relaxed ( pending_bytes );
		cache->blocks [ at ].store_relaxed ( pending_blocks );

		return;

	}

	spin_hold hold ( memory_now.cache_lock );

	cache->bytes [ at ].store_relaxed ( 0 );
	cache->blocks [ at ].store_relaxed ( 0 );
	memory_count_shared ( at, pending_bytes, pending_blocks );

}

int64_t stock::memory_pending_bytes ( int32_t tag ) {

	int64_t total = 0;

	for ( memory_cache* each = memory_now.cache_first; each; each = each->next_cache )
		total += each->bytes [ tag ].load_relaxed ( );

	return total;

}

int64_t stock::memory_pending_blocks ( int32_t tag ) {

	int64_t total = 0;

	for ( memory_cache* each = memory_now.cache_first; each; each = each->next_cache )
		total += each->blocks [ tag ].load_relaxed ( );

	return total;

}

void* stock::allocate ( int64_t size, memory_tag tag ) {

	LATHE_CHECK ( size >= 0 );

	int64_t total = size + MEMORY_HEADER_SIZE;
	memory_header* header = nullptr;
	memory_cache* cache = memory_cache_here ( );

	if ( total > MEMORY_SLOT_MOST ) {

		int64_t taken = ( total + MEMORY_LARGE_STEP - 1 ) / MEMORY_LARGE_STEP * MEMORY_LARGE_STEP;

		header = static_cast < memory_header* > ( os::pages_take ( taken ) );

		if ( !header )
			return nullptr;

		header->slot = MEMORY_LARGE_SLOT;

	} else {

		int32_t slot = memory_slot_for ( total );
		memory_open* found = nullptr;

		if ( cache ) {

			found = cache->open [ slot ];

			if ( !found ) {

				found = memory_batch_take ( slot, memory_cache_limit ( slot ) / 2 );

				if ( !found )
					return nullptr;

				int32_t got = 0;

				for ( memory_open* each = found; each; each = each->next )
					got++;

				cache->held [ slot ] = got;

			}

			cache->open [ slot ] = found->next;
			cache->held [ slot ]--;

		} else {

			found = memory_block_take ( slot );

			if ( !found )
				return nullptr;

		}

		header = reinterpret_cast < memory_header* > ( found );
		header->slot = static_cast < uint32_t > ( slot );

	}

	if ( cache )
		cache->made++;

	header->tag = static_cast < uint32_t > ( tag );
	header->size = size;
	memory_count_in ( cache, tag, size, 1 );

	if ( cache )
		cache->taken++;

	return header + 1;

}

int64_t stock::memory_made_here ( ) {

	const memory_cache* cache = memory_cache_here ( );

	return cache ? cache->made : 0;

}

void* stock::allocate_zeroed ( int64_t size, memory_tag tag ) {

	void* block = allocate ( size, tag );

	if ( block )
		bytes_zero ( block, size );

	return block;

}

void* stock::reallocate ( void* block, int64_t size, memory_tag tag ) {

	if ( !block )
		return allocate ( size, tag );

	memory_header* header = static_cast < memory_header* > ( block ) - 1;

	if ( size <= block_room ( block ) ) {

		memory_count ( static_cast < memory_tag > ( header->tag ), size - header->size, 0 );
		header->size = size;

		return block;

	}

	void* moved = allocate ( size, static_cast < memory_tag > ( header->tag ) );

	if ( !moved )
		return nullptr;

	bytes_copy ( moved, block, header->size );
	release ( block );

	return moved;

}

void stock::release ( void* block ) {

	if ( !block )
		return;

	memory_header* header = static_cast < memory_header* > ( block ) - 1;
	memory_cache* cache = memory_cache_here ( );

	memory_count_in ( cache, static_cast < memory_tag > ( header->tag ), -header->size, -1 );

	if ( header->slot == MEMORY_LARGE_SLOT ) {

		int64_t total = header->size + MEMORY_HEADER_SIZE;

		os::pages_give ( header, ( total + MEMORY_LARGE_STEP - 1 ) / MEMORY_LARGE_STEP * MEMORY_LARGE_STEP );

		return;

	}

	int32_t slot = static_cast < int32_t > ( header->slot );
	memory_open* open = reinterpret_cast < memory_open* > ( header );

	LATHE_CHECK ( slot >= 0 && slot < MEMORY_SLOT_COUNT );

	if ( !cache ) {

		memory_block_give ( slot, open );

		return;

	}

	int32_t limit = memory_cache_limit ( slot );

	open->next = cache->open [ slot ];
	cache->open [ slot ] = open;

	if ( ++cache->held [ slot ] <= limit )
		return;

	int32_t keep = limit / 2;
	memory_open* last = cache->open [ slot ];

	for ( int32_t i = 1; i < keep; i++ )
		last = last->next;

	memory_open* batch = last->next;

	last->next = nullptr;
	cache->held [ slot ] = keep;
	memory_batch_give ( slot, batch );

}

int32_t stock::memory_cache_limit ( int32_t slot ) {

	int64_t fits = MEMORY_CACHE_BYTES / memory_slot_size ( slot );

	return static_cast < int32_t > ( clamp < int64_t > ( fits, MEMORY_CACHE_LEAST, MEMORY_CACHE_MOST ) );

}

stock::memory_cache* stock::memory_cache_here ( ) {

	os::thread_block& block = os::thread_block_now ( );

	if ( block.memory )
		return static_cast < memory_cache* > ( block.memory );

	if ( block.ending )
		return nullptr;

	if ( memory_now.hooked.load ( ) == 0 ) {

		if ( !os::thread_end_hook_add ( memory_cache_end ) )
			return nullptr;

		memory_now.hooked.store ( 1 );

	}

	memory_open* room = memory_block_take ( memory_slot_for ( static_cast < int64_t > ( sizeof ( memory_cache ) ) ) );

	if ( !room )
		return nullptr;

	memory_cache* cache = construct < memory_cache > ( room );

	{

		spin_hold hold ( memory_now.cache_lock );

		cache->next_cache = memory_now.cache_first;

		if ( memory_now.cache_first )
			memory_now.cache_first->previous_cache = cache;

		memory_now.cache_first = cache;

	}

	block.memory = cache;
	memory_now.caches.add ( 1 );

	return cache;

}

void stock::memory_cache_end ( os::thread_block& block ) {

	memory_cache* cache = static_cast < memory_cache* > ( block.memory );

	if ( !cache )
		return;

	block.memory = nullptr;

	{

		spin_hold hold ( memory_now.cache_lock );

		for ( int32_t tag = 0; tag < static_cast < int32_t > ( memory_tag::COUNT ); tag++ )
			if ( cache->bytes [ tag ].load_relaxed ( ) != 0 || cache->blocks [ tag ].load_relaxed ( ) != 0 )
				memory_count_shared ( tag, cache->bytes [ tag ].load_relaxed ( ), cache->blocks [ tag ].load_relaxed ( ) );

		if ( cache->previous_cache )
			cache->previous_cache->next_cache = cache->next_cache;
		else
			memory_now.cache_first = cache->next_cache;

		if ( cache->next_cache )
			cache->next_cache->previous_cache = cache->previous_cache;

	}

	for ( int32_t slot = 0; slot < MEMORY_SLOT_COUNT; slot++ )
		if ( cache->open [ slot ] )
			memory_batch_give ( slot, cache->open [ slot ] );

	memory_block_give ( memory_slot_for ( static_cast < int64_t > ( sizeof ( memory_cache ) ) ), reinterpret_cast < memory_open* > ( cache ) );
	memory_now.caches.subtract ( 1 );

}

int32_t stock::memory_cache_held ( int32_t slot ) {

	memory_cache* cache = static_cast < memory_cache* > ( os::thread_block_now ( ).memory );

	return cache ? cache->held [ slot ] : 0;

}

int64_t stock::memory_cache_taken ( ) {

	memory_cache* cache = static_cast < memory_cache* > ( os::thread_block_now ( ).memory );

	return cache ? cache->taken : 0;

}

int32_t stock::memory_caches ( ) {

	return memory_now.caches.load ( );

}

int64_t stock::memory_shared_blocks ( int32_t slot ) {

	spin_hold hold ( memory_now.slot_locks [ slot ] );
	int64_t total = 0;

	for ( memory_open* batch = memory_now.open [ slot ]; batch; batch = batch->next_batch )
		for ( memory_open* each = batch; each; each = each->next )
			total++;

	return total;

}

stock::memory_open* stock::memory_batch_take ( int32_t slot, int32_t wanted ) {

	{

		spin_hold hold ( memory_now.slot_locks [ slot ] );
		memory_open* batch = memory_now.open [ slot ];

		if ( batch ) {

			memory_now.open [ slot ] = batch->next_batch;

			return batch;

		}

	}

	return memory_fresh_take ( slot, wanted );

}

void stock::memory_batch_give ( int32_t slot, memory_open* first ) {

	spin_hold hold ( memory_now.slot_locks [ slot ] );

	first->next_batch = memory_now.open [ slot ];
	memory_now.open [ slot ] = first;

}

stock::memory_open* stock::memory_fresh_take ( int32_t slot, int32_t wanted ) {

	int64_t room = memory_slot_size ( slot );
	spin_hold hold ( memory_now.fresh_lock );

	if ( memory_now.fresh_left < room ) {

		memory_now.fresh = static_cast < uint8_t* > ( os::pages_take ( MEMORY_CHUNK_SIZE ) );
		memory_now.fresh_left = memory_now.fresh ? MEMORY_CHUNK_SIZE : 0;

		if ( !memory_now.fresh )
			return nullptr;

	}

	int64_t fits = memory_now.fresh_left / room;
	int32_t count = static_cast < int32_t > ( fits < wanted ? fits : wanted );
	memory_open* first = reinterpret_cast < memory_open* > ( memory_now.fresh );

	if ( count < 1 )
		count = 1;

	for ( int32_t i = 0; i < count; i++ ) {

		memory_open* each = reinterpret_cast < memory_open* > ( memory_now.fresh + i * room );

		each->next = i + 1 < count ? reinterpret_cast < memory_open* > ( memory_now.fresh + ( i + 1 ) * room ) : nullptr;
		each->next_batch = nullptr;

	}

	memory_now.fresh += count * room;
	memory_now.fresh_left -= count * room;

	return first;

}

stock::memory_open* stock::memory_block_take ( int32_t slot ) {

	{

		spin_hold hold ( memory_now.slot_locks [ slot ] );
		memory_open* batch = memory_now.open [ slot ];

		if ( batch ) {

			if ( batch->next ) {

				batch->next->next_batch = batch->next_batch;
				memory_now.open [ slot ] = batch->next;

			} else {

				memory_now.open [ slot ] = batch->next_batch;

			}

			return batch;

		}

	}

	return memory_fresh_take ( slot, 1 );

}

void stock::memory_block_give ( int32_t slot, memory_open* block ) {

	block->next = nullptr;
	memory_batch_give ( slot, block );

}

int64_t stock::block_room ( const void* block ) {

	const memory_header* header = static_cast < const memory_header* > ( block ) - 1;

	if ( header->slot != MEMORY_LARGE_SLOT )
		return memory_slot_size ( static_cast < int32_t > ( header->slot ) ) - MEMORY_HEADER_SIZE;

	int64_t total = header->size + MEMORY_HEADER_SIZE;

	return ( total + MEMORY_LARGE_STEP - 1 ) / MEMORY_LARGE_STEP * MEMORY_LARGE_STEP - MEMORY_HEADER_SIZE;

}

stock::memory_use stock::memory_used ( memory_tag tag ) {

	int32_t at = static_cast < int32_t > ( tag );
	memory_use use;
	spin_hold hold ( memory_now.cache_lock );

	use.bytes = memory_now.bytes [ at ].load ( ) + memory_pending_bytes ( at );
	use.blocks = memory_now.blocks [ at ].load ( ) + memory_pending_blocks ( at );
	use.most_bytes = max ( memory_now.most [ at ].load ( ), use.bytes );

	return use;

}

int64_t stock::memory_blocks ( ) {

	int64_t total = 0;
	spin_hold hold ( memory_now.cache_lock );

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		total += memory_now.blocks [ i ].load ( ) + memory_pending_blocks ( i );

	return total;

}

int64_t stock::memory_bytes ( ) {

	int64_t total = 0;
	spin_hold hold ( memory_now.cache_lock );

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		total += memory_now.bytes [ i ].load ( ) + memory_pending_bytes ( i );

	return total;

}

const char* stock::memory_tag_name ( memory_tag tag ) {

	const char* names [ static_cast < int32_t > ( memory_tag::COUNT ) ] = { "general", "list", "text", "map", "arena", "pool", "files", "jobs", "tests", "data", "math", "window", "input", "sound", "net", "gpu", "shade", "world", "code", "render", "assets", "editor", "profiler" };

	return names [ static_cast < int32_t > ( tag ) ];

}