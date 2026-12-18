#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	extern const uint32_t vulkan_formats [ static_cast < int32_t > ( format::COUNT ) ];

	uint32_t vulkan_format ( format which );

	uint32_t vulkan_aspects ( format which );

	uint32_t vulkan_part_aspect ( texture_part part );

	void vulkan_name ( vulkan_device_state& state, uint32_t kind, const void* object, const char* name );

	bool vulkan_format_usable ( void* native, format which, uint32_t uses );

	void vulkan_memory_used ( void* native, memory_totals& into );

	void* vulkan_buffer_make ( void* native, const buffer_desc& desc, const char* name, uint8_t*& mapped );

	void vulkan_buffer_drop ( void* native, void* object );

	void vulkan_buffer_invalidate ( void* native, void* object, int64_t offset, int64_t size );

	void* vulkan_texture_make ( void* native, const texture_desc& desc, const char* name );

	void vulkan_texture_drop ( void* native, void* object );

	void* vulkan_view_make ( void* native, void* texture_object, const texture_desc& texture, const view_desc& desc );

	void vulkan_view_drop ( void* native, void* object );

	void* vulkan_sampler_make ( void* native, const sampler_desc& desc, const char* name );

	void vulkan_sampler_drop ( void* native, void* object );

}