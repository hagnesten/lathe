#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	uint32_t vulkan_memory_type ( const vulkan_memory_properties& memory, uint32_t allowed, memory_kind kind );

	bool vulkan_block_carve ( vulkan_block& block, uint64_t size, uint64_t alignment, uint64_t& offset );

	void vulkan_block_return ( vulkan_block& block, uint64_t offset, uint64_t size );

	uint64_t vulkan_block_fit ( const vulkan_device_state& state, uint32_t type, uint64_t size, memory_kind kind, bool images );

	vulkan_block* vulkan_block_open ( vulkan_device_state& state, uint32_t type, uint64_t size, memory_kind kind, bool images, bool dedicated );

	bool vulkan_memory_elsewhere ( const vulkan_device_state& state, const vulkan_block& block );

	bool vulkan_memory_from ( vulkan_device_state& state, uint32_t type, const vulkan_memory_requirements& needs, memory_kind kind, bool images, vulkan_allocation& out );

	bool vulkan_memory_take ( vulkan_device_state& state, const vulkan_memory_requirements& needs, memory_kind kind, bool images, vulkan_allocation& out );

	void vulkan_memory_give ( vulkan_device_state& state, vulkan_allocation& given );

	void vulkan_memory_close ( vulkan_device_state& state );

	bool vulkan_memory_coherent ( const vulkan_device_state& state, const vulkan_allocation& of );

}