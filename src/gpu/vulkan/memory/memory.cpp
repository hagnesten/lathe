#include "gpu/vulkan/memory/memory.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

uint32_t gpu::vulkan_memory_type ( const vulkan_memory_properties& memory, uint32_t allowed, memory_kind kind ) {

	uint32_t best = VULKAN_NO_TYPE;
	int32_t best_score = -1;

	for ( uint32_t i = 0; i < memory.type_count; i++ ) {

		if ( ( allowed & ( 1u << i ) ) == 0 )
			continue;

		uint32_t flags = memory.types [ i ].flags;
		bool local = ( flags & VULKAN_MEMORY_DEVICE_LOCAL ) != 0;
		bool visible = ( flags & VULKAN_MEMORY_HOST_VISIBLE ) != 0;
		bool coherent = ( flags & VULKAN_MEMORY_HOST_COHERENT ) != 0;
		bool cached = ( flags & VULKAN_MEMORY_HOST_CACHED ) != 0;
		int32_t score = -1;

		if ( kind == memory_kind::GPU )
			score = !local ? 0 : visible ? 1 : 2;
		else if ( kind == memory_kind::UPLOAD && visible && coherent )
			score = local ? 1 : 2;
		else if ( kind == memory_kind::READBACK && visible )
			score = ( cached ? 2 : 0 ) + ( coherent ? 1 : 0 );

		if ( score > best_score ) {

			best_score = score;
			best = i;

		}

	}

	return best;

}

bool gpu::vulkan_block_carve ( vulkan_block& block, uint64_t size, uint64_t alignment, uint64_t& offset ) {

	if ( alignment == 0 )
		alignment = 1;

	for ( int32_t i = 0; i < block.free.count ( ); i++ ) {

		vulkan_free_range range = block.free [ i ];
		uint64_t start = ( range.offset + alignment - 1 ) / alignment * alignment;
		uint64_t end = start + size;

		if ( end > range.offset + range.size )
			continue;

		uint64_t after = range.offset + range.size - end;

		if ( start > range.offset ) {

			block.free [ i ].size = start - range.offset;

			if ( after > 0 ) {

				vulkan_free_range rest;

				rest.offset = end;
				rest.size = after;
				block.free.insert ( i + 1, rest );

			}

		} else if ( after > 0 ) {

			block.free [ i ].offset = end;
			block.free [ i ].size = after;

		} else {

			block.free.remove ( i );

		}

		block.used += size;
		offset = start;

		return true;

	}

	return false;

}

void gpu::vulkan_block_return ( vulkan_block& block, uint64_t offset, uint64_t size ) {

	int32_t at = 0;

	while ( at < block.free.count ( ) && block.free [ at ].offset < offset )
		at++;

	vulkan_free_range range;

	range.offset = offset;
	range.size = size;
	block.free.insert ( at, range );
	block.used -= size;

	if ( at + 1 < block.free.count ( ) && block.free [ at ].offset + block.free [ at ].size == block.free [ at + 1 ].offset ) {

		block.free [ at ].size += block.free [ at + 1 ].size;
		block.free.remove ( at + 1 );

	}

	if ( at > 0 && block.free [ at - 1 ].offset + block.free [ at - 1 ].size == block.free [ at ].offset ) {

		block.free [ at - 1 ].size += block.free [ at ].size;
		block.free.remove ( at );

	}

}

uint64_t gpu::vulkan_block_fit ( const vulkan_device_state& state, uint32_t type, uint64_t size, memory_kind kind, bool images ) {

	uint64_t made = VULKAN_BLOCK_LEAST;

	for ( const vulkan_block* block : state.blocks )
		if ( !block->dedicated && block->type == type && block->kind == kind && block->images == images && made < VULKAN_BLOCK_SIZE )
			made *= 2;

	while ( made < size * 2 && made < VULKAN_BLOCK_SIZE )
		made *= 2;

	return made;

}

gpu::vulkan_block* gpu::vulkan_block_open ( vulkan_device_state& state, uint32_t type, uint64_t size, memory_kind kind, bool images, bool dedicated ) {

	vulkan_calls& calls = state.opened->calls;
	vulkan_memory_allocate_info info;
	vulkan_memory_flags_info reached;
	vulkan_memory memory = nullptr;

	info.size = size;
	info.memory_type = type;

	if ( state.opened->rays && !images ) {

		reached.flags = VULKAN_MEMORY_HAS_ADDRESS;
		info.next = &reached;

	}

	if ( calls.allocate_memory ( calls.device, &info, nullptr, &memory ) != VULKAN_SUCCESS )
		return nullptr;

	void* mapped = nullptr;

	if ( kind != memory_kind::GPU && calls.map_memory ( calls.device, memory, 0, VULKAN_WHOLE_SIZE, 0, &mapped ) != VULKAN_SUCCESS ) {

		calls.free_memory ( calls.device, memory, nullptr );

		return nullptr;

	}

	vulkan_block* block = stock::construct < vulkan_block > ( stock::allocate ( sizeof ( vulkan_block ), stock::memory_tag::GPU ) );
	vulkan_free_range whole;

	block->memory = memory;
	block->size = size;
	block->type = type;
	block->kind = kind;
	block->images = images;
	block->dedicated = dedicated;
	block->mapped = static_cast < uint8_t* > ( mapped );
	whole.size = size;
	block->free.push ( whole );
	state.blocks.push ( block );

	return block;

}

bool gpu::vulkan_memory_elsewhere ( const vulkan_device_state& state, const vulkan_block& block ) {

	return block.kind == memory_kind::GPU && ( state.opened->memory.types [ block.type ].flags & VULKAN_MEMORY_DEVICE_LOCAL ) == 0;

}

bool gpu::vulkan_memory_from ( vulkan_device_state& state, uint32_t type, const vulkan_memory_requirements& needs, memory_kind kind, bool images, vulkan_allocation& out ) {

	vulkan_block* from = nullptr;

	for ( vulkan_block* block : state.blocks ) {

		if ( needs.size >= VULKAN_DEDICATED_FROM || block->dedicated || block->type != type || block->kind != kind || block->images != images )
			continue;

		if ( vulkan_block_carve ( *block, needs.size, needs.alignment, out.offset ) ) {

			from = block;

			break;

		}

	}

	if ( !from && needs.size < VULKAN_DEDICATED_FROM ) {

		from = vulkan_block_open ( state, type, vulkan_block_fit ( state, type, needs.size, kind, images ), kind, images, false );

		if ( from && !vulkan_block_carve ( *from, needs.size, needs.alignment, out.offset ) )
			return false;

	}

	if ( !from ) {

		from = vulkan_block_open ( state, type, needs.size, kind, images, true );

		if ( !from || !vulkan_block_carve ( *from, needs.size, 1, out.offset ) )
			return false;

	}

	out.block = from;
	out.size = needs.size;
	state.used [ static_cast < int32_t > ( kind ) ] += static_cast < int64_t > ( needs.size );
	state.elsewhere += vulkan_memory_elsewhere ( state, *from ) ? static_cast < int64_t > ( needs.size ) : 0;

	return true;

}

bool gpu::vulkan_memory_take ( vulkan_device_state& state, const vulkan_memory_requirements& needs, memory_kind kind, bool images, vulkan_allocation& out ) {

	uint32_t allowed = needs.memory_types;
	uint32_t type = vulkan_memory_type ( state.opened->memory, allowed, kind );
	bool refused = false;

	out = vulkan_allocation ( );

	while ( type != VULKAN_NO_TYPE ) {

		if ( vulkan_memory_from ( state, type, needs, kind, images, out ) )
			return true;

		state.refused += refused ? 0 : 1;
		refused = true;
		allowed &= ~( 1u << type );
		type = vulkan_memory_type ( state.opened->memory, allowed, kind );

	}

	return false;

}

void gpu::vulkan_memory_give ( vulkan_device_state& state, vulkan_allocation& given ) {

	vulkan_block* block = given.block;

	if ( !block )
		return;

	state.used [ static_cast < int32_t > ( block->kind ) ] -= static_cast < int64_t > ( given.size );
	state.elsewhere -= vulkan_memory_elsewhere ( state, *block ) ? static_cast < int64_t > ( given.size ) : 0;
	vulkan_block_return ( *block, given.offset, given.size );
	given = vulkan_allocation ( );

	if ( block->used != 0 || ( !block->dedicated && state.blocks.count ( ) <= 4 ) )
		return;

	vulkan_calls& calls = state.opened->calls;
	int32_t at = state.blocks.find ( block );

	if ( block->mapped )
		calls.unmap_memory ( calls.device, block->memory );

	calls.free_memory ( calls.device, block->memory, nullptr );

	if ( at >= 0 )
		state.blocks.remove ( at );

	stock::destruct ( block );
	stock::release ( block );

}

void gpu::vulkan_memory_close ( vulkan_device_state& state ) {

	vulkan_calls& calls = state.opened->calls;

	for ( vulkan_block* block : state.blocks ) {

		if ( block->mapped )
			calls.unmap_memory ( calls.device, block->memory );

		calls.free_memory ( calls.device, block->memory, nullptr );
		stock::destruct ( block );
		stock::release ( block );

	}

	state.blocks.clear ( );

}

bool gpu::vulkan_memory_coherent ( const vulkan_device_state& state, const vulkan_allocation& of ) {

	return !of.block || ( state.opened->memory.types [ of.block->type ].flags & VULKAN_MEMORY_HOST_COHERENT ) != 0;

}