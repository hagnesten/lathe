#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

namespace gpu {

	bool vulkan_submit_open ( vulkan_device_state& state );

	void vulkan_submit_close ( vulkan_device_state& state );

	bool vulkan_level_alone ( const vulkan_texture_object& texture, const view_desc& view );

	void vulkan_level_turn ( vulkan_device_state& state, vulkan_command_buffer list, const vulkan_texture_object& texture, const view_desc& view, bool drawing );

	void vulkan_texture_use ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_texture_object& texture, uint32_t layout, uint64_t stages, uint64_t access );

	void vulkan_textures_settle ( vulkan_device_state& state, vulkan_command_buffer list );

	void vulkan_set_turn ( vulkan_device_state& state, vulkan_command_buffer list, const vulkan_set_object& set );

	void vulkan_texture_settle ( vulkan_device_state& state, vulkan_command_buffer list, vulkan_texture_object& texture );

	void vulkan_memory_fence ( vulkan_device_state& state, vulkan_command_buffer list, uint64_t stages_before, uint64_t access_before, uint64_t stages_after, uint64_t access_after );

	uint64_t vulkan_completed ( void* native );

	bool vulkan_wait_for ( void* native, uint64_t value, int64_t timeout );

	int32_t vulkan_heed ( vulkan_device_state& state, int32_t result );

	bool vulkan_device_lost ( void* native );

	void vulkan_wait_idle ( void* native );

	void vulkan_slot_reset ( void* native, int32_t slot );

	void* vulkan_commands_begin ( void* native, int32_t slot );

	uint64_t vulkan_commands_submit ( void* native, void* list );

	uint64_t vulkan_signal ( void* native );

	void vulkan_copy_buffer ( void* native, void* list, void* from, int64_t from_offset, void* to, int64_t to_offset, int64_t size );

	void vulkan_fill_buffer ( void* native, void* list, void* target, int64_t offset, int64_t size, uint32_t value );

	void vulkan_copy_buffer_texture ( void* native, void* list, void* buffer_object, void* texture_object, const texture_desc& texture, const texture_copy& region, bool into_texture );

	void vulkan_clear_texture ( void* native, void* list, void* texture_object, const texture_desc& texture, const clear_value& value );

}