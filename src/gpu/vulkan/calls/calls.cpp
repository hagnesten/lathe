#include "gpu/vulkan/calls/calls.h"
#include "os/process/library/library.h"
#include "stock/strings/writer/writer.h"

constinit gpu::vulkan_library gpu::vulkan_library_now;

bool gpu::vulkan_load_library ( stock::text& reason ) {

	vulkan_library& library = vulkan_library_now;

	if ( library.create_instance )
		return true;

	const char* name = os::library_name ( os::known_library::VULKAN );

	if ( !os::library_support ( ) ) {

		reason = stock::writer ( ).add ( "this build of Lathe is static and cannot load " ).add ( name ).take ( );

		return false;

	}

	if ( !library.module )
		library.module = os::library_open ( name );

	if ( !library.module ) {

		reason = stock::writer ( ).add ( name ).add ( " was not found: no Vulkan driver is installed" ).take ( );

		return false;

	}

	library.get_instance_address = reinterpret_cast < vulkan_get_instance_address_call > ( os::library_find ( library.module, "vkGetInstanceProcAddr" ) );

	if ( !library.get_instance_address ) {

		reason = stock::writer ( ).add ( name ).add ( " has no vkGetInstanceProcAddr" ).take ( );

		return false;

	}

	library.instance_version = reinterpret_cast < vulkan_instance_version_call > ( library.get_instance_address ( nullptr, "vkEnumerateInstanceVersion" ) );
	library.instance_extensions = reinterpret_cast < vulkan_instance_extensions_call > ( library.get_instance_address ( nullptr, "vkEnumerateInstanceExtensionProperties" ) );
	library.create_instance = reinterpret_cast < vulkan_create_instance_call > ( library.get_instance_address ( nullptr, "vkCreateInstance" ) );

	if ( !library.instance_version ) {

		reason = stock::text ( "the Vulkan loader is older than 1.1; Vulkan 1.3 is needed" );
		library.create_instance = nullptr;

		return false;

	}

	if ( !library.instance_extensions || !library.create_instance ) {

		reason = stock::text ( "the Vulkan loader is missing vkCreateInstance" );
		library.create_instance = nullptr;

		return false;

	}

	return true;

}

gpu::vulkan_function gpu::vulkan_instance_address ( vulkan_calls& from, const char* name ) {

	return vulkan_library_now.get_instance_address ? vulkan_library_now.get_instance_address ( from.instance, name ) : nullptr;

}

gpu::vulkan_function gpu::vulkan_device_address ( vulkan_calls& from, const char* name ) {

	return from.get_device_address ? from.get_device_address ( from.device, name ) : nullptr;

}

bool gpu::vulkan_load_instance ( vulkan_calls& into, stock::text& missing ) {

	bool fine = true;

	fine = vulkan_fetch_instance ( into, into.get_device_address, "vkGetDeviceProcAddr", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.destroy_instance, "vkDestroyInstance", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.physical_devices, "vkEnumeratePhysicalDevices", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.physical_properties, "vkGetPhysicalDeviceProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.physical_features, "vkGetPhysicalDeviceFeatures2", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.queue_families, "vkGetPhysicalDeviceQueueFamilyProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.physical_memory, "vkGetPhysicalDeviceMemoryProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.format_properties, "vkGetPhysicalDeviceFormatProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.image_format_properties, "vkGetPhysicalDeviceImageFormatProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.device_extensions, "vkEnumerateDeviceExtensionProperties", missing ) && fine;
	fine = vulkan_fetch_instance ( into, into.create_device, "vkCreateDevice", missing ) && fine;

	stock::text optional;

	vulkan_fetch_instance ( into, into.destroy_surface, "vkDestroySurfaceKHR", optional );
	vulkan_fetch_instance ( into, into.create_win32_surface, "vkCreateWin32SurfaceKHR", optional );
	vulkan_fetch_instance ( into, into.surface_support, "vkGetPhysicalDeviceSurfaceSupportKHR", optional );
	vulkan_fetch_instance ( into, into.surface_capabilities, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR", optional );
	vulkan_fetch_instance ( into, into.surface_formats, "vkGetPhysicalDeviceSurfaceFormatsKHR", optional );
	vulkan_fetch_instance ( into, into.surface_present_modes, "vkGetPhysicalDeviceSurfacePresentModesKHR", optional );
	vulkan_fetch_instance ( into, into.set_object_name, "vkSetDebugUtilsObjectNameEXT", optional );
	vulkan_fetch_instance ( into, into.command_label_begin, "vkCmdBeginDebugUtilsLabelEXT", optional );
	vulkan_fetch_instance ( into, into.command_label_end, "vkCmdEndDebugUtilsLabelEXT", optional );

	return fine;

}

bool gpu::vulkan_load_device ( vulkan_calls& into, bool swapchain, bool hdr, bool rays, stock::text& missing ) {

	bool fine = true;

	fine = vulkan_fetch_device ( into, into.destroy_device, "vkDestroyDevice", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.get_queue, "vkGetDeviceQueue", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.device_wait, "vkDeviceWaitIdle", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.queue_wait, "vkQueueWaitIdle", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.allocate_memory, "vkAllocateMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.free_memory, "vkFreeMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.map_memory, "vkMapMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.unmap_memory, "vkUnmapMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.flush_ranges, "vkFlushMappedMemoryRanges", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.invalidate_ranges, "vkInvalidateMappedMemoryRanges", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_buffer, "vkCreateBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_buffer, "vkDestroyBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.buffer_requirements, "vkGetBufferMemoryRequirements", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.bind_buffer, "vkBindBufferMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_image, "vkCreateImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_image, "vkDestroyImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.image_requirements, "vkGetImageMemoryRequirements", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.bind_image, "vkBindImageMemory", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_image_view, "vkCreateImageView", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_image_view, "vkDestroyImageView", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_sampler, "vkCreateSampler", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_sampler, "vkDestroySampler", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_shader_module, "vkCreateShaderModule", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_shader_module, "vkDestroyShaderModule", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_set_layout, "vkCreateDescriptorSetLayout", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_set_layout, "vkDestroyDescriptorSetLayout", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_pipeline_layout, "vkCreatePipelineLayout", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_pipeline_layout, "vkDestroyPipelineLayout", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_descriptor_pool, "vkCreateDescriptorPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_descriptor_pool, "vkDestroyDescriptorPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.allocate_sets, "vkAllocateDescriptorSets", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.free_sets, "vkFreeDescriptorSets", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.update_sets, "vkUpdateDescriptorSets", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_graphics_pipelines, "vkCreateGraphicsPipelines", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_compute_pipelines, "vkCreateComputePipelines", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_pipeline, "vkDestroyPipeline", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_pipeline_cache, "vkCreatePipelineCache", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_pipeline_cache, "vkDestroyPipelineCache", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.pipeline_cache_data, "vkGetPipelineCacheData", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_command_pool, "vkCreateCommandPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_command_pool, "vkDestroyCommandPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.reset_command_pool, "vkResetCommandPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.allocate_command_buffers, "vkAllocateCommandBuffers", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.free_command_buffers, "vkFreeCommandBuffers", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.begin_command_buffer, "vkBeginCommandBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.end_command_buffer, "vkEndCommandBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_semaphore, "vkCreateSemaphore", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_semaphore, "vkDestroySemaphore", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.semaphore_value, "vkGetSemaphoreCounterValue", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.wait_semaphores, "vkWaitSemaphores", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_fence, "vkCreateFence", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_fence, "vkDestroyFence", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.wait_fences, "vkWaitForFences", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.reset_fences, "vkResetFences", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.queue_submit, "vkQueueSubmit2", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.create_query_pool, "vkCreateQueryPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.destroy_query_pool, "vkDestroyQueryPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.query_results, "vkGetQueryPoolResults", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.reset_query_pool, "vkResetQueryPool", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_barrier, "vkCmdPipelineBarrier2", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_begin_rendering, "vkCmdBeginRendering", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_end_rendering, "vkCmdEndRendering", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_bind_pipeline, "vkCmdBindPipeline", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_bind_sets, "vkCmdBindDescriptorSets", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_push_constants, "vkCmdPushConstants", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_bind_vertex_buffers, "vkCmdBindVertexBuffers", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_bind_index_buffer, "vkCmdBindIndexBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_set_viewport, "vkCmdSetViewport", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_set_scissor, "vkCmdSetScissor", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_set_blend_constants, "vkCmdSetBlendConstants", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_set_stencil_reference, "vkCmdSetStencilReference", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_draw, "vkCmdDraw", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_draw_indexed, "vkCmdDrawIndexed", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_draw_indirect, "vkCmdDrawIndirect", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_draw_indexed_indirect, "vkCmdDrawIndexedIndirect", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_dispatch, "vkCmdDispatch", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_dispatch_indirect, "vkCmdDispatchIndirect", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_copy_buffer, "vkCmdCopyBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_copy_image, "vkCmdCopyImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_copy_buffer_to_image, "vkCmdCopyBufferToImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_copy_image_to_buffer, "vkCmdCopyImageToBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_blit_image, "vkCmdBlitImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_clear_color, "vkCmdClearColorImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_clear_depth, "vkCmdClearDepthStencilImage", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_fill_buffer, "vkCmdFillBuffer", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_write_timestamp, "vkCmdWriteTimestamp2", missing ) && fine;
	fine = vulkan_fetch_device ( into, into.command_reset_queries, "vkCmdResetQueryPool", missing ) && fine;

	if ( swapchain ) {

		fine = vulkan_fetch_device ( into, into.create_swapchain, "vkCreateSwapchainKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.destroy_swapchain, "vkDestroySwapchainKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.swapchain_images, "vkGetSwapchainImagesKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.acquire_image, "vkAcquireNextImageKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.queue_present, "vkQueuePresentKHR", missing ) && fine;

	}

	if ( rays ) {

		fine = vulkan_fetch_device ( into, into.buffer_address, "vkGetBufferDeviceAddress", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.create_rays, "vkCreateAccelerationStructureKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.destroy_rays, "vkDestroyAccelerationStructureKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.ray_address, "vkGetAccelerationStructureDeviceAddressKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.ray_sizes, "vkGetAccelerationStructureBuildSizesKHR", missing ) && fine;
		fine = vulkan_fetch_device ( into, into.command_build_rays, "vkCmdBuildAccelerationStructuresKHR", missing ) && fine;

	}

	if ( hdr ) {

		stock::text optional;

		vulkan_fetch_device ( into, into.set_hdr_metadata, "vkSetHdrMetadataEXT", optional );

	}

	return fine;

}

const char* gpu::vulkan_result_name ( int32_t result ) {

	switch ( result ) {

		case VULKAN_SUCCESS: return "VK_SUCCESS";
		case VULKAN_NOT_READY: return "VK_NOT_READY";
		case VULKAN_TIMEOUT: return "VK_TIMEOUT";
		case VULKAN_INCOMPLETE: return "VK_INCOMPLETE";
		case VULKAN_SUBOPTIMAL: return "VK_SUBOPTIMAL_KHR";
		case VULKAN_PIPELINE_COMPILE_REQUIRED: return "VK_PIPELINE_COMPILE_REQUIRED";
		case VULKAN_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
		case VULKAN_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
		case VULKAN_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
		case VULKAN_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
		case VULKAN_ERROR_MEMORY_MAP_FAILED: return "VK_ERROR_MEMORY_MAP_FAILED";
		case VULKAN_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
		case VULKAN_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
		case VULKAN_ERROR_FEATURE_NOT_PRESENT: return "VK_ERROR_FEATURE_NOT_PRESENT";
		case VULKAN_ERROR_INCOMPATIBLE_DRIVER: return "VK_ERROR_INCOMPATIBLE_DRIVER";
		case VULKAN_ERROR_TOO_MANY_OBJECTS: return "VK_ERROR_TOO_MANY_OBJECTS";
		case VULKAN_ERROR_FORMAT_NOT_SUPPORTED: return "VK_ERROR_FORMAT_NOT_SUPPORTED";
		case VULKAN_ERROR_FRAGMENTED_POOL: return "VK_ERROR_FRAGMENTED_POOL";
		case VULKAN_ERROR_SURFACE_LOST: return "VK_ERROR_SURFACE_LOST_KHR";
		case VULKAN_ERROR_NATIVE_WINDOW_IN_USE: return "VK_ERROR_NATIVE_WINDOW_IN_USE_KHR";
		case VULKAN_ERROR_OUT_OF_DATE: return "VK_ERROR_OUT_OF_DATE_KHR";
		case VULKAN_ERROR_OUT_OF_POOL_MEMORY: return "VK_ERROR_OUT_OF_POOL_MEMORY";
		case VULKAN_ERROR_FRAGMENTATION: return "VK_ERROR_FRAGMENTATION";
		case VULKAN_ERROR_FULL_SCREEN_LOST: return "VK_ERROR_FULL_SCREEN_EXCLUSIVE_MODE_LOST_EXT";
		default: return "VK_ERROR_UNKNOWN";

	}

}