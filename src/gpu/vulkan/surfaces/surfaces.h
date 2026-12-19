#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

#define VULKAN_COPIED_IMAGES 2

namespace gpu {

	bool vulkan_surfaces_copied ( );

	bool vulkan_copies_build ( vulkan_device_state& state, vulkan_surface_object& surface, surface_images& images, stock::text& reason );

	void* vulkan_copies_make ( vulkan_device_state& state, const surface_desc& desc, surface_images& images, stock::text& reason );

	void vulkan_copy_out ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_surface_object& surface, vulkan_texture_object& image );

	void vulkan_copies_show ( vulkan_device_state& state, vulkan_surface_object& surface );

	bool vulkan_chain_build ( vulkan_device_state& state, vulkan_surface_object& surface, surface_images& images, stock::text& reason );

	void vulkan_chain_release ( vulkan_device_state& state, vulkan_surface_object& surface, bool everything );

	void* vulkan_surface_make ( void* native, const surface_desc& desc, surface_images& images, stock::text& reason );

	void vulkan_surface_drop ( void* native, void* object );

	int32_t vulkan_surface_acquire ( void* native, void* object, surface_images& images, bool& remade );

	void vulkan_surfaces_present ( void* native, void* const* objects, const int32_t* indices, int32_t count );

	bool vulkan_surface_metadata ( void* native, void* object, const hdr_metadata& given );

	bool vulkan_metadata_apply ( vulkan_device_state& state, vulkan_surface_object& surface );

	surface_offer vulkan_surface_offer ( const vulkan_surface_format& given );

	bool vulkan_mode_offered ( const uint32_t* modes, uint32_t count, uint32_t mode );

}