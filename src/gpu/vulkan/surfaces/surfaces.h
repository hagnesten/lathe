#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	bool vulkan_chain_build ( vulkan_device_state& state, vulkan_surface_object& surface, surface_images& images, stock::text& reason );

	void vulkan_chain_release ( vulkan_device_state& state, vulkan_surface_object& surface, bool everything );

	void* vulkan_surface_make ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason );

	void vulkan_surface_drop ( void* native, void* object );

	int32_t vulkan_surface_acquire ( void* native, void* object, surface_images& images, bool& remade );

	void vulkan_surfaces_present ( void* native, void* const* objects, const int32_t* indices, int32_t count );

}