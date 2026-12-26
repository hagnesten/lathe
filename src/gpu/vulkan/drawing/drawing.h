#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	void vulkan_attachment_fill ( const target_native& target, bool depth, vulkan_rendering_attachment_info& into );

	void vulkan_pass_begin ( void* native, void* list, const pass_native& pass );

	void vulkan_pass_end ( void* native, void* list );

	void vulkan_pipeline_set ( void* native, void* list, void* pipeline_object );

	void vulkan_set_use ( void* native, void* list, void* pipeline_object, int32_t index, void* set_object );

	void vulkan_draw_data ( void* native, void* list, void* pipeline_object, const void* data, int32_t size );

	void vulkan_vertices_set ( void* native, void* list, int32_t stream, void* buffer_object, int64_t offset );

	void vulkan_indices_set ( void* native, void* list, void* buffer_object, int64_t offset, bool wide );

	void vulkan_viewport_set ( void* native, void* list, float x, float y, float width, float height, float near, float far );

	void vulkan_scissor_set ( void* native, void* list, int32_t x, int32_t y, int32_t width, int32_t height );

	void vulkan_draw ( void* native, void* list, int32_t vertices, int32_t instances, int32_t first_vertex, int32_t first_instance );

	void vulkan_draw_indexed ( void* native, void* list, int32_t indices, int32_t instances, int32_t first_index, int32_t vertex_offset, int32_t first_instance );

	void vulkan_draw_indirect ( void* native, void* list, void* buffer_object, int64_t offset, int32_t count, int32_t stride, bool indexed );

	void vulkan_dispatch ( void* native, void* list, int32_t x, int32_t y, int32_t z );

	void vulkan_dispatch_indirect ( void* native, void* list, void* buffer_object, int64_t offset );

	void vulkan_label_begin ( void* native, void* list, const char* name );

	void vulkan_label_end ( void* native, void* list );

}