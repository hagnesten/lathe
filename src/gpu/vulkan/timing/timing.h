#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/vulkan/vulkan_device/vulkan_device.h"

#define VULKAN_STAMPS_PER_SLOT ( GPU_TIMINGS_MOST * 2 )

namespace gpu {

	bool vulkan_timestamps_ready ( void* native, stock::text& why );

	bool vulkan_timestamp_write ( void* native, void* list, int32_t slot, int32_t index );

	bool vulkan_timestamps_read ( void* native, int32_t slot, int32_t count, uint64_t* into );

	void vulkan_timestamps_reset ( vulkan_device_state& state, int32_t slot );

	void vulkan_timestamps_close ( vulkan_device_state& state );

}