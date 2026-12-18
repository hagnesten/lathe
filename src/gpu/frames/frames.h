#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/handles/handles.h"
#include "gpu/resources/resources.h"

#define GPU_WAIT_FOREVER ( -1ll )

namespace gpu {

	struct upload_slice {

		uint8_t* write = nullptr;
		buffer from;
		int64_t offset = 0;

	};

	struct commands_record;

	void frame_begin ( device on );

	void frame_end ( device on );

	uint64_t frame_number ( device on );

	commands commands_begin ( device on );

	uint64_t commands_submit ( device on, commands list );

	bool finished ( device on, uint64_t ticket );

	bool wait_for ( device on, uint64_t ticket, int64_t timeout = GPU_WAIT_FOREVER );

	void wait_idle ( device on );

	upload_slice upload ( device on, int64_t size, int64_t alignment = 16 );

	bool upload_to_buffer ( commands list, buffer target, int64_t offset, const void* data, int64_t size );

	bool upload_to_texture ( commands list, texture target, int32_t mip, int32_t layer, const void* data, int64_t row_bytes );

	bool copy_buffer ( commands list, buffer from, int64_t from_offset, buffer to, int64_t to_offset, int64_t size );

	bool fill_buffer ( commands list, buffer target, int64_t offset, int64_t size, uint32_t value );

	bool copy_to_texture ( commands list, buffer from, texture to, const texture_copy& region );

	bool copy_to_buffer ( commands list, texture from, buffer to, const texture_copy& region );

	bool clear_texture ( commands list, texture target, const clear_value& value );

	bool read ( device on, buffer from, uint64_t ticket, int64_t offset, void* into, int64_t size, bool wait = false );

	commands_record* commands_find ( commands list );

	bool texture_copy_fits ( const texture_desc& texture, const texture_copy& region );

	int64_t texture_copy_bytes ( const texture_desc& texture, const texture_copy& region );

}