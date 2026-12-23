#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/vulkan_api/vulkan_api.h"

#define VULKAN_NO_LAYERS_SETTING "VK_LOADER_LAYERS_DISABLE"
#define VULKAN_NO_LAYERS_VALUE "~implicit~"

namespace gpu {

	struct vulkan_checks;

	struct vulkan_library {

		void* module = nullptr;
		vulkan_get_instance_address_call get_instance_address = nullptr;
		vulkan_instance_version_call instance_version = nullptr;
		vulkan_instance_extensions_call instance_extensions = nullptr;
		vulkan_create_instance_call create_instance = nullptr;

	};

	extern vulkan_library vulkan_library_now;

	struct vulkan_calls {

		vulkan_instance instance = nullptr;
		vulkan_physical_device physical = nullptr;
		vulkan_device device = nullptr;
		vulkan_checks* checks = nullptr;
		vulkan_get_device_address_call get_device_address = nullptr;
		vulkan_destroy_instance_call destroy_instance = nullptr;
		vulkan_physical_devices_call physical_devices = nullptr;
		vulkan_physical_properties_call physical_properties = nullptr;
		vulkan_physical_features_call physical_features = nullptr;
		vulkan_queue_families_call queue_families = nullptr;
		vulkan_physical_memory_call physical_memory = nullptr;
		vulkan_format_properties_call format_properties = nullptr;
		vulkan_image_format_properties_call image_format_properties = nullptr;
		vulkan_device_extensions_call device_extensions = nullptr;
		vulkan_create_device_call create_device = nullptr;
		vulkan_destroy_surface_call destroy_surface = nullptr;
		vulkan_create_win32_surface_call create_win32_surface = nullptr;
		vulkan_surface_support_call surface_support = nullptr;
		vulkan_surface_capabilities_call surface_capabilities = nullptr;
		vulkan_surface_formats_call surface_formats = nullptr;
		vulkan_surface_present_modes_call surface_present_modes = nullptr;
		vulkan_set_object_name_call set_object_name = nullptr;
		vulkan_command_label_begin_call command_label_begin = nullptr;
		vulkan_command_label_end_call command_label_end = nullptr;
		vulkan_destroy_device_call destroy_device = nullptr;
		vulkan_get_queue_call get_queue = nullptr;
		vulkan_device_wait_call device_wait = nullptr;
		vulkan_queue_wait_call queue_wait = nullptr;
		vulkan_allocate_memory_call allocate_memory = nullptr;
		vulkan_free_memory_call free_memory = nullptr;
		vulkan_map_memory_call map_memory = nullptr;
		vulkan_unmap_memory_call unmap_memory = nullptr;
		vulkan_memory_ranges_call flush_ranges = nullptr;
		vulkan_memory_ranges_call invalidate_ranges = nullptr;
		vulkan_create_buffer_call create_buffer = nullptr;
		vulkan_destroy_buffer_call destroy_buffer = nullptr;
		vulkan_buffer_requirements_call buffer_requirements = nullptr;
		vulkan_bind_buffer_call bind_buffer = nullptr;
		vulkan_create_image_call create_image = nullptr;
		vulkan_destroy_image_call destroy_image = nullptr;
		vulkan_image_requirements_call image_requirements = nullptr;
		vulkan_bind_image_call bind_image = nullptr;
		vulkan_create_image_view_call create_image_view = nullptr;
		vulkan_destroy_image_view_call destroy_image_view = nullptr;
		vulkan_create_sampler_call create_sampler = nullptr;
		vulkan_destroy_sampler_call destroy_sampler = nullptr;
		vulkan_create_shader_module_call create_shader_module = nullptr;
		vulkan_destroy_shader_module_call destroy_shader_module = nullptr;
		vulkan_create_set_layout_call create_set_layout = nullptr;
		vulkan_destroy_set_layout_call destroy_set_layout = nullptr;
		vulkan_create_pipeline_layout_call create_pipeline_layout = nullptr;
		vulkan_destroy_pipeline_layout_call destroy_pipeline_layout = nullptr;
		vulkan_create_descriptor_pool_call create_descriptor_pool = nullptr;
		vulkan_destroy_descriptor_pool_call destroy_descriptor_pool = nullptr;
		vulkan_allocate_sets_call allocate_sets = nullptr;
		vulkan_free_sets_call free_sets = nullptr;
		vulkan_update_sets_call update_sets = nullptr;
		vulkan_create_graphics_pipelines_call create_graphics_pipelines = nullptr;
		vulkan_create_compute_pipelines_call create_compute_pipelines = nullptr;
		vulkan_destroy_pipeline_call destroy_pipeline = nullptr;
		vulkan_create_pipeline_cache_call create_pipeline_cache = nullptr;
		vulkan_destroy_pipeline_cache_call destroy_pipeline_cache = nullptr;
		vulkan_pipeline_cache_data_call pipeline_cache_data = nullptr;
		vulkan_create_command_pool_call create_command_pool = nullptr;
		vulkan_destroy_command_pool_call destroy_command_pool = nullptr;
		vulkan_reset_command_pool_call reset_command_pool = nullptr;
		vulkan_allocate_command_buffers_call allocate_command_buffers = nullptr;
		vulkan_free_command_buffers_call free_command_buffers = nullptr;
		vulkan_begin_command_buffer_call begin_command_buffer = nullptr;
		vulkan_end_command_buffer_call end_command_buffer = nullptr;
		vulkan_create_semaphore_call create_semaphore = nullptr;
		vulkan_destroy_semaphore_call destroy_semaphore = nullptr;
		vulkan_semaphore_value_call semaphore_value = nullptr;
		vulkan_wait_semaphores_call wait_semaphores = nullptr;
		vulkan_create_fence_call create_fence = nullptr;
		vulkan_destroy_fence_call destroy_fence = nullptr;
		vulkan_wait_fences_call wait_fences = nullptr;
		vulkan_reset_fences_call reset_fences = nullptr;
		vulkan_queue_submit_call queue_submit = nullptr;
		vulkan_create_query_pool_call create_query_pool = nullptr;
		vulkan_destroy_query_pool_call destroy_query_pool = nullptr;
		vulkan_query_results_call query_results = nullptr;
		vulkan_reset_query_pool_call reset_query_pool = nullptr;
		vulkan_create_swapchain_call create_swapchain = nullptr;
		vulkan_destroy_swapchain_call destroy_swapchain = nullptr;
		vulkan_swapchain_images_call swapchain_images = nullptr;
		vulkan_acquire_image_call acquire_image = nullptr;
		vulkan_queue_present_call queue_present = nullptr;
		vulkan_set_hdr_metadata_call set_hdr_metadata = nullptr;
		vulkan_command_barrier_call command_barrier = nullptr;
		vulkan_command_begin_rendering_call command_begin_rendering = nullptr;
		vulkan_command_end_rendering_call command_end_rendering = nullptr;
		vulkan_command_bind_pipeline_call command_bind_pipeline = nullptr;
		vulkan_command_bind_sets_call command_bind_sets = nullptr;
		vulkan_command_push_constants_call command_push_constants = nullptr;
		vulkan_command_bind_vertex_buffers_call command_bind_vertex_buffers = nullptr;
		vulkan_command_bind_index_buffer_call command_bind_index_buffer = nullptr;
		vulkan_command_set_viewport_call command_set_viewport = nullptr;
		vulkan_command_set_scissor_call command_set_scissor = nullptr;
		vulkan_command_set_blend_constants_call command_set_blend_constants = nullptr;
		vulkan_command_set_stencil_reference_call command_set_stencil_reference = nullptr;
		vulkan_command_draw_call command_draw = nullptr;
		vulkan_command_draw_indexed_call command_draw_indexed = nullptr;
		vulkan_command_draw_indirect_call command_draw_indirect = nullptr;
		vulkan_command_draw_indirect_call command_draw_indexed_indirect = nullptr;
		vulkan_command_dispatch_call command_dispatch = nullptr;
		vulkan_command_dispatch_indirect_call command_dispatch_indirect = nullptr;
		vulkan_command_copy_buffer_call command_copy_buffer = nullptr;
		vulkan_command_copy_image_call command_copy_image = nullptr;
		vulkan_command_copy_buffer_to_image_call command_copy_buffer_to_image = nullptr;
		vulkan_command_copy_image_to_buffer_call command_copy_image_to_buffer = nullptr;
		vulkan_command_blit_image_call command_blit_image = nullptr;
		vulkan_command_clear_color_call command_clear_color = nullptr;
		vulkan_command_clear_depth_call command_clear_depth = nullptr;
		vulkan_command_fill_buffer_call command_fill_buffer = nullptr;
		vulkan_command_write_timestamp_call command_write_timestamp = nullptr;
		vulkan_command_reset_queries_call command_reset_queries = nullptr;
		vulkan_buffer_address_call buffer_address = nullptr;
		vulkan_create_rays_call create_rays = nullptr;
		vulkan_destroy_rays_call destroy_rays = nullptr;
		vulkan_ray_address_call ray_address = nullptr;
		vulkan_ray_sizes_call ray_sizes = nullptr;
		vulkan_command_build_rays_call command_build_rays = nullptr;

	};

	bool vulkan_load_library ( stock::text& reason );

	bool vulkan_load_instance ( vulkan_calls& into, stock::text& missing );

	bool vulkan_load_device ( vulkan_calls& into, bool swapchain, bool hdr, bool rays, stock::text& missing );

	vulkan_function vulkan_instance_address ( vulkan_calls& from, const char* name );

	vulkan_function vulkan_device_address ( vulkan_calls& from, const char* name );

	const char* vulkan_result_name ( int32_t result );

	template < typename call >
	bool vulkan_fetch_instance ( vulkan_calls& from, call& into, const char* name, stock::text& missing ) {

		into = reinterpret_cast < call > ( vulkan_instance_address ( from, name ) );

		if ( !into && missing.empty ( ) )
			missing = stock::text ( name );

		return into != nullptr;

	}

	template < typename call >
	bool vulkan_fetch_device ( vulkan_calls& from, call& into, const char* name, stock::text& missing ) {

		into = reinterpret_cast < call > ( vulkan_device_address ( from, name ) );

		if ( !into && missing.empty ( ) )
			missing = stock::text ( name );

		return into != nullptr;

	}

}