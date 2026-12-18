#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/check/check.h"
#include "os/memory/pages/pages.h"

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

void stock::memory_count ( memory_tag tag, int64_t bytes, int64_t blocks ) {

	int32_t at = static_cast < int32_t > ( tag );
	int64_t now = memory_now.bytes [ at ].add ( bytes );

	memory_now.blocks [ at ].add ( blocks );

	for ( int64_t most = memory_now.most [ at ].load ( ); now > most; ) {

		if ( memory_now.most [ at ].swap_if ( most, now ) )
			return;

	}

}

void* stock::allocate ( int64_t size, memory_tag tag ) {

	LATHE_CHECK ( size >= 0 );

	int64_t total = size + MEMORY_HEADER_SIZE;
	memory_header* header = nullptr;

	if ( total > MEMORY_SLOT_MOST ) {

		int64_t taken = ( total + MEMORY_LARGE_STEP - 1 ) / MEMORY_LARGE_STEP * MEMORY_LARGE_STEP;

		header = static_cast < memory_header* > ( os::pages_take ( taken ) );

		if ( !header )
			return nullptr;

		header->slot = MEMORY_LARGE_SLOT;

	} else {

		int32_t slot = memory_slot_for ( total );

		memory_now.slot_locks [ slot ].lock ( );

		memory_open* found = memory_now.open [ slot ];

		if ( found )
			memory_now.open [ slot ] = found->next;

		memory_now.slot_locks [ slot ].unlock ( );

		if ( !found ) {

			int64_t room = memory_slot_size ( slot );
			spin_hold hold ( memory_now.fresh_lock );

			if ( memory_now.fresh_left < room ) {

				memory_now.fresh = static_cast < uint8_t* > ( os::pages_take ( MEMORY_CHUNK_SIZE ) );
				memory_now.fresh_left = memory_now.fresh ? MEMORY_CHUNK_SIZE : 0;

				if ( !memory_now.fresh )
					return nullptr;

			}

			found = reinterpret_cast < memory_open* > ( memory_now.fresh );
			memory_now.fresh += room;
			memory_now.fresh_left -= room;

		}

		header = reinterpret_cast < memory_header* > ( found );
		header->slot = static_cast < uint32_t > ( slot );

	}

	header->tag = static_cast < uint32_t > ( tag );
	header->size = size;
	memory_count ( tag, size, 1 );

	return header + 1;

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

	memory_count ( static_cast < memory_tag > ( header->tag ), -header->size, -1 );

	if ( header->slot == MEMORY_LARGE_SLOT ) {

		int64_t total = header->size + MEMORY_HEADER_SIZE;

		os::pages_give ( header, ( total + MEMORY_LARGE_STEP - 1 ) / MEMORY_LARGE_STEP * MEMORY_LARGE_STEP );

		return;

	}

	int32_t slot = static_cast < int32_t > ( header->slot );
	memory_open* open = reinterpret_cast < memory_open* > ( header );

	LATHE_CHECK ( slot >= 0 && slot < MEMORY_SLOT_COUNT );

	spin_hold hold ( memory_now.slot_locks [ slot ] );

	open->next = memory_now.open [ slot ];
	memory_now.open [ slot ] = open;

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

	use.bytes = memory_now.bytes [ at ].load ( );
	use.blocks = memory_now.blocks [ at ].load ( );
	use.most_bytes = memory_now.most [ at ].load ( );

	return use;

}

int64_t stock::memory_blocks ( ) {

	int64_t total = 0;

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		total += memory_now.blocks [ i ].load ( );

	return total;

}

int64_t stock::memory_bytes ( ) {

	int64_t total = 0;

	for ( int32_t i = 0; i < static_cast < int32_t > ( memory_tag::COUNT ); i++ )
		total += memory_now.bytes [ i ].load ( );

	return total;

}

const char* stock::memory_tag_name ( memory_tag tag ) {

	const char* names [ static_cast < int32_t > ( memory_tag::COUNT ) ] = { "general", "list", "text", "map", "arena", "pool", "files", "jobs", "proof", "data", "math", "window", "input", "sound", "net", "gpu", "shade", "world", "code", "render", "assets", "editor" };

	return names [ static_cast < int32_t > ( tag ) ];

}