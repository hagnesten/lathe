#pragma once

#include "gpu/vulkan/vulkan_device/vulkan_device.h"
#include "gpu/rays/rays.h"

namespace gpu {

	struct vulkan_rays_object {

		vulkan_ray_structure structure = nullptr;
		vulkan_buffer_object* storage = nullptr;
		uint64_t address = 0;

	};

	uint64_t vulkan_buffer_address ( vulkan_device_state& state, const void* buffer_object );

	vulkan_ray_geometry vulkan_ray_mesh_geometry ( vulkan_device_state& state, const ray_mesh_native& from );

	void* vulkan_rays_make ( vulkan_device_state& state, vulkan_ray_build_info& info, uint32_t count, const char* name, int64_t& scratch_bytes );

	void vulkan_rays_build ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_ray_build_info& info, uint32_t count, void* object, void* scratch );

	void* vulkan_ray_mesh_make ( void* native, const ray_mesh_native& from, const char* name, int64_t& scratch_bytes );

	void* vulkan_ray_scene_make ( void* native, int32_t most, const char* name, int64_t& scratch_bytes );

	void vulkan_rays_drop ( void* native, void* object );

	void vulkan_ray_mesh_build ( void* native, void* list, void* object, const ray_mesh_native& from, void* scratch );

	void vulkan_ray_item_write ( const ray_item_native& item, uint8_t* into );

	void vulkan_ray_scene_build ( void* native, void* list, void* object, void* items, int64_t offset, int32_t count, void* scratch );

}