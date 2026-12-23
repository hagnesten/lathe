#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	uint32_t vulkan_stage_bits ( uint32_t stages );

	uint32_t vulkan_descriptor ( bind_kind kind );

	uint32_t vulkan_vertex_format ( vertex_format kind );

	vulkan_descriptor_pool vulkan_pool_add ( vulkan_device_state& state );

	void* vulkan_shader_make ( void* native, const shader_desc& desc, const char* name );

	void vulkan_shader_drop ( void* native, void* object );

	void* vulkan_layout_make ( void* native, const bind_layout_desc& desc );

	void vulkan_layout_drop ( void* native, void* object );

	int32_t vulkan_table_places ( const bind_layout_desc& desc );

	vulkan_descriptor_pool vulkan_table_pool ( vulkan_device_state& state, int32_t places );

	void* vulkan_set_make ( void* native, void* layout_object, const bind_native* items, int32_t count );

	void vulkan_table_put ( void* native, void* set_object, int32_t slot, int32_t at, void* view_object );

	void vulkan_set_drop ( void* native, void* object );

	void* vulkan_pipeline_make ( void* native, const pipeline_desc& desc, void* const* shaders, void* const* layouts, const char* name );

	void vulkan_pipeline_drop ( void* native, void* object );

	void vulkan_pools_close ( vulkan_device_state& state );

}